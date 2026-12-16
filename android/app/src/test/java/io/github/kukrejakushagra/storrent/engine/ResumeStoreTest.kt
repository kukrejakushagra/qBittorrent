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

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

class ResumeStoreTest {
    @get:Rule
    val temporary = TemporaryFolder()

    private val v1 = "c9e15763f722f23e98a29decdfae341b98d53056"
    private val v2 = "ab".repeat(32)

    @Test
    fun keepsResumeDataTorrentFilesAndSharedIds() {
        val store = ResumeStore(File(temporary.root, "engine"))
        assertTrue(store.savedIds().isEmpty())
        assertTrue(store.writeResume(v1, byteArrayOf(1, 2, 3)))
        store.writeResume(v2, byteArrayOf(4))
        store.writeTorrent(v1, byteArrayOf(9))
        File(store.dir, "notes.resume").writeText("not an id")
        assertEquals(listOf(v1, v2).sorted(), store.savedIds())
        assertArrayEquals(byteArrayOf(1, 2, 3), store.readResume(v1))
        assertArrayEquals(byteArrayOf(9), store.readTorrent(v1))
        assertNull(store.readTorrent(v2))

        store.writeSharedIds(setOf(v1, v2))
        assertEquals(setOf(v1, v2), store.sharedIds())
        store.forget(v1)
        assertFalse(store.resumeFile(v1).exists())
        assertFalse(store.torrentFile(v1).exists())
        assertEquals(setOf(v2), store.sharedIds())
        assertEquals(listOf(v2), store.savedIds())
        // Nothing half-written stays behind.
        assertTrue(store.dir.listFiles().orEmpty().none { it.name.endsWith(".tmp") })
    }

    @Test
    fun validIds() {
        assertTrue(ResumeStore.isValidId(v1))
        assertTrue(ResumeStore.isValidId(v2))
        assertFalse(ResumeStore.isValidId(v1.uppercase()))
        assertFalse(ResumeStore.isValidId("../" + v1.drop(3)))
        assertFalse(ResumeStore.isValidId(""))
    }
}
