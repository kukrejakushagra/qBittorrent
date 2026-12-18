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

package io.github.kukrejakushagra.storrent.util

import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.PeerSource
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.engine.TrackerStatus
import java.time.Instant
import java.time.ZoneId
import java.time.format.DateTimeFormatter
import java.time.temporal.ChronoUnit
import java.util.Locale
import kotlin.math.floor
import kotlin.math.roundToLong

// Text rules of sTorrent, ported from src/gui/minimal/minimalutils.cpp so both apps use the same words.
// Everything here is pure Kotlin and has unit tests in FormatTest.

/** The filter chips. Stalled, checking, getting details and queued torrents count as Downloading. */
enum class FilterGroup {
    All,
    Downloading,
    Seeding,
    Paused,
    Errors,
}

/** The fields of "Sort by", in the order of the menu. */
enum class SortField {
    DateAdded,
    Name,
    Size,
    Progress,
    Status,
    DownloadSpeed,
    UploadSpeed,
    Ratio,
}

enum class SortOrder {
    Ascending,
    Descending,
}

/** The kind of a file, for the coloured tile in front of its name. */
enum class FileKind {
    Video,
    Image,
    Audio,
    Document,
    Code,
    Archive,
    Other,
}

data class FilterChip(val group: FilterGroup, val label: String, val count: Int, val selected: Boolean)

data class StateCounts(val downloading: Int = 0, val seeding: Int = 0, val paused: Int = 0, val errors: Int = 0)

/** Tracker addresses typed by the owner: trimmed, without empty lines. */
data class TrackerLines(
    val lines: List<String>,
    /** 1-based position in `lines`; 0 when every line is valid. */
    val firstInvalidLine: Int,
) {
    val isValid: Boolean
        get() = lines.isNotEmpty() && (firstInvalidLine == 0)
}

data class SearchMatch(
    val matches: Boolean,
    /** "File match: a.flac and 2 more"; empty when the torrent name itself matches. */
    val fileNote: String = "",
)

object Format {
    const val SEPARATOR = " · "

    /**
     * Marks a download speed: "↓3.2 MB/s". The screens draw a small blue arrow icon in its place
     * (SpeedText); plain text, such as the notification, shows the character.
     */
    const val DOWN = '\u2193'

    /** Marks an upload speed: "↑420 KB/s". The screens draw a small orange arrow icon in its place. */
    const val UP = '\u2191'

    /** "↓3.2 MB/s" */
    fun downSpeed(bytesPerSecond: Long): String = DOWN + speed(bytesPerSecond)

    /** "↑420 KB/s" */
    fun upSpeed(bytesPerSecond: Long): String = UP + speed(bytesPerSecond)

    private const val KIBI = 1024L
    private const val MEBI = KIBI * 1024
    private const val GIBI = MEBI * 1024
    private const val MAX_KNOWN_ETA = 8_640_000L
    private const val MAX_KNOWN_RATIO = 9998f

    private fun oneDecimal(value: Double): String = String.format(Locale.US, "%.1f", value)

    private fun oneDecimalShort(value: Double): String {
        val rounded = Math.round(value * 10) / 10.0
        return if (rounded == floor(rounded)) rounded.toLong().toString() else oneDecimal(rounded)
    }

    /** "5.8 GB", "702 MB", "57 MB", "1.2 MB", "10 KB". 1024-based. Never less than "1 KB". */
    fun size(bytes: Long): String {
        val size = bytes.coerceAtLeast(0)
        if (size >= GIBI) {
            return "${oneDecimal(size.toDouble() / GIBI)} GB"
        }
        if (size >= MEBI) {
            val megabytes = size.toDouble() / MEBI
            if (megabytes >= 100) {
                val rounded = megabytes.roundToLong()
                return if (rounded >= 1024) "1.0 GB" else "$rounded MB"
            }
            return "${oneDecimalShort(megabytes)} MB"
        }
        val kilobytes = (size.toDouble() / KIBI).roundToLong().coerceAtLeast(1)
        return if (kilobytes >= 1024) "1 MB" else "$kilobytes KB"
    }

    /** "3.2 MB/s", "672 KB/s", "0 KB/s". 1024-based. */
    fun speed(bytesPerSecond: Long): String {
        val speed = bytesPerSecond.coerceAtLeast(0)
        val kilobytes = (speed.toDouble() / KIBI).roundToLong()
        if ((speed >= MEBI) || (kilobytes >= 1024)) {
            return "${oneDecimal(speed.toDouble() / MEBI)} MB/s"
        }
        return "$kilobytes KB/s"
    }

    /** "16 min left", "3 h left". At least "1 min left". Empty when the time is unknown. */
    fun timeLeft(seconds: Long): String {
        if ((seconds < 0) || (seconds >= MAX_KNOWN_ETA)) {
            return ""
        }
        val minutes = (seconds.toDouble() / 60).roundToLong().coerceAtLeast(1)
        if (minutes >= 60) {
            return "${(minutes.toDouble() / 60).roundToLong()} h left"
        }
        return "$minutes min left"
    }

