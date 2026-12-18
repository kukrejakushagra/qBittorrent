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
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.time.ZoneOffset

// The same cases as test/testminimalutils.cpp on the desktop, where they apply, and the Android additions.
class FormatTest {
    private val kb = 1024L
    private val mb = kb * 1024
    private val gb = mb * 1024

    private fun torrent(
        state: SimpleState,
        progress: Float,
        wantedSize: Long,
        name: String = "sample",
        addedOn: Long = 1_000_000,
    ) = TorrentSnapshot(
        id = name,
        name = name,
        state = state,
        progress = progress,
        wantedSize = wantedSize,
        totalSize = wantedSize,
        downloadSpeed = 0,
        uploadSpeed = 0,
        etaSeconds = -1,
        ratio = 0f,
        addedOn = addedOn,
        savePath = "/storage/emulated/0/Download/sTorrent",
    )

    @Test
    fun size() {
        assertEquals("1 KB", Format.size(0))
        assertEquals("1 KB", Format.size(-5))
        assertEquals("1 KB", Format.size(1023))
        assertEquals("1 KB", Format.size(1024))
        assertEquals("10 KB", Format.size(10 * kb))
        assertEquals("1 MB", Format.size(mb - 1))
        assertEquals("1 MB", Format.size(mb))
        assertEquals("1.2 MB", Format.size((1.2 * mb).toLong()))
        assertEquals("57 MB", Format.size(57 * mb))
        assertEquals("57.5 MB", Format.size((57.5 * mb).toLong()))
        assertEquals("362 MB", Format.size(362 * mb))
        assertEquals("702 MB", Format.size(702 * mb))
        assertEquals("1.0 GB", Format.size(gb - 1))
        assertEquals("1.0 GB", Format.size(gb))
        assertEquals("1.3 GB", Format.size(1331 * mb))
        assertEquals("5.8 GB", Format.size(5939 * mb))
        assertEquals("4.4 GB", Format.size(4480 * mb))
    }

    @Test
    fun speed() {
        assertEquals("0 KB/s", Format.speed(0))
        assertEquals("0 KB/s", Format.speed(-1))
        assertEquals("672 KB/s", Format.speed(672 * kb))
        assertEquals("420 KB/s", Format.speed(420 * kb))
        assertEquals("1.0 MB/s", Format.speed(mb - 1))
        assertEquals("1.0 MB/s", Format.speed(mb))
        assertEquals("3.2 MB/s", Format.speed((3.2 * mb).toLong()))
        assertEquals("5.3 MB/s", Format.speed((5.3 * mb).toLong()))
    }

    @Test
    fun timeLeft() {
        assertEquals("", Format.timeLeft(-1))
        assertEquals("", Format.timeLeft(8_640_000))
        assertEquals("1 min left", Format.timeLeft(0))
        assertEquals("1 min left", Format.timeLeft(20))
        assertEquals("16 min left", Format.timeLeft(16 * 60))
        assertEquals("59 min left", Format.timeLeft(59 * 60))
        assertEquals("1 h left", Format.timeLeft(60 * 60))
        assertEquals("3 h left", Format.timeLeft(3 * 3600))
        assertEquals("2 h left", Format.timeLeft(100 * 60))
    }

    @Test
    fun ratioAndPercent() {
        assertEquals("1.42", Format.ratio(1.42f))
        assertEquals("0.00", Format.ratio(0f))
        assertEquals("2.05", Format.ratio(2.049f))
        assertEquals("∞", Format.ratio(-1f))
        assertEquals("∞", Format.ratio(9999f))
        assertEquals("∞", Format.ratio(Float.NaN))

        assertEquals("0%", Format.percent(0f))
        assertEquals("64%", Format.percent(0.64f))
        assertEquals("29%", Format.percent(0.29f))
        assertEquals("99%", Format.percent(0.999f))
        assertEquals("100%", Format.percent(1f))
        assertEquals("100%", Format.percent(1.5f))
        assertEquals("0%", Format.percent(-0.2f))
    }

