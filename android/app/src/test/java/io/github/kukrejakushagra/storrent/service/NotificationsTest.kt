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

package io.github.kukrejakushagra.storrent.service

import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class NotificationsTest {
    private fun torrent(id: Int, state: SimpleState, progress: Float = 0.5f) = TorrentSnapshot(
        id = "%040x".format(id), name = "Torrent $id", state = state, progress = progress, wantedSize = 100, totalSize = 100,
        downloadSpeed = 0, uploadSpeed = 0, etaSeconds = -1, ratio = 0f, addedOn = 0, savePath = "/d",
    )

    @Test
    fun titleIsTheSummary() {
        val torrents = listOf(torrent(1, SimpleState.Downloading), torrent(2, SimpleState.Downloading), torrent(3, SimpleState.Seeding))
        assertEquals("2 downloading · 1 seeding", Notifications.summaryTitle(torrents))
    }

    @Test
    fun progressOnlyForASingleDownload() {
        val one = torrent(1, SimpleState.Downloading)
        assertEquals(one, Notifications.singleDownload(listOf(one, torrent(2, SimpleState.Seeding))))
        assertNull(Notifications.singleDownload(listOf(one, torrent(3, SimpleState.Stalled))))
        assertNull(Notifications.singleDownload(listOf(torrent(2, SimpleState.Seeding))))
    }

    @Test
    fun finishedIdsAreStableAndApartFromTheOngoingOne() {
        val id = "c9e15763f722f23e98a29decdfae341b98d53056"
        assertEquals(Notifications.finishedId(id), Notifications.finishedId(id))
        assertTrue(Notifications.finishedId(id) > Notifications.ONGOING_ID)
    }
}