    /** "1.42". An unknown or endless ratio gives "∞". */
    fun ratio(ratio: Float): String {
        if ((ratio < 0) || (ratio > MAX_KNOWN_RATIO) || ratio.isNaN()) {
            return "∞"
        }
        return String.format(Locale.US, "%.2f", ratio)
    }

    /** "64%" for 0.64. Rounds down, so 100% shows only when really complete. */
    fun percent(progress: Float): String {
        // Through the shortest decimal text, so 0.64f (stored as 0.63999998...) gives 64%, as on the desktop.
        val bounded = progress.toString().toDouble().coerceIn(0.0, 1.0)
        val value = floor((bounded * 100) + 1e-9).toInt().coerceAtMost(100)
        return "$value%"
    }

    private fun waitsForConnection(state: SimpleState): Boolean =
        (state == SimpleState.Downloading) || (state == SimpleState.Seeding) || (state == SimpleState.Stalled)

    /**
     * True while a torrent that is not complete has no file ticked: it runs, but nothing downloads.
     * The engine may then call it finished, so this does not depend on the state alone.
     */
    fun hasNoFilesSelected(torrent: TorrentSnapshot): Boolean =
        (torrent.totalSize > 0) && (torrent.wantedSize == 0L) && (torrent.doneSize < torrent.totalSize) && !torrent.isShared
            && ((torrent.state == SimpleState.Downloading) || (torrent.state == SimpleState.Stalled) || (torrent.state == SimpleState.Seeding))

    /** The second line of a row, for example "64% of 5.8 GB · ↓3.2 MB/s · 16 min left". */
    fun statusLine(torrent: TorrentSnapshot, offline: Boolean = false): String {
        if (hasNoFilesSelected(torrent)) {
            val done = percent((torrent.doneSize.toDouble() / torrent.totalSize).toFloat())
            return "$done of ${size(torrent.totalSize)} · no files selected, nothing to download"
        }
        val percent = percent(torrent.progress)
        val size = size(torrent.wantedSize)
        if (offline && waitsForConnection(torrent.state)) {
            return "Waiting for a connection · $percent of $size"
        }
        return when (torrent.state) {
            SimpleState.Downloading -> {
                val timeLeft = timeLeft(torrent.etaSeconds)
                val line = "$percent of $size · ${downSpeed(torrent.downloadSpeed)}"
                if (timeLeft.isEmpty()) line else line + SEPARATOR + timeLeft
            }
            SimpleState.Seeding -> "Seeding, $size · ratio ${ratio(torrent.ratio)} · ${upSpeed(torrent.uploadSpeed)}"
            SimpleState.Stalled -> "Stalled at $percent of $size · no seeds right now"
            SimpleState.Error -> "Error: ${torrent.errorText.ifEmpty { "something went wrong" }}"
            SimpleState.Checking -> "Checking files · $percent"
            SimpleState.FetchingMetadata -> "Getting torrent details"
            SimpleState.Queued -> "Waiting for its turn · $percent of $size"
            SimpleState.Paused -> if (torrent.isFinished) "Paused, finished · $size" else "Paused at $percent of $size"
        }
    }

    /** The badge word. */
    fun stateWord(state: SimpleState): String = when (state) {
        SimpleState.Downloading -> "Downloading"
        SimpleState.Seeding -> "Seeding"
        SimpleState.Paused -> "Paused"
        SimpleState.Stalled -> "Stalled"
        SimpleState.Error -> "Error"
        SimpleState.Checking -> "Checking"
        SimpleState.FetchingMetadata -> "Getting details"
        SimpleState.Queued -> "Queued"
    }

    /** True for the states that keep running until the owner pauses them. */
    fun isRunning(state: SimpleState): Boolean = (state != SimpleState.Paused) && (state != SimpleState.Error)

    /** "Ask trackers for peers now" shows only while the torrent is downloading, seeding or stalled. */
    fun canAskForPeers(state: SimpleState): Boolean =
        (state == SimpleState.Downloading) || (state == SimpleState.Seeding) || (state == SimpleState.Stalled)

    /** The toast after "Ask trackers for peers now". Without trackers only DHT is asked. */
    fun askedForPeersToastTitle(trackers: Int): String = when {
        trackers <= 0 -> "Asked the network for more peers"
        trackers == 1 -> "Asked 1 tracker for more peers"
        else -> "Asked $trackers trackers for more peers"
    }

    /** "↓5.3 MB/s · ↑672 KB/s", or "Offline". */
    fun speedLine(downloadSpeed: Long, uploadSpeed: Long, offline: Boolean = false): String =
        if (offline) "Offline" else downSpeed(downloadSpeed) + SEPARATOR + upSpeed(uploadSpeed)