    @Test
    fun statusLine() {
        val downloading = torrent(SimpleState.Downloading, 0.64f, 5939 * mb)
            .copy(downloadSpeed = (3.2 * mb).toLong(), etaSeconds = 16 * 60)
        assertEquals("64% of 5.8 GB · \u21933.2 MB/s · 16 min left", Format.statusLine(downloading))
        assertEquals("64% of 5.8 GB · \u21933.2 MB/s", Format.statusLine(downloading.copy(etaSeconds = -1)))
        assertEquals("Waiting for a connection · 64% of 5.8 GB", Format.statusLine(downloading, offline = true))

        val seeding = torrent(SimpleState.Seeding, 1f, 702 * mb).copy(ratio = 1.42f, uploadSpeed = 420 * kb, isFinished = true)
        assertEquals("Seeding, 702 MB · ratio 1.42 · \u2191420 KB/s", Format.statusLine(seeding))
        assertEquals("Waiting for a connection · 100% of 702 MB", Format.statusLine(seeding, offline = true))

        val paused = torrent(SimpleState.Paused, 0.3f, 1331 * mb)
        assertEquals("Paused at 30% of 1.3 GB", Format.statusLine(paused))
        assertEquals("Paused at 30% of 1.3 GB", Format.statusLine(paused, offline = true))

        val pausedFinished = torrent(SimpleState.Paused, 1f, 362 * mb).copy(isFinished = true)
        assertEquals("Paused, finished · 362 MB", Format.statusLine(pausedFinished))

        val stalled = torrent(SimpleState.Stalled, 0.12f, 4480 * mb)
        assertEquals("Stalled at 12% of 4.4 GB · no seeds right now", Format.statusLine(stalled))
        assertEquals("Waiting for a connection · 12% of 4.4 GB", Format.statusLine(stalled, offline = true))

        val error = torrent(SimpleState.Error, 1f, 545 * mb).copy(errorText = "files are missing from /storage/emulated/0/Movies")
        assertEquals("Error: files are missing from /storage/emulated/0/Movies", Format.statusLine(error))
        assertEquals("Error: files are missing from /storage/emulated/0/Movies", Format.statusLine(error, offline = true))
        assertEquals("Error: something went wrong", Format.statusLine(error.copy(errorText = "")))

        assertEquals("Checking files · 40%", Format.statusLine(torrent(SimpleState.Checking, 0.4f, gb)))
        assertEquals("Getting torrent details", Format.statusLine(torrent(SimpleState.FetchingMetadata, 0f, 0)))
        assertEquals("Waiting for its turn · 0% of 1.3 GB", Format.statusLine(torrent(SimpleState.Queued, 0f, 1331 * mb)))
    }

    @Test
    fun detailsStatusLine() {
        val seeding = torrent(SimpleState.Seeding, 1f, 702 * mb).copy(ratio = 1.42f, uploadSpeed = 420 * kb)
        assertEquals("702 MB · ratio 1.42 · \u2191420 KB/s", Format.detailsStatusLine(seeding))
        val error = torrent(SimpleState.Error, 1f, 545 * mb).copy(errorText = "files are missing from /sdcard")
        assertEquals("Files are missing from /sdcard", Format.detailsStatusLine(error))
        val paused = torrent(SimpleState.Paused, 0.3f, 1331 * mb)
        assertEquals("Paused at 30% of 1.3 GB", Format.detailsStatusLine(paused))
    }

    @Test
    fun stateWordsAndRunning() {
        assertEquals("Downloading", Format.stateWord(SimpleState.Downloading))
        assertEquals("Seeding", Format.stateWord(SimpleState.Seeding))
        assertEquals("Paused", Format.stateWord(SimpleState.Paused))
        assertEquals("Stalled", Format.stateWord(SimpleState.Stalled))
        assertEquals("Error", Format.stateWord(SimpleState.Error))
        assertEquals("Checking", Format.stateWord(SimpleState.Checking))
        assertEquals("Getting details", Format.stateWord(SimpleState.FetchingMetadata))
        assertEquals("Queued", Format.stateWord(SimpleState.Queued))

        assertTrue(Format.isRunning(SimpleState.Downloading))
        assertTrue(Format.isRunning(SimpleState.Stalled))
        assertTrue(Format.isRunning(SimpleState.Seeding))
        assertFalse(Format.isRunning(SimpleState.Paused))
        assertFalse(Format.isRunning(SimpleState.Error))
    }

    @Test
    fun miniStateText() {
        val downloading = torrent(SimpleState.Downloading, 0.5f, gb).copy(downloadSpeed = (3.2 * mb).toLong())
        assertEquals("3.2 MB/s", Format.miniStateText(downloading))
        assertEquals("Waiting", Format.miniStateText(downloading, offline = true))
        assertEquals("Seeding", Format.miniStateText(torrent(SimpleState.Seeding, 1f, gb)))
        assertEquals("Paused", Format.miniStateText(torrent(SimpleState.Paused, 0.1f, gb)))
        assertEquals("Stalled", Format.miniStateText(torrent(SimpleState.Stalled, 0.1f, gb)))
        assertEquals("Error", Format.miniStateText(torrent(SimpleState.Error, 0.1f, gb), offline = true))
    }

    @Test
    fun fileTexts() {
        assertEquals("1.2 GB of 1.2 GB selected", Format.selectedSizeText(1228 * mb, 1228 * mb))
        assertEquals("1.1 GB · 28% · 1.9 MB/s", Format.fileLine(1170 * mb, 0.28f, false, (1.9 * mb).toLong(), true))
        assertEquals("1.1 GB · 28%", Format.fileLine(1170 * mb, 0.28f, false, 0, false))
        assertEquals("57 MB · Done", Format.fileLine(57 * mb, 1f, false, 0, true))
        assertEquals("10 KB · Skipped", Format.fileLine(10 * kb, 0f, true, 0, true))
    }

