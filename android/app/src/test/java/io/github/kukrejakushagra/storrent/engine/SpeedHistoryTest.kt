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
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

class SpeedHistoryTest {
    @get:Rule
    val temporary = TemporaryFolder()

    /** 16 December 2026, 10:00:00 UTC: the start of an hour. */
    private val start = 1_797_415_200_000L

    private fun at(second: Long) = start + second * 1000

    private fun TorrentSpeedHistory.feed(fromSecond: Long, untilSecond: Long, down: Long, up: Long = 0) {
        for (second in fromSecond until untilSecond) {
            add(SpeedSample(down, up), at(second))
        }
    }

    private fun downs(samples: List<SpeedSample>) = samples.map { it.downloadSpeed }

    @Test
    fun theLastMinuteHasOneSamplePerSecond() {
        val history = TorrentSpeedHistory()
        for (second in 0L until 90L) {
            history.add(SpeedSample(second, second * 2), at(second))
        }
        val lastMinute = history.graphs(at(89)).lastMinute
        assertEquals(60, lastMinute.size)
        assertEquals(30L, lastMinute.first().downloadSpeed)
        assertEquals(SpeedSample(89, 178), lastMinute.last())
        // Samples older than a minute drop out even when no new ones came.
        assertEquals(30, history.graphs(at(119)).lastMinute.size)
        assertTrue(history.graphs(at(200)).lastMinute.isEmpty())
    }

    @Test
    fun theLastHourHasOneAveragePerMinute() {
        val history = TorrentSpeedHistory()
        history.feed(0, 30, down = 100, up = 10)
        history.feed(30, 60, down = 300, up = 30)
        history.feed(60, 90, down = 50)
        val lastHour = history.graphs(at(89)).lastHour
        // The first minute averaged, then the minute so far.
        assertEquals(listOf(200L, 50L), downs(lastHour))
        assertEquals(20L, lastHour.first().uploadSpeed)
    }

    @Test
    fun minutesWithoutSamplesCountAsZero() {
        val history = TorrentSpeedHistory()
        history.feed(0, 60, down = 100)
        history.add(SpeedSample(40, 0), at(4 * 60 + 5))
        assertEquals(listOf(100L, 0L, 0L, 0L, 40L), downs(history.graphs(at(4 * 60 + 5)).lastHour))
    }

    @Test
    fun theLastHourKeepsSixtyMinutes() {
        val history = TorrentSpeedHistory()
        for (minute in 0L until 90L) {
            history.feed(minute * 60, minute * 60 + 60, down = minute)
        }
        val lastHour = history.graphs(at(90 * 60 - 1)).lastHour
        assertEquals(60, lastHour.size)
        assertEquals(30L, lastHour.first().downloadSpeed)
        assertEquals(89L, lastHour.last().downloadSpeed)
    }

    @Test
    fun sinceAddedHasOneAveragePerHour() {
        val history = TorrentSpeedHistory()
        // A whole hour at 600, an hour without sTorrent running, then half an hour at 300.
        history.feed(0, 3600, down = 600, up = 60)
        history.feed(7200, 9000, down = 300)
        val graphs = history.graphs(at(8999))
        assertEquals(listOf(600L, 0L, 300L), downs(graphs.sinceAdded))
        assertEquals(60L, graphs.sinceAdded.first().uploadSpeed)
        assertEquals(start, graphs.sinceAddedStart)
        // The current hour counts as much as it lasted: 30 minutes at 300 and 30 still to come.
        assertEquals(listOf(600L, 0L, 150L), downs(history.graphs(at(3 * 3600 - 1)).sinceAdded))
    }

    @Test
    fun sinceAddedHasMinutesInTheFirstHour() {
        val history = TorrentSpeedHistory()
        history.feed(600, 600 + 5 * 60, down = 80)
        val sinceAdded = history.graphs(at(600 + 5 * 60 - 1)).sinceAdded
        assertEquals(listOf(80L, 80L, 80L, 80L, 80L), downs(sinceAdded))
    }

    @Test
    fun oldHistoriesGetCoarserInsteadOfLonger() {
        val history = TorrentSpeedHistory()
        val hours = 600L
        for (hour in 0L until hours) {
            // One sample per hour: its minute averages 6000, so the hour averages 100.
            history.add(SpeedSample(6000, 0), at(hour * 3600))
        }
        val sinceAdded = history.graphs(at(hours * 3600 - 1)).sinceAdded
        assertTrue(sinceAdded.size <= TorrentSpeedHistory.MAX_HOUR_POINTS)
        assertEquals(hours / 2, sinceAdded.size.toLong())
        assertEquals(100L, sinceAdded.first().downloadSpeed)
    }

    @Test
    fun aSavedHistoryReadsBackTheSame() {
        val history = TorrentSpeedHistory()
        history.feed(0, 3600, down = 600, up = 60)
        history.feed(7200, 7290, down = 300, up = 30)
        val now = at(7289)
        val copy = TorrentSpeedHistory.decode(history.encode())
        assertNotNull(copy)
        copy!!
        assertEquals(history.graphs(now), copy.graphs(now))
        // It goes on from where it was.
        history.feed(7290, 7400, down = 10)
        copy.feed(7290, 7400, down = 10)
        assertEquals(history.graphs(at(7399)), copy.graphs(at(7399)))
        // A few KB at most.
        assertTrue(history.encode().size < 8 * 1024)
    }

    @Test
    fun damagedBytesAreNotAHistory() {
        assertNull(TorrentSpeedHistory.decode(ByteArray(0)))
        assertNull(TorrentSpeedHistory.decode(byteArrayOf(0, 0, 0, 9, 1, 2)))
        val good = TorrentSpeedHistory().apply { feed(0, 10, down = 5) }.encode()
        assertNull(TorrentSpeedHistory.decode(good.copyOf(good.size - 3)))
    }

    @Test
    fun theStoreKeepsTheHistoryNextToTheResumeData() {
        val store = ResumeStore(File(temporary.root, "engine"))
        val id = "c9e15763f722f23e98a29decdfae341b98d53056"
        val histories = SpeedHistory()
        assertNull(histories.encode(id))
        histories.add(id, SpeedSample(1000, 100), at(0))
        histories.add(id, SpeedSample(3000, 300), at(1))
        assertTrue(store.writeSpeed(id, histories.encode(id)!!))
        assertTrue(store.speedFile(id).isFile)

        val restored = SpeedHistory()
        restored.put(id, store.readSpeed(id)!!)
        assertEquals(listOf(SpeedSample(1000, 100), SpeedSample(3000, 300)), restored.graphsOf(id, at(1)).lastMinute)

        store.forget(id)
        assertFalse(store.speedFile(id).exists())
        assertNull(store.readSpeed(id))
    }
}
