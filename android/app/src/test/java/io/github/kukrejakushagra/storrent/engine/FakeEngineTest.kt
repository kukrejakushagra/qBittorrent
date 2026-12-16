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

import kotlinx.coroutines.flow.first
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class FakeEngineTest {
    @Test
    fun demoFilesHaveNestedFolders() = runBlocking {
        val engine = FakeEngine()
        val id = engine.torrents.value.first().id
        val details = engine.details(id).first()!!
        assertTrue(details.files.any { it.path.count { c -> c == '/' } >= 2 })
        assertEquals(FilePriority.Skip, details.files[2].priority)
        assertEquals(FilePriority.High, details.files[4].priority)
        assertEquals(FilePriority.First, details.files[5].priority)
    }

    @Test
    fun manyPrioritiesAtOnce() = runBlocking {
        val engine = FakeEngine()
        val torrent = engine.torrents.value.first()
        val count = FakeEngine.DEMO_METADATA.files.size
        engine.setFilePriorities(torrent.id, mapOf(0 to FilePriority.High, 1 to FilePriority.Skip, 99 to FilePriority.First))
        val details = engine.details(torrent.id).first()!!
        assertEquals(FilePriority.High, details.files[0].priority)
        assertEquals(FilePriority.Skip, details.files[1].priority)
        assertEquals(count, details.files.size)
        assertEquals(torrent.totalSize, engine.torrents.value.first().wantedSize)

        // With every file skipped nothing is wanted; ticking one again wants it again.
        engine.setFilePriorities(torrent.id, (0 until count).associateWith { FilePriority.Skip })
        assertEquals(0L, engine.torrents.value.first().wantedSize)
        assertEquals(SimpleState.Downloading, engine.torrents.value.first().state)
        engine.setFilePriority(torrent.id, 3, FilePriority.Normal)
        assertEquals(torrent.totalSize, engine.torrents.value.first().wantedSize)
    }

    @Test
    fun withNoFileWantedOnlyACompleteTorrentSeeds() {
        val count = FakeEngine.DEMO_METADATA.files.size
        val partial = FakeEngine.demoTorrents()[0].copy(state = SimpleState.Seeding, isFinished = true)
        val complete = FakeEngine.demoTorrents()[1]
        val engine = FakeEngine(listOf(partial, complete))
        val none = (0 until count).associateWith { FilePriority.Skip }
        engine.setFilePriorities(partial.id, none)
        engine.setFilePriorities(complete.id, none)
        assertEquals(SimpleState.Downloading, engine.torrents.value.single { it.id == partial.id }.state)
        assertEquals(SimpleState.Seeding, engine.torrents.value.single { it.id == complete.id }.state)
    }
}