    @Test
    fun filterGroups() {
        assertEquals(FilterGroup.Downloading, Format.filterGroup(SimpleState.Downloading))
        assertEquals(FilterGroup.Downloading, Format.filterGroup(SimpleState.Stalled))
        assertEquals(FilterGroup.Downloading, Format.filterGroup(SimpleState.Checking))
        assertEquals(FilterGroup.Downloading, Format.filterGroup(SimpleState.FetchingMetadata))
        assertEquals(FilterGroup.Downloading, Format.filterGroup(SimpleState.Queued))
        assertEquals(FilterGroup.Seeding, Format.filterGroup(SimpleState.Seeding))
        assertEquals(FilterGroup.Paused, Format.filterGroup(SimpleState.Paused))
        assertEquals(FilterGroup.Errors, Format.filterGroup(SimpleState.Error))

        assertTrue(Format.matchesFilter(SimpleState.Error, FilterGroup.All))
        assertTrue(Format.matchesFilter(SimpleState.Stalled, FilterGroup.Downloading))
        assertFalse(Format.matchesFilter(SimpleState.Stalled, FilterGroup.Seeding))

        val states = listOf(
            SimpleState.Downloading, SimpleState.Downloading, SimpleState.Seeding, SimpleState.Seeding,
            SimpleState.Stalled, SimpleState.Error, SimpleState.Paused, SimpleState.Paused,
        )
        assertEquals(
            listOf(
                FilterChip(FilterGroup.All, "All", 8, true),
                FilterChip(FilterGroup.Downloading, "Downloading", 3, false),
                FilterChip(FilterGroup.Seeding, "Seeding", 2, false),
                FilterChip(FilterGroup.Paused, "Paused", 2, false),
                FilterChip(FilterGroup.Errors, "Errors", 1, false),
            ),
            Format.filterChips(states, FilterGroup.All),
        )

        // chips without torrents are hidden, except "All" and the selected one
        assertEquals(
            listOf(
                FilterChip(FilterGroup.All, "All", 1, false),
                FilterChip(FilterGroup.Seeding, "Seeding", 1, false),
                FilterChip(FilterGroup.Errors, "Errors", 0, true),
            ),
            Format.filterChips(listOf(SimpleState.Seeding), FilterGroup.Errors),
        )

        val none = Format.filterChips(emptyList(), FilterGroup.All)
        assertEquals(1, none.size)
        assertEquals(0, none[0].count)
    }

    @Test
    fun totals() {
        assertEquals("\u21935.3 MB/s · \u2191672 KB/s", Format.speedLine((5.3 * mb).toLong(), 672 * kb))
        assertEquals("\u21930 KB/s · \u21910 KB/s", Format.speedLine(0, 0))
        assertEquals("Offline", Format.speedLine(5 * mb, kb, offline = true))

        assertEquals("1 torrent selected", Format.selectionLabel(1))
        assertEquals("3 torrents selected", Format.selectionLabel(3))
        assertEquals("3 selected", Format.shortSelectionLabel(3))

        val counts = Format.countStates(
            listOf(SimpleState.Downloading, SimpleState.Stalled, SimpleState.Seeding, SimpleState.Seeding, SimpleState.Error),
        )
        assertEquals(StateCounts(2, 2, 0, 1), counts)
        assertEquals("2 downloading · 2 seeding · 1 error", Format.summaryLine(counts))
        assertEquals("1 downloading · 3 paused · 2 errors", Format.summaryLine(StateCounts(1, 0, 3, 2)))
        assertEquals("No torrents", Format.summaryLine(StateCounts()))
    }

    @Test
    fun magnet() {
        assertTrue(Format.looksLikeMagnet("magnet"))
        assertTrue(Format.looksLikeMagnet("  MAGNET:?xt"))
        assertFalse(Format.looksLikeMagnet("ubuntu magnet"))
        assertFalse(Format.looksLikeMagnet(""))

        assertTrue(Format.isFullMagnetLink("magnet:?xt=urn:btih:0123456789abcdef"))
        assertTrue(Format.isFullMagnetLink("  Magnet:?XT=urn:btih:C12FE1C06BBA254A9DC9F519B335AA7C1367A88A&dn=name  "))
        assertTrue(Format.isFullMagnetLink("magnet:?xt=urn:btmh:1220caf1e1c30e81cb361b9ee167c4aa64228a7fa4fa9f6105232b28ad099f3a302e"))
        assertTrue(Format.isFullMagnetLink("magnet:?dn=name&xt=urn:btih:0123456789abcdef"))
        assertFalse(Format.isFullMagnetLink("magnet:?xt=urn:btih:abc"))
        assertFalse(Format.isFullMagnetLink("magnet:?xt=urn:btih:"))
        assertFalse(Format.isFullMagnetLink("magnet:"))
        assertFalse(Format.isFullMagnetLink("http://example.org/a.torrent"))
        assertFalse(Format.isFullMagnetLink("see magnet:?xt=urn:btih:0123456789abcdef"))

        assertFalse(Format.isIncompleteMagnetLink("magnet"))
        assertFalse(Format.isIncompleteMagnetLink("magnet:"))
        assertTrue(Format.isIncompleteMagnetLink("magnet:?"))
        assertTrue(Format.isIncompleteMagnetLink("magnet:?xt=urn:btih:abc"))
        assertFalse(Format.isIncompleteMagnetLink("magnet:?xt=urn:btih:0123456789abcdef"))
        assertFalse(Format.isIncompleteMagnetLink("ubuntu iso"))
    }

