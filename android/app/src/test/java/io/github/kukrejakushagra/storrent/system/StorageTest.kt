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

package io.github.kukrejakushagra.storrent.system

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

class StorageTest {
    @get:Rule
    val temporary = TemporaryFolder()

    private val primary = File("/storage/emulated/0")

    @Test
    fun treeDocumentIdsOfTheExternalStorageProvider() {
        val noVolume: (String) -> File? = { null }
        assertEquals(File("/storage/emulated/0/Download/Music"), Storage.fileOfExternalStorageDocument("primary:Download/Music", primary, noVolume))
        assertEquals(primary, Storage.fileOfExternalStorageDocument("primary:", primary, noVolume))
        assertEquals(
            File("/storage/1234-5678/Movies"),
            Storage.fileOfExternalStorageDocument("1234-5678:Movies") { uuid -> File("/storage/$uuid") },
        )
        assertNull(Storage.fileOfExternalStorageDocument("1234-5678:Movies", primary, noVolume))
        assertNull(Storage.fileOfExternalStorageDocument("no-colon", primary, noVolume))
        assertNull(Storage.fileOfExternalStorageDocument("primary:Download/../../etc", primary, noVolume))
    }

    private fun Storage.fileOfExternalStorageDocument(id: String, volume: (String) -> File?) =
        fileOfExternalStorageDocument(id, primary, volume)

    @Test
    fun documentIdsOfTheDownloadsProvider() {
        val downloads = File("/storage/emulated/0/Download")
        assertEquals(File("/storage/emulated/0/Download/x"), Storage.fileOfDownloadsDocument("raw:/storage/emulated/0/Download/x", downloads))
        assertEquals(downloads, Storage.fileOfDownloadsDocument("downloads", downloads))
        assertNull(Storage.fileOfDownloadsDocument("msd:42", downloads))
    }

    @Test
    fun writableFoldersAndFreeSpace() {
        val dir = File(temporary.root, "a/b")
        assertTrue(Storage.isWritable(dir))
        assertTrue(dir.listFiles().orEmpty().isEmpty())
        val readOnly = temporary.newFolder("locked").apply { setWritable(false) }
        if (!File(readOnly, "probe").let { runCatching { it.createNewFile() }.getOrDefault(false) }) {
            assertFalse(Storage.isWritable(readOnly))
        }
        assertTrue(Storage.freeSpace(File(temporary.root, "not/made/yet")) > 0)
    }

    @Test
    fun safeNames() {
        assertEquals("a_b", Storage.safeFileName("a/b"))
        assertEquals("Shared item", Storage.safeFileName(".."))
        assertEquals("Holiday", Storage.safeFileName(" Holiday "))
    }

    @Test
    fun documentIdsForOpeningFolders() {
        assertEquals("primary:Download/sTorrent", FileOpener.documentIdOf(File("/storage/emulated/0/Download/sTorrent"), primary))
        assertEquals("primary:", FileOpener.documentIdOf(primary, primary))
        assertNull(FileOpener.documentIdOf(File("/storage/1234-5678/Movies"), primary))
    }
}
