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

// Pure functions that turn libtorrent values into what sTorrent shows.
// They take plain values, so they have unit tests that run without the native library.

/** The torrent_status::state_t values of libtorrent. */
enum class LtState {
    CheckingFiles,
    DownloadingMetadata,
    Downloading,
    Finished,
    Seeding,
    CheckingResumeData,
    Unknown,
}

/** The facts of one torrent_status that decide its SimpleState. */
data class StatusFacts(
    val ltState: LtState,
    val isPaused: Boolean,
    val isAutoManaged: Boolean,
    val hasError: Boolean,
    val isMovingStorage: Boolean,
    val isFinished: Boolean,
    val downloadRate: Long,
    val seeds: Int,
    /** True when the torrent has its file list and every file is skipped. */
    val noFilesWanted: Boolean = false,
    /** True when the torrent has all its data, also of the skipped files. */
    val hasAllData: Boolean = true,
)

/** One announce end point of a tracker (one per local address and protocol version). */
data class EndpointFacts(
    val fails: Int,
    val isUpdating: Boolean,
    /** The text the tracker sent, for example its failure reason. */
    val message: String,
    /** The text of the last error, for example "timed out". */
    val lastError: String,
    /** Seconds until the next announce, or null when unknown. */
    val secondsToNext: Long?,
    /** True once the tracker answered this end point (libtorrent's "start_sent"). */
    val hasReplied: Boolean = false,
    /** Seeds and peers that the tracker knows, from its last answer; -1 when it did not say. */
    val seeds: Int = -1,
    val peers: Int = -1,
)

data class TrackerFacts(
    val url: String,
    val isVerified: Boolean,
    val endpoints: List<EndpointFacts>,
)

object EngineMapping {
    /** A download with no seeds and no speed for this long shows as stalled. */
    const val STALLED_AFTER_MILLIS = 30_000L

    /** Ratios above Format's limit show as "∞". */
    const val MAX_RATIO = 9999f

    /** libtorrent priorities. */
    const val PRIORITY_SKIP = 0
    const val PRIORITY_NORMAL = 4
    const val PRIORITY_HIGH = 6
    const val PRIORITY_FIRST = 7

    private const val SECONDS_PER_MINUTE = 60L
    private const val SECONDS_PER_HOUR = 3600L

    /**
     * The time since when a download has had no seeds and no speed, or null when it is moving.
     * The clock stops while the network is blocked, because then nothing can move.
     */
    fun zeroSpeedSince(previous: Long?, facts: StatusFacts, nowMillis: Long, networkBlocked: Boolean): Long? {
        val waiting = (facts.ltState == LtState.Downloading) && !facts.isPaused && !facts.hasError
            && (facts.downloadRate == 0L) && (facts.seeds == 0) && !networkBlocked
        return if (waiting) (previous ?: nowMillis) else null
    }

    fun simpleState(facts: StatusFacts, zeroSpeedSince: Long?, nowMillis: Long): SimpleState {
        if (facts.hasError) {
            return SimpleState.Error
        }
        if (facts.isPaused) {
            return if (facts.isAutoManaged) SimpleState.Queued else SimpleState.Paused
        }
        if (facts.isMovingStorage) {
            return SimpleState.Checking
        }
        val state = when (facts.ltState) {
            LtState.CheckingFiles, LtState.CheckingResumeData -> SimpleState.Checking
            LtState.DownloadingMetadata -> SimpleState.FetchingMetadata
            LtState.Finished, LtState.Seeding -> SimpleState.Seeding
            LtState.Downloading, LtState.Unknown -> when {
                facts.isFinished -> SimpleState.Seeding
                (zeroSpeedSince != null) && ((nowMillis - zeroSpeedSince) >= STALLED_AFTER_MILLIS) -> SimpleState.Stalled
                else -> SimpleState.Downloading
            }
        }
        return withNothingWanted(state, facts.noFilesWanted, facts.hasAllData)
    }