    @Test
    fun trackers() {
        assertTrue(Format.isTrackerAddress("udp://tracker.example.org:6969/announce"))
        assertTrue(Format.isTrackerAddress("http://tracker.example.org/announce"))
        assertTrue(Format.isTrackerAddress("https://tracker.example.org/announce"))
        assertTrue(Format.isTrackerAddress("wss://tracker.example.org"))
        assertFalse(Format.isTrackerAddress("ftp://tracker.example.org"))
        assertFalse(Format.isTrackerAddress("tracker.example.org:6969"))
        assertFalse(Format.isTrackerAddress("udp://"))
        assertFalse(Format.isTrackerAddress("udp://a b"))

        val empty = Format.parseTrackerLines("  \n\n")
        assertTrue(empty.lines.isEmpty())
        assertEquals(0, empty.firstInvalidLine)
        assertFalse(empty.isValid)

        val good = Format.parseTrackerLines("  udp://a.example:1/announce  \n\nhttps://b.example/announce\n")
        assertEquals(listOf("udp://a.example:1/announce", "https://b.example/announce"), good.lines)
        assertEquals(0, good.firstInvalidLine)
        assertTrue(good.isValid)

        val bad = Format.parseTrackerLines("udp://a.example:1/announce\n\nbad\nalso bad")
        assertEquals(3, bad.lines.size)
        assertEquals(2, bad.firstInvalidLine)
        assertFalse(bad.isValid)

        val windowsLines = Format.parseTrackerLines("udp://a.example:1/announce\r\nudp://b.example:1/announce\r\n")
        assertEquals(2, windowsLines.lines.size)
        assertTrue(windowsLines.isValid)

        assertEquals("Line 2 is not a tracker address.", Format.trackerErrorText(2))
        assertEquals("Type an address to start", Format.trackerConfirmText(0))
        assertEquals("Add 1 tracker", Format.trackerConfirmText(1))
        assertEquals("Add 2 trackers", Format.trackerConfirmText(2))
        assertEquals("1 tracker added", Format.trackersAddedToastTitle(1))
        assertEquals("2 trackers added", Format.trackersAddedToastTitle(2))
        assertEquals("To every torrent, and to new ones", Format.trackersAddedToastText(true, "x"))
        assertEquals("To Big Buck Bunny", Format.trackersAddedToastText(false, "Big Buck Bunny"))
        assertEquals("Trackers help find more peers. These are added to Big Buck Bunny.", Format.addTrackersDescription(false, "Big Buck Bunny"))
        assertEquals("Trackers help find more peers. These are added to every torrent.", Format.addTrackersDescription(true, "x"))
    }

    @Test
    fun trackerRows() {
        assertEquals("Working", Format.trackerBadge(TrackerStatus.Working))
        assertEquals("Not working", Format.trackerBadge(TrackerStatus.NotWorking))
        assertEquals("Not contacted yet", Format.trackerBadge(TrackerStatus.NotContacted))
        assertEquals("Paused", Format.trackerBadge(TrackerStatus.Paused))

        assertEquals(
            "No trackers. This torrent finds peers through DHT only. Add trackers to find more.",
            Format.trackerFootnote(emptyList()),
        )
        assertEquals("", Format.trackerFootnote(listOf(TrackerStatus.Working, TrackerStatus.NotContacted)))
        assertEquals("Other trackers and DHT still find peers.", Format.trackerFootnote(listOf(TrackerStatus.Working, TrackerStatus.NotWorking)))
        assertEquals("DHT still finds peers.", Format.trackerFootnote(listOf(TrackerStatus.NotWorking)))
    }