    /** "Waiting", "3.2 MB/s", "Seeding", "Paused", ...: the short state of a compact row. */
    fun miniStateText(torrent: TorrentSnapshot, offline: Boolean = false): String = when {
        offline && waitsForConnection(torrent.state) -> "Waiting"
        torrent.state == SimpleState.Downloading -> speed(torrent.downloadSpeed)
        else -> stateWord(torrent.state)
    }

    /** "1.2 GB of 1.2 GB selected" */
    fun selectedSizeText(wantedSize: Long, totalSize: Long): String = "${size(wantedSize)} of ${size(totalSize)} selected"

    /** The line under a file name: "1.1 GB · 28% · 1.9 MB/s", "57 MB · Done", "10 KB · Skipped". */
    fun fileLine(size: Long, progress: Float, skipped: Boolean, speed: Long = 0, showSpeed: Boolean = false): String {
        val sizeText = size(size)
        if (skipped) {
            return sizeText + SEPARATOR + "Skipped"
        }
        if (progress >= 1f) {
            return sizeText + SEPARATOR + "Done"
        }
        val line = sizeText + SEPARATOR + percent(progress)
        return if (showSpeed) line + SEPARATOR + speed(speed) else line
    }

    private val fileKinds = listOf(
        FileKind.Video to setOf("mp4", "mkv", "avi", "mov", "webm"),
        FileKind.Image to setOf("jpg", "jpeg", "png", "gif", "webp", "heic"),
        FileKind.Audio to setOf("flac", "mp3", "wav", "ogg", "m4a"),
        FileKind.Document to setOf("pdf", "doc", "docx", "txt", "md", "srt", "epub"),
        FileKind.Code to setOf("py", "js", "c", "cpp", "h", "json", "sh"),
        FileKind.Archive to setOf("zip", "7z", "rar", "iso", "tar", "gz"),
    )

    /** The kind of a file from the extension of its name: "Big Buck Bunny.mp4" is a video. */
    fun fileKind(name: String): FileKind {
        val extension = name.substringAfterLast('/').substringAfterLast('.', "").lowercase()
        return fileKinds.firstOrNull { (_, extensions) -> extension in extensions }?.first ?: FileKind.Other
    }

    /** The status after the size of a file: "Done", "Skipped" or "28%". */
    fun fileStatus(progress: Float, skipped: Boolean): String = when {
        skipped -> "Skipped"
        progress >= 1f -> "Done"
        else -> percent(progress)
    }

    // --- The folder view of the files -------------------------------------------------------

    /** "1 file", "5 files". */
    fun fileCount(count: Int): String = if (count == 1) "1 file" else "$count files"

    /** The line above the files: "13 files in 5 folders · all selected, 1.2 GB", "· 8 selected, 640 MB", "· none selected". */
    fun filesHeader(files: Int, folders: Int, selected: Int, selectedBytes: Long): String {
        val where = when (folders) {
            0 -> ""
            1 -> " in 1 folder"
            else -> " in $folders folders"
        }
        val chosen = when {
            selected <= 0 -> "none selected"
            selected >= files -> "all selected, ${size(selectedBytes)}"
            else -> "$selected selected, ${size(selectedBytes)}"
        }
        return fileCount(files) + where + SEPARATOR + chosen
    }

    /** The three priorities of the file and folder menus. */
    fun priorityMenuText(priority: FilePriority): String = when (priority) {
        FilePriority.First -> "Download first"
        FilePriority.High -> "High priority"
        else -> "Normal priority"
    }

    /** The small pill before the line of a file or folder: "High", "First", "Mixed" (null priority), or none. */
    fun priorityBadge(priority: FilePriority?): String? = when (priority) {
        null -> "Mixed"
        FilePriority.High -> "High"
        FilePriority.First -> "First"
        else -> null
    }

    /** What the pill means, for its tooltip and for screen readers. */
    fun priorityBadgeDescription(priority: FilePriority?): String? = when (priority) {
        null -> "Files in this folder have different priorities"
        FilePriority.High -> "High priority"
        FilePriority.First -> "Downloads before the other files"
        else -> null
    }

    /** The toast after a priority from a folder menu: "High priority for 5 files". */
    fun folderPriorityToast(priority: FilePriority, files: Int): String = "${priorityMenuText(priority)} for ${fileCount(files)}"

    /** The muted line of a folder menu above the priorities. */
    fun folderMenuLine(selected: Int, total: Int): String = when {
        selected <= 0 -> "Select files in this folder to set a priority"
        selected >= total -> if (total == 1) "Priority for the file in it" else "Priority for all $total files in it"
        else -> "Priority for the ${fileCount(selected).replace("file", "selected file")} in it"
    }

    fun restoreSelectionText(count: Int): String = "Restore my $count"

