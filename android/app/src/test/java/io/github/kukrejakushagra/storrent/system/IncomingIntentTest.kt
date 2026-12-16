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

import android.app.Application
import android.content.Intent
import android.net.Uri
import androidx.test.core.app.ApplicationProvider
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import java.io.File

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], application = Application::class)
class IncomingIntentTest {
    @get:Rule
    val temporary = TemporaryFolder()

    private val context get() = ApplicationProvider.getApplicationContext<Application>()
    private val magnet = "magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=Big+Buck+Bunny"
    private val torrentBytes = "d8:announce3:url4:infod4:name4:test12:piece lengthi16384eee".toByteArray()

    @Test
    fun launcherIntentCarriesNothing() {
        assertNull(IncomingIntent.parse(context, null))
        assertNull(IncomingIntent.parse(context, Intent(Intent.ACTION_MAIN)))
    }

    @Test
    fun magnetLinkFromABrowser() {
        val result = IncomingIntent.parse(context, Intent(Intent.ACTION_VIEW, Uri.parse(magnet)))
        assertEquals(Incoming.Source(TorrentSource.Magnet(magnet)), result)
    }

    @Test
    fun torrentFileFromAFileManager() {
        val file = File(temporary.root, "holiday.torrent").apply { writeBytes(torrentBytes) }
        val result = IncomingIntent.parse(context, Intent(Intent.ACTION_VIEW, Uri.fromFile(file)))
        val source = ((result as Incoming.Source).source as TorrentSource.TorrentFile)
        assertEquals("holiday.torrent", source.fileName)
        assertArrayEquals(torrentBytes, source.bytes)
    }

    @Test
    fun damagedFileIsAProblem() {
        val file = File(temporary.root, "holiday.torrent").apply { writeText("<html>not a torrent</html>") }
        assertEquals(
            Incoming.Problem("holiday.torrent is damaged or is not a torrent file."),
            IncomingIntent.parse(context, Intent(Intent.ACTION_VIEW, Uri.fromFile(file))),
        )
    }

    @Test
    fun missingFileIsAProblem() {
        val result = IncomingIntent.parse(context, Intent(Intent.ACTION_VIEW, Uri.fromFile(File(temporary.root, "gone.torrent"))))
        assertTrue("$result", result is Incoming.Problem)
    }

    @Test
    fun webAddressesAreNotDownloaded() {
        val result = IncomingIntent.parse(context, Intent(Intent.ACTION_VIEW, Uri.parse("https://example.org/a.torrent")))
        assertEquals(Incoming.Problem("Web addresses are not supported. Download the .torrent file and open it."), result)
    }

    @Test
    fun sharedTextWithAMagnetLink() {
        val intent = Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, "Look at this: $magnet.")
        assertEquals(Incoming.Source(TorrentSource.Magnet(magnet)), IncomingIntent.parse(context, intent))
        val plain = Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, "hello")
        assertTrue(IncomingIntent.parse(context, plain) is Incoming.Problem)
    }

    @Test
    fun sharedTorrentFile() {
        val file = File(temporary.root, "shared.torrent").apply { writeBytes(torrentBytes) }
        val intent = Intent(Intent.ACTION_SEND).setType("application/x-bittorrent").putExtra(Intent.EXTRA_STREAM, Uri.fromFile(file))
        val source = ((IncomingIntent.parse(context, intent) as Incoming.Source).source as TorrentSource.TorrentFile)
        assertEquals("shared.torrent", source.fileName)
    }

    @Test
    fun helpers() {
        assertEquals(magnet, IncomingIntent.extractMagnet("($magnet)"))
        assertNull(IncomingIntent.extractMagnet("no link here"))
        assertTrue(IncomingIntent.looksLikeTorrent(torrentBytes))
        assertFalse(IncomingIntent.looksLikeTorrent("d4:name4:teste".toByteArray()))
        assertFalse(IncomingIntent.looksLikeTorrent(ByteArray(0)))
    }
}