    @Test
    fun search() {
        val name = "Big Buck Bunny (2008) 4K"
        val files = listOf("bbb_sunflower_2160p_60fps.mp4", "BBB_Soundtrack.flac", "poster.png", "license.txt")
        val lower = files.map { it.lowercase() }

        assertEquals(SearchMatch(true), Format.matchTorrent("", name, lower, files))
        assertEquals(SearchMatch(true), Format.matchTorrent("   ", name, lower, files))
        assertEquals(SearchMatch(true), Format.matchTorrent("bunny", name, lower, files))
        assertEquals(SearchMatch(true), Format.matchTorrent(" BUCK ", name, lower, files))
        assertEquals(SearchMatch(true, "File match: BBB_Soundtrack.flac"), Format.matchTorrent("Soundtrack", name, lower, files))
        assertEquals(SearchMatch(true, "File match: bbb_sunflower_2160p_60fps.mp4 and 1 more"), Format.matchTorrent("bbb", name, lower, files))
        assertEquals(SearchMatch(true, "File match: bbb_sunflower_2160p_60fps.mp4 and 3 more"), Format.matchTorrent(".", name, lower, files))
        assertEquals(SearchMatch(false), Format.matchTorrent("ubuntu", name, lower, files))
        assertEquals(SearchMatch(false), Format.matchTorrent("ubuntu", name, emptyList(), emptyList()))
        // a magnet link in the box never filters
        assertEquals(SearchMatch(true), Format.matchTorrent("magnet:?xt=urn:btih:0123456789abcdef", name, lower, files))
        // without the original names the note shows what was searched
        assertEquals(SearchMatch(true, "File match: poster.png"), Format.matchTorrent("poster", name, lower))
    }

    @Test
    fun sortTexts() {
        assertEquals(8, Format.sortFields.size)
        assertEquals(SortField.DateAdded, Format.sortFields.first())

        assertEquals("Date added", Format.fieldLabel(SortField.DateAdded))
        assertEquals("Name", Format.fieldLabel(SortField.Name))
        assertEquals("Size", Format.fieldLabel(SortField.Size))
        assertEquals("Progress", Format.fieldLabel(SortField.Progress))
        assertEquals("Status", Format.fieldLabel(SortField.Status))
        assertEquals("Download speed", Format.fieldLabel(SortField.DownloadSpeed))
        assertEquals("Upload speed", Format.fieldLabel(SortField.UploadSpeed))
        assertEquals("Ratio", Format.fieldLabel(SortField.Ratio))

        assertEquals(SortOrder.Descending, Format.defaultOrder(SortField.DateAdded))
        assertEquals(SortOrder.Ascending, Format.defaultOrder(SortField.Name))
        assertEquals(SortOrder.Ascending, Format.defaultOrder(SortField.Status))
        assertEquals(SortOrder.Descending, Format.defaultOrder(SortField.Size))
        assertEquals(SortOrder.Descending, Format.defaultOrder(SortField.Ratio))

        assertEquals("Newest first", Format.orderButtonText(SortField.DateAdded, SortOrder.Descending))
        assertEquals("Oldest first", Format.orderButtonText(SortField.DateAdded, SortOrder.Ascending))
        assertEquals("A to Z", Format.orderButtonText(SortField.Name, SortOrder.Ascending))
        assertEquals("Z to A", Format.orderButtonText(SortField.Name, SortOrder.Descending))
        assertEquals("A to Z", Format.orderButtonText(SortField.Status, SortOrder.Ascending))
        assertEquals("Largest first", Format.orderButtonText(SortField.Size, SortOrder.Descending))
        assertEquals("Smallest first", Format.orderButtonText(SortField.Size, SortOrder.Ascending))
        assertEquals("Highest first", Format.orderButtonText(SortField.Progress, SortOrder.Descending))
        assertEquals("Lowest first", Format.orderButtonText(SortField.DownloadSpeed, SortOrder.Ascending))
        assertEquals("Highest first", Format.orderButtonText(SortField.UploadSpeed, SortOrder.Descending))
        assertEquals("Lowest first", Format.orderButtonText(SortField.Ratio, SortOrder.Ascending))
    }

    @Test
    fun sortOrder() {
        val older = torrent(SimpleState.Seeding, 1f, 700 * mb, name = "debian", addedOn = 1_000_000)
            .copy(ratio = 1.4f, uploadSpeed = 400 * kb)
        val newer = torrent(SimpleState.Downloading, 0.5f, 5 * gb, name = "Ubuntu", addedOn = 2_000_000)
            .copy(downloadSpeed = 3 * mb)

        // date added
        assertTrue(Format.sortsBefore(newer, older, SortField.DateAdded, SortOrder.Descending))
        assertFalse(Format.sortsBefore(older, newer, SortField.DateAdded, SortOrder.Descending))
        assertTrue(Format.sortsBefore(older, newer, SortField.DateAdded, SortOrder.Ascending))
        // name, ignoring case
        assertTrue(Format.sortsBefore(older, newer, SortField.Name, SortOrder.Ascending))
        assertTrue(Format.sortsBefore(newer, older, SortField.Name, SortOrder.Descending))
        assertTrue(Format.compare(older, newer, SortField.Name) < 0)
        // size, progress, speeds, ratio
        assertTrue(Format.sortsBefore(newer, older, SortField.Size, SortOrder.Descending))
        assertTrue(Format.sortsBefore(older, newer, SortField.Progress, SortOrder.Descending))
        assertTrue(Format.sortsBefore(newer, older, SortField.DownloadSpeed, SortOrder.Descending))
        assertTrue(Format.sortsBefore(older, newer, SortField.UploadSpeed, SortOrder.Descending))
        assertTrue(Format.sortsBefore(older, newer, SortField.Ratio, SortOrder.Descending))
        assertTrue(Format.sortsBefore(newer, older, SortField.Ratio, SortOrder.Ascending))
        // status: "Downloading" before "Seeding"
        assertTrue(Format.sortsBefore(newer, older, SortField.Status, SortOrder.Ascending))
        assertTrue(Format.sortsBefore(older, newer, SortField.Status, SortOrder.Descending))

        // equal values: newest first, in both orders
        val sameSize = older.copy(id = "same", addedOn = 3_000_000)
        assertEquals(0, Format.compare(older, sameSize, SortField.Size))
        assertTrue(Format.sortsBefore(sameSize, older, SortField.Size, SortOrder.Descending))
        assertTrue(Format.sortsBefore(sameSize, older, SortField.Size, SortOrder.Ascending))
        assertFalse(Format.sortsBefore(older, sameSize, SortField.Size, SortOrder.Ascending))
        // an element never sorts before itself
        assertFalse(Format.sortsBefore(older, older, SortField.Size, SortOrder.Ascending))
        assertFalse(Format.sortsBefore(older, older, SortField.DateAdded, SortOrder.Descending))

        val sorted = listOf(older, newer, sameSize).sortedWith(Format.comparator(SortField.Size, SortOrder.Ascending))
        assertEquals(listOf("same", "debian", "Ubuntu"), sorted.map { it.id })
    }

