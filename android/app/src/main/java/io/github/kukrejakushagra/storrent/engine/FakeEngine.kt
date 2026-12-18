/*
 * sTorrent for Android, a minimal BitTorrent client.
 * Copyright (C) 2026  sTorrent contributors
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

package io.github.kukrejakushagra.storrent.engine

import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.map
import java.io.File
import kotlin.math.sin

/**
 * An engine with fixed demo torrents and no network. Used by unit tests, screenshot tests and previews.
 * Every value is fixed, so screenshots do not change between runs. Actions change the state at once.
 */
class FakeEngine(
    initial: List<TorrentSnapshot> = demoTorrents(),
    private val downloadRoot: String = DEMO_ROOT,
) : Engine {
    private val list = MutableStateFlow(initial)
    private val totalsState = MutableStateFlow(totalsOf(initial, null))
    private val eventFlow = MutableSharedFlow<EngineEvent>(extraBufferCapacity = 16)
    private val started = MutableStateFlow(true)
    private val priorities = mutableMapOf<String, MutableMap<Int, FilePriority>>()
    private val trackerChanges = mutableMapOf<String, TrackerChanges>()

    private val trackerRevision = MutableStateFlow(0)

    private class TrackerChanges {
        val added = mutableListOf<String>()
        val removed = mutableSetOf<String>()
    }

    private var block: NetworkBlock? = null
    private var nextId = 1

    /** The last settings given to applySettings, for tests. */
    var appliedSettings: EngineSettings? = null
        private set

    /** What inspect() returns. Tests may replace it. */
    var inspectResult: (TorrentSource) -> InspectResult = { source ->
        when (source) {
            is TorrentSource.Magnet -> InspectResult.Ready(DEMO_METADATA)
            is TorrentSource.TorrentFile -> InspectResult.Ready(DEMO_METADATA.copy(name = source.fileName.removeSuffix(".torrent")))
        }
    }

    override val torrents: StateFlow<List<TorrentSnapshot>> = list.asStateFlow()
    override val totals: StateFlow<Totals> = totalsState.asStateFlow()
    override val events: SharedFlow<EngineEvent> = eventFlow.asSharedFlow()
    override val isStarted: StateFlow<Boolean> = started.asStateFlow()

    override suspend fun start() {
        started.value = true
    }

    override suspend fun stop() {
        started.value = false
    }

    override suspend fun inspect(source: TorrentSource, timeoutSeconds: Int): InspectResult = inspectResult(source)

    override suspend fun add(source: TorrentSource, saveDir: File, wantedFiles: List<Boolean>?): AddResult {
        val name = when (val result = inspectResult(source)) {
            is InspectResult.Ready -> result.metadata.name
            is InspectResult.AlreadyAdded -> return AddResult.AlreadyAdded(result.id, result.name)
            is InspectResult.Failed -> return AddResult.Failed(result.message)
        }
        val id = "%040x".format(nextId++)
        val size = DEMO_METADATA.totalSize
        val torrent = TorrentSnapshot(
            id = id,
            name = name,
            state = SimpleState.Downloading,
            progress = 0f,
            wantedSize = size,
            totalSize = size,
            downloadSpeed = 0,
            uploadSpeed = 0,
            etaSeconds = -1,
            ratio = 0f,
            addedOn = DEMO_NOW,
            savePath = saveDir.absolutePath,
            fileNames = DEMO_METADATA.files.map { it.path.lowercase() },
        )
        publish(list.value + torrent)
        return AddResult.Added(id, name)
    }

    override fun pause(ids: Collection<String>) = changeState(ids) { torrent ->
        torrent.copy(state = SimpleState.Paused, downloadSpeed = 0, uploadSpeed = 0, etaSeconds = -1)
    }

    override fun resume(ids: Collection<String>) = changeState(ids) { torrent ->
        if (torrent.state != SimpleState.Paused) torrent else torrent.copy(state = if (torrent.isFinished) SimpleState.Seeding else SimpleState.Downloading)
    }

    override fun pauseAll() = pause(list.value.map { it.id })

    override fun resumeAll() = resume(list.value.map { it.id })

    override fun recheck(ids: Collection<String>) = changeState(ids) { torrent ->
        torrent.copy(state = SimpleState.Checking, errorText = "", engineErrorText = "")
    }

    override suspend fun reannounce(id: String): Int =
        list.value.firstOrNull { it.id == id }?.let { demoDetails(it).trackers.size } ?: 0

    override suspend fun remove(ids: Collection<String>, deleteFiles: Boolean) {
        publish(list.value.filterNot { it.id in ids })
    }

    override fun move(ids: Collection<String>, dir: File) = changeState(ids) { it.copy(savePath = dir.absolutePath) }

    override fun setFilePriority(id: String, fileIndex: Int, priority: FilePriority) = setFilePriorities(id, mapOf(fileIndex to priority))

    override fun setFilePriorities(id: String, priorities: Map<Int, FilePriority>) {
        val custom = this.priorities.getOrPut(id) { mutableMapOf() }
        custom.putAll(priorities.filterKeys { it in DEMO_METADATA.files.indices })
        // Nothing is wanted when every file is skipped; the fake keeps the full size otherwise.
        val noneWanted = DEMO_METADATA.files.indices.all { priorityOf(custom, it) == FilePriority.Skip }
        publish(
            list.value.map { torrent ->
                if (torrent.id != id) {
                    torrent
                } else {
                    // The same rule as the real engine: with no file wanted, a torrent without all its data is not seeding.
                    val engineState = if (noneWanted && (torrent.state == SimpleState.Downloading)) SimpleState.Seeding else torrent.state
                    torrent.copy(
                        wantedSize = if (noneWanted) 0 else torrent.totalSize,
                        state = EngineMapping.withNothingWanted(engineState, noneWanted, torrent.doneSize >= torrent.totalSize),
                    )
                }
            },
        )
    }

    override fun addTrackers(ids: Collection<String>, urls: List<String>) {
        val targets = ids.ifEmpty { list.value.map { it.id } }
        targets.forEach { id -> trackerChanges.getOrPut(id) { TrackerChanges() }.apply { added += urls; removed -= urls.toSet() } }
        trackerRevision.value++
    }

    override fun removeTrackers(id: String, urls: Collection<String>) {
        trackerChanges.getOrPut(id) { TrackerChanges() }.apply { removed += urls; added -= urls.toSet() }
        trackerRevision.value++
    }

    override fun details(id: String): Flow<TorrentDetails?> = combine(list, trackerRevision) { torrents, _ ->
        torrents.firstOrNull { it.id == id }?.let { demoDetails(it) }
    }

    override fun magnetLink(id: String): String? = list.value.firstOrNull { it.id == id }?.let { magnetFor(it) }

    override suspend fun torrentFile(id: String): ByteArray? =
        list.value.firstOrNull { it.id == id }?.let { "d4:infod4:name${it.name.length}:${it.name}ee".toByteArray() }

    override suspend fun share(item: File, trackers: List<String>, onProgress: (Float) -> Unit): ShareResult {
        val existing = list.value.firstOrNull { it.isShared && (it.name == item.name) }
        if (existing != null) {
            return ShareResult.AlreadyShared(existing.id, magnetFor(existing))
        }
        listOf(0.25f, 0.5f, 0.75f, 1f).forEach(onProgress)
        val id = "%040x".format(nextId++)
        val torrent = TorrentSnapshot(
            id = id,
            name = item.name,
            state = SimpleState.Seeding,
            progress = 1f,
            wantedSize = 1_610_612_736,
            totalSize = 1_610_612_736,
            downloadSpeed = 0,
            uploadSpeed = 0,
            etaSeconds = -1,
            ratio = 0f,
            addedOn = DEMO_NOW,
            savePath = item.parentFile?.absolutePath ?: downloadRoot,
            isFinished = true,
            isShared = true,
        )
        publish(list.value + torrent)
        return ShareResult.Shared(id, magnetFor(torrent))
    }

    override fun applySettings(settings: EngineSettings) {
        appliedSettings = settings
    }

    override fun setNetworkBlock(block: NetworkBlock?) {
        this.block = block
        totalsState.value = totalsOf(list.value, block)
    }

    /** Sends an event, for tests of notifications and toasts. */
    fun emit(event: EngineEvent) {
        eventFlow.tryEmit(event)
    }

    private fun changeState(ids: Collection<String>, change: (TorrentSnapshot) -> TorrentSnapshot) {
        publish(list.value.map { if (it.id in ids) change(it) else it })
    }

    private fun publish(torrents: List<TorrentSnapshot>) {
        list.value = torrents
        totalsState.value = totalsOf(torrents, block)
    }

    private fun demoDetails(torrent: TorrentSnapshot): TorrentDetails {
        val running = (torrent.state == SimpleState.Downloading) || (torrent.state == SimpleState.Seeding)
        val custom = priorities[torrent.id].orEmpty()
        val files = DEMO_METADATA.files.mapIndexed { index, file ->
            FileSnapshot(
                index = index,
                path = file.path,
                absolutePath = "${torrent.savePath}/${torrent.name}/${file.path}",
                size = file.size,
                progress = if (torrent.isFinished) 1f else listOf(0.28f, 1f, 0f, 0.64f)[index % 4],
                priority = priorityOf(custom, index),
            )
        }
        val peers = if (!running) emptyList() else listOf(
            PeerSnapshot("81.4.110.23", "qBittorrent 5.1.2", 1_258_291, 65_536, 1f, "81.4.110.23:51413", setOf(PeerSource.Tracker, PeerSource.Dht)),
            PeerSnapshot("2a02:8108:13c0::4f1", "Transmission 4.0.6", 734_003, 0, 0.82f, "[2a02:8108:13c0::4f1]:6881", setOf(PeerSource.Pex)),
            PeerSnapshot("203.0.113.77", "libtorrent 2.0.11", 214_016, 12_288, 0.41f, "203.0.113.77:42000", setOf(PeerSource.Incoming)),
        )
        val defaults = appliedSettings?.defaultTrackers.orEmpty().toSet()
        val changes = trackerChanges[torrent.id] ?: TrackerChanges()
        val trackers = (
            listOf(
                TrackerSnapshot("udp://tracker.opentrackr.org:1337/announce", TrackerStatus.Working, "Last contact 2 min ago · 3 seeds, 12 peers"),
                TrackerSnapshot("udp://open.demonii.com:1337/announce", TrackerStatus.NotWorking, "The tracker did not answer. Next try in 14 min"),
                TrackerSnapshot("https://tracker.example.org/announce", TrackerStatus.NotContacted, "Waiting for its turn"),
            ) + changes.added.distinct().map { TrackerSnapshot(it, TrackerStatus.NotContacted, "Waiting for its turn") }
            )
            .distinctBy { it.url }
            .filter { it.url !in changes.removed }
            .map { it.copy(isDefault = it.url in defaults) }
        val history = demoGraphs(torrent, running)
        return TorrentDetails(
            torrent = torrent,
            files = files,
            peers = peers,
            connectedPeers = if (running) 14 else 0,
            knownPeers = if (running) 38 else 0,
            trackers = trackers,
            speedHistory = history,
            magnetLink = magnetFor(torrent),
        )
    }

    companion object {
        const val DEMO_ROOT = "/storage/emulated/0/Download/sTorrent"

        /** 16 December 2026, 10:00 UTC. A fixed "now" keeps dates in screenshots stable. */
        const val DEMO_NOW = 1_797_415_200_000L

        val DEMO_METADATA = TorrentMetadata(
            id = "c9e15763f722f23e98a29decdfae341b98d53056",
            name = "Big Buck Bunny",
            files = listOf(
                MetaFile("Big Buck Bunny.mp4", 276_134_947),
                MetaFile("Big Buck Bunny.en.srt", 140_000),
                MetaFile("Extras/Making of.mp4", 1_181_116_006),
                MetaFile("poster.jpg", 310_000),
                MetaFile("Extras/Interviews/Director.mp4", 96_468_992),
                MetaFile("Extras/Interviews/Composer.mp4", 61_865_984),
                MetaFile("Extras/Concept art/Rabbit.png", 2_411_724),
                MetaFile("Extras/Concept art/Squirrels.png", 1_887_436),
                MetaFile("Subtitles/German.srt", 142_000),
                MetaFile("Subtitles/French.srt", 139_000),
            ),
        )

        /** The demo files start with one skipped file and two with a higher priority, so the screens show every case. */
        private fun priorityOf(custom: Map<Int, FilePriority>, index: Int): FilePriority = custom[index] ?: when (index) {
            2 -> FilePriority.Skip
            4 -> FilePriority.High
            5 -> FilePriority.First
            else -> FilePriority.Normal
        }

        /**
         * Fixed speed graphs: the last minute while the torrent runs, and an hour and the time since it was added
         * with a believable shape for every state (a paused torrent ran earlier, a seeding one downloaded first).
         */
        fun demoGraphs(torrent: TorrentSnapshot, running: Boolean): SpeedGraphs {
            val lastMinute = if (!running) emptyList() else List(60) { second ->
                val wave = ((second * 37) % 23).toLong()
                SpeedSample(downloadSpeed = torrent.downloadSpeed * (80 + wave) / 100, uploadSpeed = torrent.uploadSpeed * (70 + wave) / 100)
            }
            return SpeedGraphs(
                lastMinute = lastMinute,
                lastHour = longGraph(torrent, sinceAdded = false),
                sinceAdded = longGraph(torrent, sinceAdded = true),
                sinceAddedStart = torrent.addedOn,
            )
        }

        private fun longGraph(torrent: TorrentSnapshot, sinceAdded: Boolean): List<SpeedSample> {
            val base = if (torrent.downloadSpeed > 0) torrent.downloadSpeed else 1_468_006L
            val baseUp = if (torrent.uploadSpeed > 0) torrent.uploadSpeed else 40_960L
            var seed = torrent.id.hashCode().toLong().and(0xffff) + (if (sinceAdded) 17 else 3)
            return List(60) { index ->
                seed = (seed * 9301 + 49297) % 233280
                val f = index / 59.0
                val weight = (0.75 + 0.22 * sin(f * 7) + (seed / 233280.0 - 0.5) * 0.35).coerceAtLeast(0.0)
                var on = true
                var downloading = !torrent.isFinished
                when (torrent.state) {
                    SimpleState.Seeding -> downloading = sinceAdded && (f < 0.45)
                    SimpleState.Paused, SimpleState.Error -> on = if (sinceAdded) (f < 0.55) || ((f > 0.7) && (f < 0.8)) else f < 0.3
                    else -> Unit
                }
                val stall = if ((torrent.state == SimpleState.Stalled) && (f > (if (sinceAdded) 0.5 else 0.2))) 0.04 else 1.0
                SpeedSample(
                    downloadSpeed = if (on && downloading) (base * weight * stall).toLong() else 0,
                    uploadSpeed = if (on) (baseUp * (0.6 + 0.4 * weight) * (if (downloading) 1.0 else 2.5)).toLong() else 0,
                )
            }
        }

        fun magnetFor(torrent: TorrentSnapshot): String =
            "magnet:?xt=urn:btih:${torrent.id}&dn=${torrent.name.replace(" ", "+")}"

        private fun totalsOf(torrents: List<TorrentSnapshot>, block: NetworkBlock?): Totals = Totals(
            downloadSpeed = if (block == null) torrents.sumOf { it.downloadSpeed } else 0,
            uploadSpeed = if (block == null) torrents.sumOf { it.uploadSpeed } else 0,
            networkBlock = block,
        )

        private fun demo(
            index: Int,
            name: String,
            state: SimpleState,
            progress: Float,
            size: Long,
            down: Long = 0,
            up: Long = 0,
            eta: Long = -1,
            ratio: Float = 0f,
            finished: Boolean = false,
            error: String = "",
            seeds: Int = 0,
            peers: Int = 0,
        ) = TorrentSnapshot(
            id = "%040x".format(0xa000 + index),
            name = name,
            state = state,
            progress = progress,
            wantedSize = size,
            totalSize = size,
            doneSize = (size * progress.toDouble()).toLong(),
            downloadSpeed = down,
            uploadSpeed = up,
            etaSeconds = eta,
            ratio = ratio,
            addedOn = DEMO_NOW - (index * 3_600_000L),
            savePath = DEMO_ROOT,
            errorText = error,
            engineErrorText = if (error.isEmpty()) "" else "No such file or directory",
            seeds = seeds,
            totalSeeds = seeds * 3,
            peers = peers,
            totalPeers = peers * 4,
            isFinished = finished,
            fileNames = DEMO_METADATA.files.map { it.path.lowercase() },
        )

        /** The same mix of states as the desktop demo: one of each state the list can show. */
        fun demoTorrents(): List<TorrentSnapshot> = listOf(
            demo(1, "ubuntu-26.04-desktop-amd64.iso", SimpleState.Downloading, 0.64f, 6_227_702_579, down = 3_355_443, up = 81_920, eta = 960, seeds = 38, peers = 12),
            demo(2, "Big Buck Bunny 4K", SimpleState.Seeding, 1f, 736_100_352, up = 430_080, ratio = 1.42f, finished = true, peers = 3),
            demo(3, "Sintel (2010) open movie", SimpleState.Stalled, 0.12f, 4_724_464_025, seeds = 0, peers = 2),
            demo(4, "Debian 13 netinst", SimpleState.Paused, 0.30f, 1_395_864_371),
            demo(5, "Field recordings, spring", SimpleState.Paused, 1f, 379_584_512, finished = true),
            demo(6, "Wikipedia offline, Dec 2026", SimpleState.Error, 0.41f, 2_147_483_648, error = "files are missing from $DEMO_ROOT"),
        )
    }
}