    fun restoreSelectionTip(count: Int): String = "Go back to the ${fileCount(count)} you picked before"

    /** The notice over the list while no file is ticked. `restoreCount` is set while "Restore my N" shows. */
    fun noFilesSelectedNotice(restoreCount: Int?): String {
        val text = "No files are selected, so nothing downloads. The torrent is not paused."
        return if (restoreCount == null) text else "$text Tap \u201cRestore my $restoreCount\u201d to get your last picks back."
    }

    const val NONE_SELECTED_TOAST = "No files selected. Nothing downloads now."

    fun allSelectedToast(files: Int): String = "All ${fileCount(files)} selected."

    fun restoredToast(files: Int): String = if (files == 1) "Your 1 picked file is back." else "Your $files picked files are back."

    /** The help under the file list. */
    fun filesHelp(view: FilesView): String {
        val tail = "Untick a file or a folder to skip it."
        return when (view) {
            FilesView.OneFolder -> "Tap a folder to open it. $tail Tap a file, or touch and hold a folder (or \u22ee inside it), for priority and more."
            FilesView.Tree -> "Tap a folder to show or hide what is in it. $tail Tap a file, or touch and hold a folder, for priority and more."
            FilesView.Flat -> "$tail Tap a file, or touch and hold a folder, for priority and more."
        }
    }

    /** The thin bar under a file shows only while the file is partly downloaded. */
    fun showsFileProgress(progress: Float, skipped: Boolean): Boolean = !skipped && (progress > 0f) && (progress < 0.999f)

    // --- Filter chips ---------------------------------------------------------------------

    fun filterGroup(state: SimpleState): FilterGroup = when (state) {
        SimpleState.Seeding -> FilterGroup.Seeding
        SimpleState.Paused -> FilterGroup.Paused
        SimpleState.Error -> FilterGroup.Errors
        else -> FilterGroup.Downloading
    }

    fun matchesFilter(state: SimpleState, filter: FilterGroup): Boolean =
        (filter == FilterGroup.All) || (filterGroup(state) == filter)

    fun filterLabel(group: FilterGroup): String = when (group) {
        FilterGroup.All -> "All"
        FilterGroup.Downloading -> "Downloading"
        FilterGroup.Seeding -> "Seeding"
        FilterGroup.Paused -> "Paused"
        FilterGroup.Errors -> "Errors"
    }

    /** The chips to show, in order. A chip with no torrents is hidden, except "All" and the selected one. */
    fun filterChips(states: List<SimpleState>, selected: FilterGroup): List<FilterChip> {
        val counts = countStates(states)
        val all = listOf(
            FilterGroup.All to states.size,
            FilterGroup.Downloading to counts.downloading,
            FilterGroup.Seeding to counts.seeding,
            FilterGroup.Paused to counts.paused,
            FilterGroup.Errors to counts.errors,
        )
        return all.filter { (group, count) -> (group == FilterGroup.All) || (count > 0) || (group == selected) }
            .map { (group, count) -> FilterChip(group, filterLabel(group), count, group == selected) }
    }

    fun countStates(states: List<SimpleState>): StateCounts {
        var downloading = 0
        var seeding = 0
        var paused = 0
        var errors = 0
        states.forEach { state ->
            when (filterGroup(state)) {
                FilterGroup.Seeding -> seeding += 1
                FilterGroup.Paused -> paused += 1
                FilterGroup.Errors -> errors += 1
                else -> downloading += 1
            }
        }
        return StateCounts(downloading, seeding, paused, errors)
    }

    /** "2 downloading · 2 seeding · 1 paused · 1 error". Parts with zero are left out. "No torrents" when empty. */
    fun summaryLine(counts: StateCounts): String {
        val parts = buildList {
            if (counts.downloading > 0) add("${counts.downloading} downloading")
            if (counts.seeding > 0) add("${counts.seeding} seeding")
            if (counts.paused > 0) add("${counts.paused} paused")
            if (counts.errors == 1) add("1 error") else if (counts.errors > 1) add("${counts.errors} errors")
        }
        return if (parts.isEmpty()) "No torrents" else parts.joinToString(SEPARATOR)
    }

    /** "1 torrent selected", "3 torrents selected" */
    fun selectionLabel(count: Int): String = if (count == 1) "1 torrent selected" else "$count torrents selected"

    /** "3 selected": the shorter label for the top bar of a phone, which also has four buttons. */
    fun shortSelectionLabel(count: Int): String = "$count selected"

    // --- Magnet links ---------------------------------------------------------------------

    private val fullMagnet = Regex("""^magnet:\?(?:\S*&)?xt=urn:bt(?:ih|mh):[a-z0-9]{8,}""", RegexOption.IGNORE_CASE)

    /** True when the text starts with "magnet" (any case, surrounding spaces ignored). */
    fun looksLikeMagnet(text: String): Boolean = text.trim().startsWith("magnet", ignoreCase = true)