    @Test
    fun addTexts() {
        assertEquals("Paste a link or choose files", Format.addConfirmText(false, 0, 0))
        assertEquals("Paste a link or choose files", Format.addConfirmText(false, 3, gb))
        assertEquals("Tick at least one file", Format.addConfirmText(true, 0, 0))
        assertEquals("Download 1 file, 702 MB", Format.addConfirmText(true, 1, 702 * mb))
        assertEquals("Download 3 files, 6.1 GB", Format.addConfirmText(true, 3, (6.1 * gb).toLong()))
        assertFalse(Format.isAddConfirmEnabled(false, 3))
        assertFalse(Format.isAddConfirmEnabled(true, 0))
        assertTrue(Format.isAddConfirmEnabled(true, 1))
        assertEquals("Add now", Format.ADD_ALL_FILES_TEXT)
        assertEquals("Torrent added", Format.addedToastTitle(1))
        assertEquals("3 torrents added", Format.addedToastTitle(3))
        assertEquals("Saving to Download/sTorrent", Format.addedToastText("/storage/emulated/0/Download/sTorrent"))
        assertEquals("Saving to /mnt/media/Films", Format.addedToastText("/mnt/media/Films"))
        assertEquals("31.2 GB free", Format.freeSpaceText((31.2 * gb).toLong()))
        assertEquals(
            "This torrent needs 5.8 GB and the phone has 3.7 GB free.",
            Format.notEnoughSpaceText(5939 * mb, (3.7 * gb).toLong()),
        )
        assertEquals("1 of 3 files could not be added", Format.someNotAddedTitle(1, 3))
        assertEquals(
            "holiday.torrent is damaged or is not a torrent file. The other 2 were added.",
            Format.someNotAddedText("holiday.torrent is damaged or is not a torrent file.", 2),
        )
    }

    @Test
    fun removeTexts() {
        assertEquals("Remove this torrent?", Format.removeTitle(1))
        assertEquals("Remove 3 torrents?", Format.removeTitle(3))
        assertEquals("debian.iso leaves the list. The downloaded files stay on your phone.", Format.removeDescription(1, "debian.iso", false))
        assertEquals(
            "debian.iso leaves the list. The downloaded files are deleted from your phone. This cannot be undone.",
            Format.removeDescription(1, "debian.iso", true),
        )
        assertEquals("They leave the list. The downloaded files stay on your phone.", Format.removeDescription(3, "debian.iso", false))
        assertEquals(
            "They leave the list. The downloaded files are deleted from your phone. This cannot be undone.",
            Format.removeDescription(3, "debian.iso", true),
        )
        assertEquals("Remove", Format.removeConfirmText(false))
        assertEquals("Remove and delete files", Format.removeConfirmText(true))
        assertEquals("Torrent removed", Format.removedToastTitle(1))
        assertEquals("3 torrents removed", Format.removedToastTitle(3))
        assertEquals("Files kept on your phone", Format.removedToastText(false))
        assertEquals("Files deleted", Format.removedToastText(true))
    }

    @Test
    fun bulkTexts() {
        assertEquals("3 paused", Format.pausedToastTitle(3))
        assertEquals("3 resumed", Format.resumedToastTitle(3))
        assertEquals("Pause 3 torrents", Format.pauseManyText(3))
        assertEquals("Resume 3 torrents", Format.resumeManyText(3))
        assertEquals("Remove 3 torrents", Format.removeManyText(3))
    }

