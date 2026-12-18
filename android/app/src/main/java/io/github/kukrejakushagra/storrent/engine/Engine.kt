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
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import java.io.File

// The contract between the screens and the BitTorrent engine.
// The screens only use these types. LibtorrentEngine implements them with libtorrent4j and
// FakeEngine implements them with demo data for tests, screenshots and previews.

/** The few states that sTorrent shows. Same as MinimalUtils::SimpleState on the desktop. */
enum class SimpleState {
    Downloading,
    Seeding,
    Paused,
    Stalled,
    Error,
    Checking,
    FetchingMetadata,
    Queued,
}

/** One torrent in the list. Every field is a plain value, so a snapshot is safe to keep and compare. */
data class TorrentSnapshot(
    /** The info-hash as lower-case hex (v1 when the torrent has one, else v2). Stable for the life of the torrent. */
    val id: String,
    val name: String,
    val state: SimpleState,
    /** 0..1 of the wanted files. */
    val progress: Float,
    /** Bytes of the files that are not skipped. */
    val wantedSize: Long,
    /** Bytes of all files. */
    val totalSize: Long,
    /** Bytes downloaded of all files, also of skipped ones. */
    val doneSize: Long = 0,
    val downloadSpeed: Long,
    val uploadSpeed: Long,
    /** Seconds; negative when unknown. */
    val etaSeconds: Long,
    val ratio: Float,
    /** Milliseconds since the epoch. */
    val addedOn: Long,
    /** Absolute path of the folder the files are saved in. */
    val savePath: String,
    /** A plain sentence part for SimpleState.Error, for example "files are missing from /storage/...". */
    val errorText: String = "",
    /** The raw engine message behind errorText, shown after it in the muted colour. */
    val engineErrorText: String = "",
    val seeds: Int = 0,
    val totalSeeds: Int = 0,
    val peers: Int = 0,
    val totalPeers: Int = 0,
    val isFinished: Boolean = false,
    /** True when the torrent was made by "Share" in this app. */
    val isShared: Boolean = false,
    /** Lower-case file names, for search. Empty until the metadata is known. */
    val fileNames: List<String> = emptyList(),
)

enum class FilePriority {
    Skip,
    Normal,
    High,
    First,
}

data class FileSnapshot(
    val index: Int,
    /** Path relative to the torrent root, with '/' separators. */
    val path: String,
    /** Absolute path on the device. */
    val absolutePath: String,
    val size: Long,
    val progress: Float,
    val priority: FilePriority,
)

data class PeerSnapshot(
    /** The IP address alone, for the screen. */
    val address: String,
    val client: String,
    val downloadSpeed: Long,
    val uploadSpeed: Long,
    val progress: Float,
    /** "IP:port" ("[IPv6]:port"), for "Copy address". */
    val endpoint: String = address,
    /** How sTorrent found this peer. Empty when the engine does not say. */
    val sources: Set<PeerSource> = emptySet(),
)

/** How a peer was found, in the order the Peers tab names them. */
enum class PeerSource {
    Tracker,
    Dht,

    /** Peer exchange: another peer told sTorrent about it. */
    Pex,

    /** Local service discovery: a peer on the same network. */
    Lsd,

    /** Remembered from the last time the torrent ran. */
    Saved,

    /** The peer connected to sTorrent. */
    Incoming,
}

enum class TrackerStatus {
    Working,
    NotWorking,
    NotContacted,
    Paused,
}

data class TrackerSnapshot(
    val url: String,
    val status: TrackerStatus,
    /** "Last contact 2 min ago", "Connection timed out. Next try in 14 min", "Waiting for its turn". */
    val note: String,
    /** True when the address is in the owner's default trackers (Settings). */
    val isDefault: Boolean = false,
)

/** One point of a speed graph: the speed of one second, or the average speed of a minute or an hour. */
data class SpeedSample(val downloadSpeed: Long, val uploadSpeed: Long)

/** The speed graphs of a torrent (see SpeedHistory.kt), oldest point first. */
data class SpeedGraphs(
    /** One sample per second, at most 60. */
    val lastMinute: List<SpeedSample> = emptyList(),
    /** One average per minute, at most 60. The last point is the minute so far. */
    val lastHour: List<SpeedSample> = emptyList(),
    /**
     * One average per hour since the history began (one per few hours for old torrents); the last point is the hour
     * so far. While the history is younger than the current hour, one average per minute.
     */
    val sinceAdded: List<SpeedSample> = emptyList(),
    /** Milliseconds since the epoch of the first point of `sinceAdded`, 0 when there is none. */
    val sinceAddedStart: Long = 0,
)

data class TorrentDetails(
    val torrent: TorrentSnapshot,
    val files: List<FileSnapshot>,
    /** The fastest 50 peers at most, fastest first. */
    val peers: List<PeerSnapshot>,
    /** All connected peers, also those not in `peers`. */
    val connectedPeers: Int,
    /** Peers that sTorrent knows from trackers, DHT and other peers, connected or not. */
    val knownPeers: Int = connectedPeers,
    /** Private torrents use only their own trackers: no DHT, and no default trackers. */
    val isPrivate: Boolean = false,
    val trackers: List<TrackerSnapshot>,
    val speedHistory: SpeedGraphs,
    val magnetLink: String,
)

/** Why the engine does not transfer right now, for the banner. Null when nothing blocks it. */
enum class NetworkBlock {
    /** No network at all. */
    Offline,