    /** True for "magnet:?xt=urn:btih:<8 or more letters or digits>" and for the v2 form "urn:btmh:". */
    fun isFullMagnetLink(text: String): Boolean = fullMagnet.containsMatchIn(text.trim())

    /** True when the "This magnet link is incomplete" error should show. */
    fun isIncompleteMagnetLink(text: String): Boolean =
        looksLikeMagnet(text) && !isFullMagnetLink(text) && (text.trim().length > 7)

    const val INCOMPLETE_MAGNET_TITLE = "This magnet link is incomplete"
    const val INCOMPLETE_MAGNET_TEXT = "It should start with magnet:?xt=urn:btih: followed by the hash. Copy the link again."

    /** The error under the box of the Add sheet. */
    const val NOT_FULL_MAGNET_TEXT = "This is not a full magnet link. It should start with magnet:?xt=urn:btih:"

    // --- Trackers -------------------------------------------------------------------------

    private val trackerAddress = Regex("""^(?:udp|https?|wss)://\S+$""", RegexOption.IGNORE_CASE)

    /** A valid line starts with udp://, http://, https:// or wss:// and has no spaces. */
    fun isTrackerAddress(line: String): Boolean = trackerAddress.matches(line)

    fun parseTrackerLines(text: String): TrackerLines {
        val lines = mutableListOf<String>()
        var firstInvalid = 0
        text.split('\n').forEach { raw ->
            val line = raw.trim()
            if (line.isEmpty()) {
                return@forEach
            }
            lines.add(line)
            if ((firstInvalid == 0) && !isTrackerAddress(line)) {
                firstInvalid = lines.size
            }
        }
        return TrackerLines(lines, firstInvalid)
    }

    /** "Line 2 is not a tracker address." */
    fun trackerErrorText(line: Int): String = "Line $line is not a tracker address."

    /** "Type an address to start", "Add 1 tracker", "Add 2 trackers" */
    fun trackerConfirmText(count: Int): String = when {
        count <= 0 -> "Type an address to start"
        count == 1 -> "Add 1 tracker"
        else -> "Add $count trackers"
    }

    /** "1 tracker added", "2 trackers added" */
    fun trackersAddedToastTitle(count: Int): String = if (count == 1) "1 tracker added" else "$count trackers added"

    /** "To every torrent, and to new ones", or "To <name>" */
    fun trackersAddedToastText(toAllTorrents: Boolean, torrentName: String): String =
        if (toAllTorrents || torrentName.isEmpty()) "To every torrent, and to new ones" else "To $torrentName"

    /** "Trackers help find more peers. These are added to <name>." or "... added to every torrent." */
    fun addTrackersDescription(toAllTorrents: Boolean, torrentName: String): String =
        if (toAllTorrents || torrentName.isEmpty()) {
            "Trackers help find more peers. These are added to every torrent."
        } else {
            "Trackers help find more peers. These are added to $torrentName."
        }

    /** The badge of a tracker row. */
    fun trackerBadge(status: TrackerStatus): String = when (status) {
        TrackerStatus.Working -> "Working"
        TrackerStatus.NotWorking -> "Not working"
        TrackerStatus.NotContacted -> "Not contacted yet"
        TrackerStatus.Paused -> "Paused"
    }

    /** The note under the tracker list, or an empty text when nothing needs saying. */
    fun trackerFootnote(statuses: List<TrackerStatus>): String = when {
        statuses.isEmpty() -> "No trackers. This torrent finds peers through DHT only. Add trackers to find more."
        TrackerStatus.NotWorking !in statuses -> ""
        statuses.size > 1 -> "Other trackers and DHT still find peers."
        else -> "DHT still finds peers."
    }

    // --- Search ---------------------------------------------------------------------------

    /**
     * Case-insensitive "contains" on the torrent name, then on the file names.
     * `lowerCaseFileNames` is what is searched; `originalFileNames` (same order) is what the note shows.
     * An empty query and a query that looks like a magnet link match everything.
     */
    fun matchTorrent(
        query: String,
        torrentName: String,
        lowerCaseFileNames: List<String>,
        originalFileNames: List<String> = emptyList(),
    ): SearchMatch {
        val needle = query.trim().lowercase()
        if (needle.isEmpty() || looksLikeMagnet(needle) || torrentName.contains(needle, ignoreCase = true)) {
            return SearchMatch(true)
        }
        var firstHit = ""
        var hits = 0
        lowerCaseFileNames.forEachIndexed { index, name ->
            if (!name.contains(needle)) {
                return@forEachIndexed
            }
            if (hits == 0) {
                firstHit = originalFileNames.getOrNull(index) ?: name
            }
            hits += 1
        }
        return when (hits) {
            0 -> SearchMatch(false)
            1 -> SearchMatch(true, "File match: $firstHit")
            else -> SearchMatch(true, "File match: $firstHit and ${hits - 1} more")
        }
    }