    @Test
    fun detailsTexts() {
        val now = 1_797_415_200_000L // 16 December 2026, 10:00 UTC
        val hour = 3_600_000L
        assertEquals("Today, 10:00", Format.addedText(now, now, ZoneOffset.UTC, is24Hour = true))
        assertEquals("Today, 9:00 AM", Format.addedText(now - hour, now, ZoneOffset.UTC, is24Hour = false))
        assertEquals("Yesterday, 22:00", Format.addedText(now - 12 * hour, now, ZoneOffset.UTC, is24Hour = true))
        assertEquals("13 Dec 2026, 10:00", Format.addedText(now - 72 * hour, now, ZoneOffset.UTC, is24Hour = true))
        assertEquals("", Format.addedText(0, now, ZoneOffset.UTC, is24Hour = true))

        assertEquals("4 connected of 96", Format.swarmText(4, 96))
        assertEquals("4 connected", Format.swarmText(4, 4))
        assertEquals("0 connected", Format.swarmText(0, 0))

        assertEquals("\u21931.2 MB/s · \u219164 KB/s", Format.peerSpeedText((1.2 * mb).toLong(), 64 * kb))
        assertEquals("\u219164 KB/s", Format.peerSpeedText(0, 64 * kb))
        assertEquals("Idle", Format.peerSpeedText(0, 0))

        assertEquals("Showing 3 of 14 connected peers.", Format.peerNote(3, 14, running = true))
        assertEquals("Showing the 1 connected peer.", Format.peerNote(1, 1, running = true))
        assertEquals("No peers yet. Still looking.", Format.peerNote(0, 0, running = true))
        assertEquals("No peers while the torrent is not running.", Format.peerNote(0, 0, running = false))
        assertEquals("Showing all 3 connected peers. sTorrent knows 24 more peers and keeps trying to connect.", Format.peerNote(3, 3, true, known = 27))
        assertEquals(
            "No connected peers yet. sTorrent knows 1 peer and keeps trying. Two phones on mobile data often cannot reach each other: put one of them on Wi-Fi.",
            Format.peerNote(0, 0, running = true, known = 1),
        )
        assertEquals("3 peer addresses copied", Format.peersCopiedToastTitle(3))
        assertEquals("Tracker, Same Wi-Fi", Format.peerSourcesText(setOf(PeerSource.Lsd, PeerSource.Tracker)))
        assertEquals("", Format.peerSourcesText(emptySet()))
        assertEquals(
            "Found through: Tracker 2 · DHT 1 · Incoming 1",
            Format.peerSourcesSummary(listOf(setOf(PeerSource.Tracker, PeerSource.Dht), setOf(PeerSource.Tracker), setOf(PeerSource.Incoming), emptySet())),
        )
        assertEquals("", Format.peerSourcesSummary(listOf(emptySet())))
        assertEquals("1 tracker address copied", Format.trackersCopiedToastTitle(1))
        assertEquals("Your 12 default trackers are added too, to find more peers. Change them in Settings.", Format.addSheetTrackersNote(12, false))
        assertEquals("Private torrent: only its own trackers are used.", Format.addSheetTrackersNote(12, true))
        assertEquals("", Format.addSheetTrackersNote(0, false))
        assertEquals("2 trackers come from your default trackers. Change the list in Settings.", Format.defaultTrackersNote(2, false))
        assertEquals("", Format.defaultTrackersNote(0, false))

        assertEquals("Download/sTorrent", Format.friendlyPath("/storage/emulated/0/Download/sTorrent"))
        assertEquals("/storage/emulated/0/", Format.friendlyPath("/storage/emulated/0/"))
        assertEquals("/storage/1234-5678/Films", Format.friendlyPath("/storage/1234-5678/Films"))
    }

    @Test
    fun askForPeers() {
        assertTrue(Format.canAskForPeers(SimpleState.Downloading))
        assertTrue(Format.canAskForPeers(SimpleState.Seeding))
        assertTrue(Format.canAskForPeers(SimpleState.Stalled))
        assertFalse(Format.canAskForPeers(SimpleState.Paused))
        assertFalse(Format.canAskForPeers(SimpleState.Error))
        assertFalse(Format.canAskForPeers(SimpleState.Checking))
        assertFalse(Format.canAskForPeers(SimpleState.Queued))

        assertEquals("Asked 3 trackers for more peers", Format.askedForPeersToastTitle(3))
        assertEquals("Asked 1 tracker for more peers", Format.askedForPeersToastTitle(1))
        assertEquals("Asked the network for more peers", Format.askedForPeersToastTitle(0))
    }

    @Test
    fun fileKindsAndTheThinBar() {
        assertEquals(FileKind.Video, Format.fileKind("Extras/Making of.MP4"))
        assertEquals(FileKind.Document, Format.fileKind("Big Buck Bunny.en.srt"))
        assertEquals(FileKind.Image, Format.fileKind("poster.jpg"))
        assertEquals(FileKind.Audio, Format.fileKind("a.flac"))
        assertEquals(FileKind.Archive, Format.fileKind("ubuntu.iso"))
        assertEquals(FileKind.Code, Format.fileKind("run.sh"))
        assertEquals(FileKind.Other, Format.fileKind("README"))
        assertEquals(FileKind.Other, Format.fileKind("folder.mp4/notes"))

        assertTrue(Format.showsFileProgress(0.28f, skipped = false))
        assertFalse(Format.showsFileProgress(0f, skipped = false))
        assertFalse(Format.showsFileProgress(1f, skipped = false))
        assertFalse(Format.showsFileProgress(0.28f, skipped = true))
    }

