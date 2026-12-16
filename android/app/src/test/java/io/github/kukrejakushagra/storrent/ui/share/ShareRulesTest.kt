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

package io.github.kukrejakushagra.storrent.ui.share

import org.junit.Assert.assertEquals
import org.junit.Test

class ShareRulesTest {
    @Test
    fun emptyTrackerBoxIsValid() {
        assertEquals(TrackerLines(emptyList(), 0), parseTrackerLines(""))
        assertEquals(TrackerLines(emptyList(), 0), parseTrackerLines("  \n\n "))
    }

    @Test
    fun trackerLinesAreTrimmedAndBlankLinesSkipped() {
        val parsed = parseTrackerLines(" udp://a.example:1/announce \n\nHTTPS://b.example/announce\nwss://c.example\nhttp://d.example")
        assertEquals(listOf("udp://a.example:1/announce", "HTTPS://b.example/announce", "wss://c.example", "http://d.example"), parsed.lines)
        assertEquals(0, parsed.firstInvalidLine)
    }

    @Test
    fun theFirstWrongLineIsCountedWithoutBlankLines() {
        assertEquals(2, parseTrackerLines("udp://a.example\n\nftp://b.example\nnope").firstInvalidLine)
        assertEquals(1, parseTrackerLines("tracker.example.org").firstInvalidLine)
        assertEquals(1, parseTrackerLines("udp://has space").firstInvalidLine)
    }

    @Test
    fun torrentFileNamesAreSafe() {
        assertEquals("Holiday photos.torrent", torrentFileName("Holiday photos"))
        assertEquals("a_b_c.torrent", torrentFileName("a/b:c"))
        assertEquals("shared.torrent", torrentFileName(" .. "))
    }
}
