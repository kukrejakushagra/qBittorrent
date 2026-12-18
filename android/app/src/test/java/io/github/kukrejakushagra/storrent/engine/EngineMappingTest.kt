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

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class EngineMappingTest {
    private val now = 1_000_000L

    private fun facts(
        state: LtState = LtState.Downloading,
        paused: Boolean = false,
        autoManaged: Boolean = false,
        error: Boolean = false,
        moving: Boolean = false,
        finished: Boolean = false,
        rate: Long = 0,
        seeds: Int = 0,
    ) = StatusFacts(state, paused, autoManaged, error, moving, finished, rate, seeds)

    @Test
    fun statesFollowTheDesktopRules() {
        assertEquals(SimpleState.Downloading, EngineMapping.simpleState(facts(rate = 1000, seeds = 3), null, now))
        assertEquals(SimpleState.Paused, EngineMapping.simpleState(facts(paused = true), null, now))
        assertEquals(SimpleState.Queued, EngineMapping.simpleState(facts(paused = true, autoManaged = true), null, now))
        assertEquals(SimpleState.Error, EngineMapping.simpleState(facts(paused = true, error = true), null, now))
        assertEquals(SimpleState.Checking, EngineMapping.simpleState(facts(state = LtState.CheckingFiles), null, now))
        assertEquals(SimpleState.Checking, EngineMapping.simpleState(facts(state = LtState.CheckingResumeData), null, now))
        assertEquals(SimpleState.Checking, EngineMapping.simpleState(facts(moving = true), null, now))
        assertEquals(SimpleState.FetchingMetadata, EngineMapping.simpleState(facts(state = LtState.DownloadingMetadata), null, now))
        assertEquals(SimpleState.Seeding, EngineMapping.simpleState(facts(state = LtState.Seeding, finished = true), null, now))
        assertEquals(SimpleState.Seeding, EngineMapping.simpleState(facts(state = LtState.Finished, finished = true), null, now))
    }

    @Test
    fun noFileWantedIsDownloadingUntilAllDataIsThere() {
        // The engine calls it finished (and seeding) as soon as every file is skipped.
        val skipped = facts(state = LtState.Finished, finished = true).copy(noFilesWanted = true, hasAllData = false)
        assertEquals(SimpleState.Downloading, EngineMapping.simpleState(skipped, null, now))
        assertEquals(SimpleState.Downloading, EngineMapping.simpleState(skipped.copy(ltState = LtState.Seeding), null, now))
        assertEquals(SimpleState.Downloading, EngineMapping.simpleState(skipped.copy(ltState = LtState.Downloading), null, now))
        // With all its data it really seeds.
        assertEquals(SimpleState.Seeding, EngineMapping.simpleState(skipped.copy(hasAllData = true), null, now))
        // Files wanted and finished: seeding as before. Paused stays paused.
        assertEquals(SimpleState.Seeding, EngineMapping.simpleState(skipped.copy(noFilesWanted = false), null, now))
        assertEquals(SimpleState.Paused, EngineMapping.simpleState(skipped.copy(isPaused = true), null, now))
        assertEquals(SimpleState.Paused, EngineMapping.withNothingWanted(SimpleState.Paused, noFilesWanted = true, hasAllData = false))
    }

    @Test
    fun aDownloadStallsAfterThirtySecondsWithoutSeedsOrSpeed() {
        val waiting = facts(rate = 0, seeds = 0)
        val since = EngineMapping.zeroSpeedSince(null, waiting, now, networkBlocked = false)
        assertEquals(now, since)
        assertEquals(SimpleState.Downloading, EngineMapping.simpleState(waiting, since, now + 29_000))
        assertEquals(SimpleState.Stalled, EngineMapping.simpleState(waiting, since, now + 30_000))
        // The clock keeps its start while nothing changes.
        assertEquals(now, EngineMapping.zeroSpeedSince(since, waiting, now + 5_000, networkBlocked = false))
        // Speed, a seed or a blocked network reset it.
        assertNull(EngineMapping.zeroSpeedSince(since, facts(rate = 10), now, networkBlocked = false))
        assertNull(EngineMapping.zeroSpeedSince(since, facts(seeds = 1), now, networkBlocked = false))
        assertNull(EngineMapping.zeroSpeedSince(since, waiting, now, networkBlocked = true))
        assertNull(EngineMapping.zeroSpeedSince(since, facts(paused = true), now, networkBlocked = false))
    }

    private fun snapshot(state: SimpleState, finished: Boolean, wanted: Long = 100) = TorrentSnapshot(
        id = "a".repeat(40), name = "x", state = state, progress = if (finished) 1f else 0.5f, wantedSize = wanted, totalSize = wanted,
        downloadSpeed = 0, uploadSpeed = 0, etaSeconds = -1, ratio = 0f, addedOn = 0, savePath = "/d", isFinished = finished,
    )

    @Test
    fun finishedOnlyAfterADownload() {
        assertTrue(EngineMapping.justFinished(snapshot(SimpleState.Downloading, false), snapshot(SimpleState.Seeding, true)))
        assertTrue(EngineMapping.justFinished(snapshot(SimpleState.Stalled, false), snapshot(SimpleState.Seeding, true)))
        // Not after a check of complete files, not at start, not twice.
        assertFalse(EngineMapping.justFinished(snapshot(SimpleState.Checking, false), snapshot(SimpleState.Seeding, true)))
        assertFalse(EngineMapping.justFinished(null, snapshot(SimpleState.Seeding, true)))
        assertFalse(EngineMapping.justFinished(snapshot(SimpleState.Seeding, true), snapshot(SimpleState.Seeding, true)))
        assertFalse(EngineMapping.justFinished(snapshot(SimpleState.Downloading, false, 0), snapshot(SimpleState.Seeding, true, 0)))
    }

    @Test
    fun errorsBecomePlainSentences() {
        assertEquals("files are missing from /sdcard/Download", EngineMapping.errorText("No such file or directory", "/sdcard/Download"))
        assertEquals("there is not enough free space in /d", EngineMapping.errorText("No space left on device", "/d"))
        assertEquals("sTorrent cannot write to /d", EngineMapping.errorText("Permission denied", "/d"))
        assertEquals("sTorrent cannot write to /d", EngineMapping.errorText("Read-only file system", "/d"))
        assertEquals("something went wrong", EngineMapping.errorText("invalid bencoding", "/d"))
        assertTrue(EngineMapping.isNoSpace("No space left on device"))
        assertFalse(EngineMapping.isNoSpace("Permission denied"))
    }

    @Test
    fun ratioEtaAndProgress() {
        assertEquals(0f, EngineMapping.ratio(0, 0, 0))
        assertEquals(EngineMapping.MAX_RATIO, EngineMapping.ratio(100, 0, 0))
        assertEquals(2f, EngineMapping.ratio(200, 100, 100))
        // A seeder that lost its download count uses the size it has.
        assertEquals(0.5f, EngineMapping.ratio(500, 0, 1000))
        assertEquals(10L, EngineMapping.etaSeconds(1000, 0, 100))
        assertEquals(-1L, EngineMapping.etaSeconds(1000, 0, 0))
        assertEquals(0L, EngineMapping.etaSeconds(1000, 1000, 0))
        assertEquals(0.25f, EngineMapping.progress(400, 100, isFinished = false, hasMetadata = true))
        assertEquals(0f, EngineMapping.progress(400, 100, isFinished = false, hasMetadata = false))
        assertEquals(1f, EngineMapping.progress(0, 0, isFinished = true, hasMetadata = true))
        // No file wanted: the part of the whole torrent on the disk.
        assertEquals(0.46f, EngineMapping.progress(0, 0, isFinished = true, hasMetadata = true, totalDone = 46, totalSize = 100))
        assertEquals(1f, EngineMapping.progress(0, 0, isFinished = true, hasMetadata = true, totalDone = 100, totalSize = 100))
    }

    @Test
    fun priorities() {
        assertEquals(0, EngineMapping.toLibtorrent(FilePriority.Skip))
        assertEquals(4, EngineMapping.toLibtorrent(FilePriority.Normal))
        assertEquals(6, EngineMapping.toLibtorrent(FilePriority.High))
        assertEquals(7, EngineMapping.toLibtorrent(FilePriority.First))
        assertEquals(FilePriority.Skip, EngineMapping.fromLibtorrent(0))
        assertEquals(FilePriority.Normal, EngineMapping.fromLibtorrent(1))
        assertEquals(FilePriority.Normal, EngineMapping.fromLibtorrent(4))
        assertEquals(FilePriority.High, EngineMapping.fromLibtorrent(5))
        assertEquals(FilePriority.High, EngineMapping.fromLibtorrent(6))
        assertEquals(FilePriority.First, EngineMapping.fromLibtorrent(7))
        // Pad file 1 is not shown, so the second ticked box is file 2.
        assertEquals(listOf(4, 4, 0), EngineMapping.wantedPriorities(listOf(true, false), listOf(0, 2), 3)?.toList())
        assertNull(EngineMapping.wantedPriorities(null, listOf(0, 1), 2))
    }

    @Test
    fun pathsAndAddresses() {
        assertEquals("sub/b.bin", EngineMapping.relativePath("Holiday/sub/b.bin", "Holiday"))
        assertEquals("movie.mp4", EngineMapping.relativePath("movie.mp4", "movie.mp4"))
        assertEquals("81.4.110.23", EngineMapping.peerAddress("tcp://81.4.110.23:51413"))
        assertEquals("2a02:8108:13c0::4f1", EngineMapping.peerAddress("tcp://[2a02:8108:13c0::4f1]:6881"))
        assertEquals("Unknown program", EngineMapping.clientName("  "))
        assertEquals("qBittorrent 5.1.2", EngineMapping.clientName("qBittorrent 5.1.2"))
    }

    @Test
    fun peerSourcesComeFromTheSourceBits() {
        assertEquals(emptySet<PeerSource>(), EngineMapping.peerSources(0))
        assertEquals(setOf(PeerSource.Tracker, PeerSource.Pex), EngineMapping.peerSources(1 or 4))
        assertEquals(PeerSource.entries.toSet(), EngineMapping.peerSources(63))
    }

    @Test
    fun trackerNotesMatchTheDesktop() {
        val url = "udp://tracker.example.org:1337/announce"
        assertEquals(
            TrackerSnapshot(url, TrackerStatus.Paused, "Not in use while the torrent is paused"),
            EngineMapping.trackerRow(TrackerFacts(url, true, emptyList()), torrentPaused = true, lastContactMillis = null, nowMillis = now),
        )
        assertEquals(
            TrackerSnapshot(url, TrackerStatus.NotContacted, "Waiting for its turn"),
            EngineMapping.trackerRow(TrackerFacts(url, false, listOf(EndpointFacts(0, false, "", "", null))), false, null, now),
        )
        val working = TrackerFacts(url, true, listOf(EndpointFacts(0, false, "", "", 840)))
        assertEquals("Last contact just now", EngineMapping.trackerRow(working, false, now - 10_000, now).note)
        assertEquals("Last contact 2 min ago", EngineMapping.trackerRow(working, false, now - 125_000, now).note)
        assertEquals("Next contact in 14 min", EngineMapping.trackerRow(working, false, null, now).note)
        assertEquals(TrackerStatus.Working, EngineMapping.trackerRow(working, false, null, now).status)
        val timedOut = TrackerFacts(url, false, listOf(EndpointFacts(2, false, "", "timed out", 840)))
        assertEquals(
            TrackerSnapshot(url, TrackerStatus.NotWorking, "The tracker did not answer. Next try in 14 min · timed out"),
            EngineMapping.trackerRow(timedOut, false, null, now),
        )
        val refused = TrackerFacts(url, true, listOf(EndpointFacts(1, false, "torrent not registered", "", null)))
        assertEquals("The tracker refused the request. · torrent not registered", EngineMapping.trackerRow(refused, false, null, now).note)
        val updating = TrackerFacts(url, false, listOf(EndpointFacts(0, true, "", "", null)))
        assertEquals("Contacting now", EngineMapping.trackerRow(updating, false, null, now).note)

        // One end point per local address. IPv6 fails (many trackers have no IPv6 address) while IPv4 answered:
        // the tracker works, with the swarm size it sent.
        val ipv6Failed = EndpointFacts(3, false, "", "Network is unreachable", 600)
        val ipv4Replied = EndpointFacts(0, false, "", "", 840, hasReplied = true, seeds = 2, peers = 5)
        val mixed = EngineMapping.trackerRow(TrackerFacts(url, false, listOf(ipv6Failed, ipv4Replied)), false, now - 10_000, now)
        assertEquals(TrackerSnapshot(url, TrackerStatus.Working, "Last contact just now · 2 seeds, 5 peers"), mixed)
        // IPv6 failed and IPv4 was not asked yet: not "not working" yet.
        val notAskedYet = EndpointFacts(0, false, "", "", null)
        assertEquals(
            TrackerStatus.NotContacted,
            EngineMapping.trackerRow(TrackerFacts(url, false, listOf(ipv6Failed, notAskedYet)), false, null, now).status,
        )
        // A working tracker keeps its note while another end point is asked again.
        val askedAgain = EndpointFacts(0, true, "", "", null)
        assertEquals(
            "Last contact just now · 2 seeds, 5 peers",
            EngineMapping.trackerRow(TrackerFacts(url, true, listOf(ipv4Replied, askedAgain)), false, now - 10_000, now).note,
        )
        // Every end point failed: not working.
        assertEquals(
            TrackerStatus.NotWorking,
            EngineMapping.trackerRow(TrackerFacts(url, false, listOf(ipv6Failed, ipv6Failed.copy(lastError = "timed out"))), false, null, now).status,
        )
        assertEquals("1 seed, 1 peer", EngineMapping.swarmNote(1, 1))
        assertEquals("0 seeds, 12 peers", EngineMapping.swarmNote(-1, 12))
        assertEquals("", EngineMapping.swarmNote(-1, -1))
        assertEquals("less than 1 min", EngineMapping.durationText(59))
        assertEquals("3 h", EngineMapping.durationText(3 * 3600 + 59))
        assertEquals(14L, EngineMapping.secondsUntil(5_000 + 14_000, 5_000))
        assertNull(EngineMapping.secondsUntil(1_000, 5_000))
        assertNull(EngineMapping.secondsUntil(Long.MAX_VALUE / 2, 5_000))
    }

    @Test
    fun trackerAddressesAndIds() {
        assertTrue(EngineMapping.isTrackerUrl("udp://tracker.opentrackr.org:1337/announce"))
        assertTrue(EngineMapping.isTrackerUrl("https://tracker.example.org/announce"))
        assertTrue(EngineMapping.isTrackerUrl("wss://tracker.example.org"))
        assertFalse(EngineMapping.isTrackerUrl("tracker.example.org"))
        assertFalse(EngineMapping.isTrackerUrl("udp://"))
        assertFalse(EngineMapping.isTrackerUrl("http://a b"))
        assertEquals("ab".repeat(20), EngineMapping.torrentId("AB".repeat(20), "cd".repeat(32)))
        assertEquals("cd".repeat(32), EngineMapping.torrentId(null, "cd".repeat(32)))
        assertEquals("cd".repeat(32), EngineMapping.torrentId("0".repeat(40), "cd".repeat(32)))
        assertEquals(Triple(1, 0, 0), EngineMapping.versionParts("1.0.0"))
        assertEquals(Triple(2, 3, 0), EngineMapping.versionParts("2.3"))
    }

    @Test
    fun summaryLikeTheMiniView() {
        assertEquals("No torrents", EngineMapping.summaryLine(emptyList()))
        assertEquals(
            "3 downloading · 1 seeding · 1 paused · 1 error",
            EngineMapping.summaryLine(
                listOf(
                    SimpleState.Downloading, SimpleState.Stalled, SimpleState.Checking, SimpleState.Seeding,
                    SimpleState.Paused, SimpleState.Error,
                ),
            ),
        )
        assertEquals("2 errors", EngineMapping.summaryLine(listOf(SimpleState.Error, SimpleState.Error)))
    }

    @Test
    fun speedHistoryKeepsTheLastMinute() {
        val history = SpeedHistory()
        val start = 1_797_415_200_000L
        repeat(75) { history.add("a", SpeedSample(it.toLong(), 0), start + it * 1000L) }
        val samples = history.graphsOf("a", start + 74_000L).lastMinute
        assertEquals(60, samples.size)
        assertEquals(15L, samples.first().downloadSpeed)
        assertEquals(74L, samples.last().downloadSpeed)
        history.retainOnly(setOf("b"))
        assertTrue(history.graphsOf("a", start + 74_000L).lastMinute.isEmpty())
    }
}