    /** "Wi-Fi only" is on and the current network is mobile data or metered Wi-Fi. */
    NotOnWifi,
}

data class Totals(
    val downloadSpeed: Long = 0,
    val uploadSpeed: Long = 0,
    val networkBlock: NetworkBlock? = null,
)

sealed interface TorrentSource {
    data class Magnet(val uri: String) : TorrentSource

    /** The bytes of a .torrent file. `fileName` is only for messages, for example "holiday.torrent". */
    class TorrentFile(val bytes: ByteArray, val fileName: String) : TorrentSource
}

data class MetaFile(val path: String, val size: Long)

/** What the Add sheet shows before the torrent is added. */
data class TorrentMetadata(
    val id: String,
    val name: String,
    val files: List<MetaFile>,
    /** Private torrents use only their own trackers, so the default trackers are not added. */
    val isPrivate: Boolean = false,
) {
    val totalSize: Long get() = files.sumOf { it.size }
}

sealed interface InspectResult {
    data class Ready(val metadata: TorrentMetadata) : InspectResult

    /** The torrent is in the list already. */
    data class AlreadyAdded(val id: String, val name: String) : InspectResult

    /** A plain sentence that says what happened and what to do next. */
    data class Failed(val message: String) : InspectResult
}

sealed interface AddResult {
    data class Added(val id: String, val name: String) : AddResult

    /** Nothing was added twice. New trackers from the source were added to the existing torrent. */
    data class AlreadyAdded(val id: String, val name: String) : AddResult

    data class Failed(val message: String) : AddResult
}

sealed interface ShareResult {
    data class Shared(val id: String, val magnetLink: String) : ShareResult

    data class AlreadyShared(val id: String, val magnetLink: String) : ShareResult

    data class Failed(val message: String) : ShareResult
}

sealed interface EngineEvent {
    data class TorrentFinished(val id: String, val name: String) : EngineEvent

    /** Something the owner should know that has no screen of its own, for example a disk error. */
    data class Problem(val title: String, val text: String) : EngineEvent
}

/** The engine settings that the Settings screen controls. */
data class EngineSettings(
    val maxConnections: Int = 500,
    val maxConnectionsPerTorrent: Int = 100,
    /** Tracker addresses added to every new torrent that is not private. Empty when the owner turned this off. */
    val defaultTrackers: List<String> = emptyList(),
)

interface Engine {
    /** All torrents, in no particular order. Updated about once a second while the engine runs. */
    val torrents: StateFlow<List<TorrentSnapshot>>
    val totals: StateFlow<Totals>
    val events: SharedFlow<EngineEvent>

    /** True after start() has loaded the saved torrents. */
    val isStarted: StateFlow<Boolean>

    /** Starts the session and loads the saved torrents. Safe to call more than once. */
    suspend fun start()

    /** Saves resume data and stops the session. */
    suspend fun stop()

    /**
     * Reads a source without adding it. For a magnet link this fetches the torrent details from the swarm,
     * which can take a while; the call returns Failed after `timeoutSeconds`.
     */
    suspend fun inspect(source: TorrentSource, timeoutSeconds: Int = 60): InspectResult

    /**
     * Adds a torrent and starts it. `wantedFiles` has one entry per file (true = download);
     * null downloads all files (for example a magnet link added before its file list arrived).
     */
    suspend fun add(source: TorrentSource, saveDir: File, wantedFiles: List<Boolean>? = null): AddResult

    fun pause(ids: Collection<String>)
    fun resume(ids: Collection<String>)
    fun pauseAll()
    fun resumeAll()

    /** "Check files again". */
    fun recheck(ids: Collection<String>)

    /**
     * "Ask trackers for peers now": announces the torrent to all its trackers and to DHT at once.
     * Returns the number of trackers asked (0 when the torrent has none or is not in the list).
     */
    suspend fun reannounce(id: String): Int

    suspend fun remove(ids: Collection<String>, deleteFiles: Boolean)

    /** Moves the files of the torrents into `dir`. */
    fun move(ids: Collection<String>, dir: File)

    fun setFilePriority(id: String, fileIndex: Int, priority: FilePriority)

    /** Sets the priority of many files at once: file index (FileSnapshot.index) to priority. */
    fun setFilePriorities(id: String, priorities: Map<Int, FilePriority>)

    /** Adds tracker addresses. An empty `ids` means every torrent. */
    fun addTrackers(ids: Collection<String>, urls: List<String>)

    /** Removes tracker addresses from one torrent. */
    fun removeTrackers(id: String, urls: Collection<String>)

    /** Details of one torrent, updated about once a second. Emits null when the torrent is gone. */
    fun details(id: String): Flow<TorrentDetails?>

    fun magnetLink(id: String): String?

    /** The .torrent file of a torrent, or null while a magnet link has no details yet. */
    suspend fun torrentFile(id: String): ByteArray?

    /**
     * Makes a torrent (hybrid v1 and v2) from a file or a folder, adds it in seed mode without share limits
     * and returns its magnet link. `onProgress` gets 0..1 while the files are read.
     */
    suspend fun share(item: File, trackers: List<String>, onProgress: (Float) -> Unit): ShareResult

    fun applySettings(settings: EngineSettings)

    /** Called by the network monitor. Not null pauses all transfers until it is null again. */
    fun setNetworkBlock(block: NetworkBlock?)
}