    // --- Sorting --------------------------------------------------------------------------

    /** All fields, in the order of the "Sort by" list. */
    val sortFields: List<SortField> = SortField.entries

    fun fieldLabel(field: SortField): String = when (field) {
        SortField.DateAdded -> "Date added"
        SortField.Name -> "Name"
        SortField.Size -> "Size"
        SortField.Progress -> "Progress"
        SortField.Status -> "Status"
        SortField.DownloadSpeed -> "Download speed"
        SortField.UploadSpeed -> "Upload speed"
        SortField.Ratio -> "Ratio"
    }

    /** Name and Status start ascending (A to Z); the rest start descending. */
    fun defaultOrder(field: SortField): SortOrder =
        if ((field == SortField.Name) || (field == SortField.Status)) SortOrder.Ascending else SortOrder.Descending

    /** "Newest first"/"Oldest first", "A to Z"/"Z to A", "Largest first"/"Smallest first", "Highest first"/"Lowest first" */
    fun orderButtonText(field: SortField, order: SortOrder): String {
        val ascending = order == SortOrder.Ascending
        return when (field) {
            SortField.DateAdded -> if (ascending) "Oldest first" else "Newest first"
            SortField.Name, SortField.Status -> if (ascending) "A to Z" else "Z to A"
            SortField.Size -> if (ascending) "Smallest first" else "Largest first"
            else -> if (ascending) "Lowest first" else "Highest first"
        }
    }

    /** Negative, zero or positive for the plain ascending order of the field. */
    fun compare(left: TorrentSnapshot, right: TorrentSnapshot, field: SortField): Int {
        val result = when (field) {
            SortField.DateAdded -> left.addedOn.compareTo(right.addedOn)
            SortField.Name -> left.name.compareTo(right.name, ignoreCase = true)
            SortField.Size -> left.wantedSize.compareTo(right.wantedSize)
            SortField.Progress -> left.progress.compareTo(right.progress)
            SortField.Status -> stateWord(left.state).compareTo(stateWord(right.state), ignoreCase = true)
            SortField.DownloadSpeed -> left.downloadSpeed.compareTo(right.downloadSpeed)
            SortField.UploadSpeed -> left.uploadSpeed.compareTo(right.uploadSpeed)
            SortField.Ratio -> left.ratio.compareTo(right.ratio)
        }
        return result.coerceIn(-1, 1)
    }

    /** True when left belongs above right. Equal values fall back to date added, newest first, in both orders. */
    fun sortsBefore(left: TorrentSnapshot, right: TorrentSnapshot, field: SortField, order: SortOrder): Boolean {
        val result = compare(left, right, field)
        if (result != 0) {
            return if (order == SortOrder.Ascending) result < 0 else result > 0
        }
        return right.addedOn < left.addedOn
    }

    /** A comparator for `sortedWith` that follows sortsBefore(). */
    fun comparator(field: SortField, order: SortOrder): Comparator<TorrentSnapshot> = Comparator { left, right ->
        when {
            sortsBefore(left, right, field, order) -> -1
            sortsBefore(right, left, field, order) -> 1
            else -> 0
        }
    }

    // --- Add, remove, pause and resume texts --------------------------------------------------

    /** "Paste a link or choose files", "Tick at least one file", "Download 1 file, 702 MB", "Download 3 files, 6.1 GB" */
    fun addConfirmText(sourceReady: Boolean, selectedFiles: Int, selectedBytes: Long): String = when {
        !sourceReady -> "Paste a link or choose files"
        selectedFiles <= 0 -> "Tick at least one file"
        selectedFiles == 1 -> "Download 1 file, ${size(selectedBytes)}"
        else -> "Download $selectedFiles files, ${size(selectedBytes)}"
    }

    /** The confirm button is enabled when a source is there and at least one file is ticked. */
    fun isAddConfirmEnabled(sourceReady: Boolean, selectedFiles: Int): Boolean = sourceReady && (selectedFiles > 0)

    /** For a magnet link whose file list has not arrived yet. */
    const val ADD_ALL_FILES_TEXT = "Add now"

    /** "Torrent added", "3 torrents added" */
    fun addedToastTitle(count: Int): String = if (count == 1) "Torrent added" else "$count torrents added"

    /** "Added Big Buck Bunny": the toast after a torrent was added without the Add torrent screen. */
    fun addedRightAwayTitle(name: String): String = "Added $name"

    /** "All files, to Download/sTorrent. It starts when the file list arrives." */
    fun addedRightAwayText(waitsForFileList: Boolean, savePath: String): String =
        "All files, to ${friendlyPath(savePath)}." + if (waitsForFileList) " It starts when the file list arrives." else ""

    const val ALREADY_ADDED_TITLE = "This torrent is already in the list"