    @Test
    fun folderViewTexts() {
        assertEquals("13 files in 5 folders · all selected, 1.2 GB", Format.filesHeader(13, 5, 13, (1.2 * gb).toLong()))
        assertEquals("13 files in 5 folders · 8 selected, 640 MB", Format.filesHeader(13, 5, 8, 640 * mb))
        assertEquals("13 files in 1 folder · none selected", Format.filesHeader(13, 1, 0, 0))
        assertEquals("1 file · all selected, 2 KB", Format.filesHeader(1, 0, 1, 2 * kb))

        assertEquals("High priority for 5 files", Format.folderPriorityToast(FilePriority.High, 5))
        assertEquals("Download first for 5 files", Format.folderPriorityToast(FilePriority.First, 5))
        assertEquals("Normal priority for 1 file", Format.folderPriorityToast(FilePriority.Normal, 1))

        assertEquals("Priority for all 2 files in it", Format.folderMenuLine(2, 2))
        assertEquals("Priority for the file in it", Format.folderMenuLine(1, 1))
        assertEquals("Priority for the 3 selected files in it", Format.folderMenuLine(3, 5))
        assertEquals("Priority for the 1 selected file in it", Format.folderMenuLine(1, 5))
        assertEquals("Select files in this folder to set a priority", Format.folderMenuLine(0, 5))

        assertEquals("High", Format.priorityBadge(FilePriority.High))
        assertEquals("First", Format.priorityBadge(FilePriority.First))
        assertEquals("Mixed", Format.priorityBadge(null))
        assertEquals(null, Format.priorityBadge(FilePriority.Normal))
        assertEquals("Downloads before the other files", Format.priorityBadgeDescription(FilePriority.First))
        assertEquals("Files in this folder have different priorities", Format.priorityBadgeDescription(null))

        assertEquals("Restore my 12", Format.restoreSelectionText(12))
        assertEquals("Go back to the 12 files you picked before", Format.restoreSelectionTip(12))
        assertEquals("No files are selected, so nothing downloads. The torrent is not paused.", Format.noFilesSelectedNotice(null))
        assertEquals(
            "No files are selected, so nothing downloads. The torrent is not paused. Tap \u201cRestore my 12\u201d to get your last picks back.",
            Format.noFilesSelectedNotice(12),
        )
        assertEquals("All 13 files selected.", Format.allSelectedToast(13))
        assertEquals("Your 12 picked files are back.", Format.restoredToast(12))
        assertEquals("Your 1 picked file is back.", Format.restoredToast(1))
        assertEquals("Skipped", Format.fileStatus(0.5f, skipped = true))
        assertEquals("Done", Format.fileStatus(1f, skipped = false))
        assertEquals("28%", Format.fileStatus(0.28f, skipped = false))

        assertEquals(
            "Tap a folder to open it. Untick a file or a folder to skip it. Tap a file, or touch and hold a folder (or \u22ee inside it), for priority and more.",
            Format.filesHelp(FilesView.OneFolder),
        )
        assertEquals(
            "Tap a folder to show or hide what is in it. Untick a file or a folder to skip it. Tap a file, or touch and hold a folder, for priority and more.",
            Format.filesHelp(FilesView.Tree),
        )
        assertEquals("Untick a file or a folder to skip it. Tap a file, or touch and hold a folder, for priority and more.", Format.filesHelp(FilesView.Flat))
    }

    @Test
    fun aTorrentWithNoFileSelected() {
        val base = torrent(SimpleState.Downloading, 0f, 0).copy(totalSize = (1.2 * gb).toLong(), doneSize = (0.465 * 1.2 * gb).toLong())
        assertTrue(Format.hasNoFilesSelected(base))
        assertEquals("46% of 1.2 GB · no files selected, nothing to download", Format.statusLine(base))
        assertEquals("46% of 1.2 GB · no files selected, nothing to download", Format.detailsStatusLine(base))
        // The engine may call it finished and seeding.
        assertEquals("46% of 1.2 GB · no files selected, nothing to download", Format.statusLine(base.copy(state = SimpleState.Seeding, isFinished = true)))
        // Not when paused, complete, or with files selected.
        assertFalse(Format.hasNoFilesSelected(base.copy(state = SimpleState.Paused)))
        assertFalse(Format.hasNoFilesSelected(base.copy(doneSize = base.totalSize)))
        assertFalse(Format.hasNoFilesSelected(base.copy(wantedSize = 10)))
        assertFalse(Format.hasNoFilesSelected(base.copy(totalSize = 0, doneSize = 0)))
    }
}