    /**
     * With every file skipped the engine calls a torrent finished, but it is not seeding while it does not have
     * all its data: it stays Downloading, with nothing to download. A torrent that has all its data stays Seeding.
     */
    fun withNothingWanted(state: SimpleState, noFilesWanted: Boolean, hasAllData: Boolean): SimpleState =
        if ((state == SimpleState.Seeding) && noFilesWanted && !hasAllData) SimpleState.Downloading else state

    /** True when a download has just completed: it was transferring before and now it is finished. */
    fun justFinished(previous: TorrentSnapshot?, current: TorrentSnapshot): Boolean =
        (previous != null) && !previous.isFinished && current.isFinished && (current.wantedSize > 0)
            && ((previous.state == SimpleState.Downloading) || (previous.state == SimpleState.Stalled))

    /** The plain sentence part for "Error: …". The raw message goes to engineErrorText. */
    fun errorText(message: String, savePath: String): String {
        val text = message.lowercase()
        return when {
            text.contains("no such file") || text.contains("not found") -> "files are missing from $savePath"
            text.contains("no space") || text.contains("disk full") || text.contains("quota") -> "there is not enough free space in $savePath"
            text.contains("permission denied") || text.contains("read-only") || text.contains("not permitted") -> "sTorrent cannot write to $savePath"
            else -> "something went wrong"
        }
    }

    /** True when the error means the storage is full. */
    fun isNoSpace(message: String): Boolean {
        val text = message.lowercase()
        return text.contains("no space") || text.contains("disk full") || text.contains("quota")
    }

    /** The share ratio, as qBittorrent computes it, so a seeder that lost its statistics still has one. */
    fun ratio(allTimeUpload: Long, allTimeDownload: Long, totalDone: Long): Float {
        val download = if (allTimeDownload < (totalDone * 0.01)) totalDone else allTimeDownload
        if (download <= 0) {
            return if (allTimeUpload <= 0) 0f else MAX_RATIO
        }
        return (allTimeUpload.toDouble() / download).toFloat().coerceAtMost(MAX_RATIO)
    }

    /** Seconds left, or -1 when unknown. */
    fun etaSeconds(wanted: Long, wantedDone: Long, downloadRate: Long): Long {
        val left = wanted - wantedDone
        if (left <= 0) {
            return 0
        }
        return if (downloadRate > 0) left / downloadRate else -1
    }

    /** 0..1 of the wanted files. With no file wanted, the part of the whole torrent that is on the disk. */
    fun progress(wanted: Long, wantedDone: Long, isFinished: Boolean, hasMetadata: Boolean, totalDone: Long = 0, totalSize: Long = 0): Float = when {
        !hasMetadata -> 0f
        wanted > 0 -> (wantedDone.toDouble() / wanted).toFloat().coerceIn(0f, 1f)
        totalSize > 0 -> (totalDone.toDouble() / totalSize).toFloat().coerceIn(0f, 1f)
        isFinished -> 1f
        else -> 0f
    }

    fun toLibtorrent(priority: FilePriority): Int = when (priority) {
        FilePriority.Skip -> PRIORITY_SKIP
        FilePriority.Normal -> PRIORITY_NORMAL
        FilePriority.High -> PRIORITY_HIGH
        FilePriority.First -> PRIORITY_FIRST
    }

    fun fromLibtorrent(value: Int): FilePriority = when {
        value <= PRIORITY_SKIP -> FilePriority.Skip
        value >= PRIORITY_FIRST -> FilePriority.First
        value > PRIORITY_NORMAL -> FilePriority.High
        else -> FilePriority.Normal
    }

    /** libtorrent priorities for the files the Add sheet ticked. Null keeps the default (all files). */
    fun wantedPriorities(wanted: List<Boolean>?, visibleIndexes: List<Int>, fileCount: Int): IntArray? {
        if (wanted == null) {
            return null
        }
        val priorities = IntArray(fileCount) { PRIORITY_NORMAL }
        visibleIndexes.forEachIndexed { position, fileIndex ->
            if (!wanted.getOrElse(position) { true }) {
                priorities[fileIndex] = PRIORITY_SKIP
            }
        }
        return priorities
    }