    /** "Saving to Download/sTorrent" */
    fun addedToastText(savePath: String): String = "Saving to ${friendlyPath(savePath)}"

    /** "31.2 GB free" */
    fun freeSpaceText(bytes: Long): String = "${size(bytes)} free"

    /** "This torrent needs 5.8 GB and the phone has 3.7 GB free." */
    fun notEnoughSpaceText(neededBytes: Long, freeBytes: Long): String =
        "This torrent needs ${size(neededBytes)} and the phone has ${size(freeBytes)} free."

    /** "1 of 3 files could not be added" */
    fun someNotAddedTitle(failed: Int, total: Int): String =
        if (total == 1) "The file could not be added" else "$failed of $total files could not be added"

    /** "holiday.torrent is damaged or is not a torrent file. The other 2 were added." */
    fun someNotAddedText(firstMessage: String, added: Int): String = when (added) {
        0 -> firstMessage
        1 -> "$firstMessage The other 1 was added."
        else -> "$firstMessage The other $added were added."
    }

    /** "Remove this torrent?", "Remove 3 torrents?" */
    fun removeTitle(count: Int): String = if (count == 1) "Remove this torrent?" else "Remove $count torrents?"

    /** "<name> leaves the list. The downloaded files stay on your phone." and the other three forms. */
    fun removeDescription(count: Int, firstName: String, deleteFiles: Boolean): String {
        val lead = if (count == 1) "$firstName leaves the list." else "They leave the list."
        val rest = if (deleteFiles) {
            "The downloaded files are deleted from your phone. This cannot be undone."
        } else {
            "The downloaded files stay on your phone."
        }
        return "$lead $rest"
    }

    /** "Remove", "Remove and delete files" */
    fun removeConfirmText(deleteFiles: Boolean): String = if (deleteFiles) "Remove and delete files" else "Remove"

    /** "Torrent removed", "3 torrents removed" */
    fun removedToastTitle(count: Int): String = if (count == 1) "Torrent removed" else "$count torrents removed"

    /** "Files kept on your phone", "Files deleted" */
    fun removedToastText(filesDeleted: Boolean): String = if (filesDeleted) "Files deleted" else "Files kept on your phone"

    /** "3 paused" */
    fun pausedToastTitle(count: Int): String = "$count paused"

    /** "3 resumed" */
    fun resumedToastTitle(count: Int): String = "$count resumed"

    fun pauseManyText(count: Int): String = "Pause $count torrents"

    fun resumeManyText(count: Int): String = "Resume $count torrents"

    fun removeManyText(count: Int): String = "Remove $count torrents"

    // --- Details ----------------------------------------------------------------------------

    /**
     * The line next to the state badge. The badge already says the state, so the line does not repeat it:
     * an error shows its plain sentence, and "Seeding, 702 MB · ..." becomes "702 MB · ...".
     */
    fun detailsStatusLine(torrent: TorrentSnapshot, offline: Boolean = false): String {
        if (torrent.state == SimpleState.Error) {
            return upperFirst(torrent.errorText.ifEmpty { "something went wrong" })
        }
        val line = statusLine(torrent, offline)
        val prefix = stateWord(torrent.state) + ", "
        return if (line.startsWith(prefix)) upperFirst(line.removePrefix(prefix)) else line
    }

    private fun upperFirst(text: String): String = text.replaceFirstChar { it.uppercaseChar() }

    /** "Today, 10:00", "Yesterday, 9:30 AM", "16 Dec 2026, 10:00". Empty when the date is unknown. */
    fun addedText(addedOn: Long, now: Long, zone: ZoneId, is24Hour: Boolean): String {
        if (addedOn <= 0) {
            return ""
        }
        val added = Instant.ofEpochMilli(addedOn).atZone(zone)
        val today = Instant.ofEpochMilli(now).atZone(zone).toLocalDate()
        val time = added.format(DateTimeFormatter.ofPattern(if (is24Hour) "HH:mm" else "h:mm a", Locale.US))
        return when (ChronoUnit.DAYS.between(added.toLocalDate(), today)) {
            0L -> "Today, $time"
            1L -> "Yesterday, $time"
            else -> "${added.format(DateTimeFormatter.ofPattern("d MMM yyyy", Locale.US))}, $time"
        }
    }

    /** "4 connected of 96" when the swarm is known to be larger than what is connected, else "4 connected". */
    /** "12 of 48", or "12" when the total is not more. */
    fun countOf(connected: Int, total: Int): String = if (total > connected) "$connected of $total" else "$connected"

    /** "5.8 GB of 6.1 GB" */
    fun ofText(part: String, whole: String): String = "$part of $whole"

    /** "1 min ago", "40 s ago", "25 min ago", "1 hour ago", "3 hours ago", "2 days ago" for a time span in milliseconds. */
    fun agoText(millis: Long): String {
        val seconds = (millis / 1000).coerceAtLeast(0)
        return when {
            seconds < 60 -> "$seconds s ago"
            seconds < 3600 -> "${seconds / 60} min ago"
            seconds < 2 * 3600 -> "1 hour ago"
            seconds < 2 * 86_400 -> "${seconds / 3600} hours ago"
            else -> "${seconds / 86_400} days ago"
        }
    }

    fun swarmText(connected: Int, total: Int): String =
        if (total > connected) "$connected connected of $total" else "$connected connected"

    /** The speeds of a peer: "↓1.2 MB/s · ↑64 KB/s", or "Idle". */
    fun peerSpeedText(downloadSpeed: Long, uploadSpeed: Long): String {
        val parts = buildList {
            if (downloadSpeed > 0) add(downSpeed(downloadSpeed))
            if (uploadSpeed > 0) add(upSpeed(uploadSpeed))
        }
        return if (parts.isEmpty()) "Idle" else parts.joinToString(SEPARATOR)
    }

    /** The note under the peer list. */
    fun peerNote(shown: Int, connected: Int, running: Boolean, known: Int = connected): String {
        val more = (known - connected).coerceAtLeast(0)
        val waiting = when {
            more == 1 -> " sTorrent knows 1 more peer and keeps trying to connect."
            more > 1 -> " sTorrent knows $more more peers and keeps trying to connect."
            else -> ""
        }
        return when {
            shown > 0 && connected <= 1 -> "Showing the 1 connected peer.$waiting"
            shown > 0 && shown < connected -> "Showing $shown of $connected connected peers.$waiting"
            shown > 0 -> "Showing all $connected connected peers.$waiting"
            running && more > 0 ->
                "No connected peers yet. sTorrent knows ${countWord(more, "peer")} and keeps trying. " +
                    "Two phones on mobile data often cannot reach each other: put one of them on Wi-Fi."
            running -> "No peers yet. Still looking."
            else -> "No peers while the torrent is not running."
        }
    }

    private fun countWord(count: Int, word: String): String = if (count == 1) "1 $word" else "$count ${word}s"

    /** "Tracker", "DHT", "PeX", "Same Wi-Fi", "Saved" and "Incoming". */
    fun peerSourceName(source: PeerSource): String = when (source) {
        PeerSource.Tracker -> "Tracker"
        PeerSource.Dht -> "DHT"
        PeerSource.Pex -> "PeX"
        PeerSource.Lsd -> "Same Wi-Fi"
        PeerSource.Saved -> "Saved"
        PeerSource.Incoming -> "Incoming"
    }

    /** "Tracker, DHT" for the row of a peer; empty when the engine did not say. */
    fun peerSourcesText(sources: Set<PeerSource>): String =
        PeerSource.entries.filter { it in sources }.joinToString(", ") { peerSourceName(it) }

    /** "Found through: Tracker 2 · DHT 1 · PeX 1", over the peers shown; empty when there are none. */
    fun peerSourcesSummary(peers: List<Set<PeerSource>>): String {
        val counts = PeerSource.entries.map { source -> source to peers.count { source in it } }.filter { it.second > 0 }
        if (counts.isEmpty()) {
            return ""
        }
        return "Found through: " + counts.joinToString(SEPARATOR) { (source, count) -> "${peerSourceName(source)} $count" }
    }

    fun peersCopiedToastTitle(count: Int): String = if (count == 1) "1 peer address copied" else "$count peer addresses copied"

    fun trackersCopiedToastTitle(count: Int): String = if (count == 1) "1 tracker address copied" else "$count tracker addresses copied"

    /** The line of the Add sheet about the default trackers; empty when none are added. */
    fun addSheetTrackersNote(defaultTrackers: Int, isPrivate: Boolean): String = when {
        isPrivate -> "Private torrent: only its own trackers are used."
        defaultTrackers == 1 -> "Your 1 default tracker is added too, to find more peers. Change it in Settings."
        defaultTrackers > 1 -> "Your $defaultTrackers default trackers are added too, to find more peers. Change them in Settings."
        else -> ""
    }

    /** The note above the trackers when some come from the default list, or when the torrent is private. */
    fun defaultTrackersNote(defaults: Int, isPrivate: Boolean): String = when {
        isPrivate -> "Private torrent: only its own trackers are used, without DHT or default trackers."
        defaults == 1 -> "1 tracker comes from your default trackers. Change the list in Settings."
        defaults > 1 -> "$defaults trackers come from your default trackers. Change the list in Settings."
        else -> ""
    }

    /** A path for people: "/storage/emulated/0/Download/sTorrent" reads "Download/sTorrent". */
    fun friendlyPath(path: String): String {
        val prefix = "/storage/emulated/0/"
        return if (path.startsWith(prefix) && (path.length > prefix.length)) path.removePrefix(prefix) else path
    }
}