    /** A file path inside the torrent, relative to the torrent root folder, with '/' separators. */
    fun relativePath(filePath: String, torrentName: String): String {
        val path = filePath.replace('\\', '/')
        val prefix = "$torrentName/"
        return if (path.startsWith(prefix) && (path.length > prefix.length)) path.substring(prefix.length) else path
    }

    /** "81.4.110.23" from "tcp://81.4.110.23:51413", "2a02::1" from "tcp://[2a02::1]:51413". */
    fun peerAddress(endpoint: String): String {
        val text = endpoint.removePrefix("tcp://").removePrefix("utp://")
        if (text.startsWith("[")) {
            val end = text.indexOf(']')
            return if (end > 0) text.substring(1, end) else text
        }
        val colon = text.lastIndexOf(':')
        return if ((colon > 0) && (text.indexOf(':') == colon)) text.substring(0, colon) else text
    }

    fun clientName(client: String): String = client.trim().ifEmpty { "Unknown program" }

    /** libtorrent's peer_info::source bits: tracker 1, dht 2, pex 4, lsd 8, resume_data 16, incoming 32. */
    fun peerSources(bits: Int): Set<PeerSource> = PEER_SOURCE_BITS.filter { (bit, _) -> (bits and bit) != 0 }.map { it.second }.toSet()

    val PEER_SOURCE_BITS = listOf(
        1 to PeerSource.Tracker,
        2 to PeerSource.Dht,
        4 to PeerSource.Pex,
        8 to PeerSource.Lsd,
        16 to PeerSource.Saved,
        32 to PeerSource.Incoming,
    )

    /** "less than 1 min", "14 min", "3 h". The same words as the desktop details pane. */
    fun durationText(seconds: Long): String = when {
        seconds < SECONDS_PER_MINUTE -> "less than 1 min"
        seconds < SECONDS_PER_HOUR -> "${seconds / SECONDS_PER_MINUTE} min"
        else -> "${seconds / SECONDS_PER_HOUR} h"
    }

    /** One row of the Trackers tab, with the notes of the desktop app. */
    fun trackerRow(facts: TrackerFacts, torrentPaused: Boolean, lastContactMillis: Long?, nowMillis: Long): TrackerSnapshot {
        if (torrentPaused) {
            return TrackerSnapshot(facts.url, TrackerStatus.Paused, "Not in use while the torrent is paused")
        }
        // libtorrent has one end point per local address (Wi-Fi IPv4, Wi-Fi IPv6, mobile data, ...). A tracker
        // works when one of them reached it. It does not work only when every one of them failed: many
        // trackers have no IPv6 address, so the IPv6 end point fails while IPv4 works fine.
        val endpoints = facts.endpoints
        val working = endpoints.any { (it.fails == 0) && (it.hasReplied || facts.isVerified) }
        val failing = endpoints.filter { it.fails > 0 }
        val allFailed = endpoints.isNotEmpty() && (failing.size == endpoints.size)
        val updating = endpoints.any { it.isUpdating }
        val nextSeconds = endpoints.mapNotNull { it.secondsToNext }.filter { it > 0 }.minOrNull()
        val status: TrackerStatus
        var note: String
        when {
            working -> {
                status = TrackerStatus.Working
                note = when {
                    lastContactMillis != null -> {
                        val secondsAgo = ((nowMillis - lastContactMillis) / 1000).coerceAtLeast(0)
                        if (secondsAgo < SECONDS_PER_MINUTE) "Last contact just now" else "Last contact ${durationText(secondsAgo)} ago"
                    }
                    nextSeconds != null -> "Next contact in ${durationText(nextSeconds)}"
                    else -> ""
                }
                val swarm = swarmNote(endpoints.maxOf { it.seeds }, endpoints.maxOf { it.peers })
                if (swarm.isNotEmpty()) {
                    note = if (note.isEmpty()) swarm else "$note · $swarm"
                }
            }
            allFailed -> {
                status = TrackerStatus.NotWorking
                val raw = failing.map { it.message.trim() }.firstOrNull { it.isNotEmpty() }
                    ?: failing.map { it.lastError.trim() }.firstOrNull { it.isNotEmpty() }.orEmpty()
                val refused = failing.any { it.message.isNotBlank() || it.lastError.contains("failure message", ignoreCase = true) }
                note = if (refused) "The tracker refused the request." else "The tracker did not answer."
                val failNext = failing.mapNotNull { it.secondsToNext }.filter { it > 0 }.minOrNull()
                if (failNext != null) {
                    note += " Next try in ${durationText(failNext)}"
                }
                if (raw.isNotEmpty()) {
                    note += " · $raw"
                }
            }
            else -> {
                status = TrackerStatus.NotContacted
                note = "Waiting for its turn"
            }
        }
        // A working tracker keeps its note while another of its end points is asked again.
        if (updating && !working) {
            note = "Contacting now"
        }
        return TrackerSnapshot(facts.url, status, note)
    }

    /** "3 seeds, 12 peers" from a tracker's answer; empty when it did not say. */
    fun swarmNote(seeds: Int, peers: Int): String {
        if ((seeds < 0) && (peers < 0)) {
            return ""
        }
        val seedText = if (seeds == 1) "1 seed" else "${seeds.coerceAtLeast(0)} seeds"
        val peerText = if (peers == 1) "1 peer" else "${peers.coerceAtLeast(0)} peers"
        return "$seedText, $peerText"
    }

    /** Seconds until a libtorrent steady-clock time point in milliseconds, or null when the value does not make sense. */
    fun secondsUntil(timePointMillis: Long, steadyNowMillis: Long): Long? {
        val seconds = (timePointMillis - steadyNowMillis) / 1000
        return if ((seconds >= 0) && (seconds <= MAX_ANNOUNCE_WAIT_SECONDS)) seconds else null
    }

    private const val MAX_ANNOUNCE_WAIT_SECONDS = 7L * 24 * 3600

    /** True for the addresses that the Add trackers dialog accepts. */
    fun isTrackerUrl(url: String): Boolean {
        val text = url.trim().lowercase()
        val schemes = listOf("udp://", "http://", "https://", "wss://", "ws://")
        return schemes.any { text.startsWith(it) && (text.length > it.length) } && text.none { it.isWhitespace() }
    }

    /** The torrent id: the v1 info-hash when the torrent has one, else the v2 info-hash. Lower-case hex. */
    fun torrentId(v1Hex: String?, v2Hex: String?): String =
        (v1Hex?.takeIf { it.isNotEmpty() && !isAllZeros(it) } ?: v2Hex.orEmpty()).lowercase()

    private fun isAllZeros(hex: String): Boolean = hex.all { it == '0' }

    /** Major, minor and patch numbers of a version name such as "1.2.3", for the peer id prefix. */
    fun versionParts(versionName: String): Triple<Int, Int, Int> {
        val numbers = versionName.split('.', '-').mapNotNull { it.toIntOrNull() }
        return Triple(numbers.getOrElse(0) { 0 }, numbers.getOrElse(1) { 0 }, numbers.getOrElse(2) { 0 })
    }

    /** "2 downloading · 1 seeding · 1 paused · 1 error", as in the desktop mini view. */
    fun summaryLine(states: List<SimpleState>): String {
        var downloading = 0
        var seeding = 0
        var paused = 0
        var errors = 0
        for (state in states) {
            when (state) {
                SimpleState.Seeding -> seeding++
                SimpleState.Paused -> paused++
                SimpleState.Error -> errors++
                else -> downloading++
            }
        }
        val parts = mutableListOf<String>()
        if (downloading > 0) {
            parts += "$downloading downloading"
        }
        if (seeding > 0) {
            parts += "$seeding seeding"
        }
        if (paused > 0) {
            parts += "$paused paused"
        }
        if (errors == 1) {
            parts += "1 error"
        } else if (errors > 1) {
            parts += "$errors errors"
        }
        return if (parts.isEmpty()) "No torrents" else parts.joinToString(" · ")
    }
}
