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

import android.content.ClipboardManager
import android.content.Context
import android.net.Uri
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performTextInput
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.ui.InstantResultRegistry
import io.github.kukrejakushagra.storrent.ui.ScreenHarness
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import java.io.File

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37])
class ShareScreenTest {
    @get:Rule
    val compose = createComposeRule()

    @get:Rule
    val temp = TemporaryFolder()

    private val folderUri: Uri = Uri.parse("content://com.android.externalstorage.documents/tree/primary%3APictures%2FHoliday%20photos")

    private fun sharedFolder(): File = File(temp.root, "Holiday photos").apply {
        mkdirs()
        File(this, "beach.jpg").writeText("sand")
    }

    private fun show(harness: ScreenHarness, start: ShareStart, onClose: () -> Unit = {}) {
        compose.setContent { harness.Content { ShareScreen(start, onClose) } }
        compose.waitForIdle()
    }

    @Test
    fun stepOneShowsTheItemAndTheCopyNote() {
        val harness = ScreenHarness()
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))
        compose.onNodeWithText("Share a folder").assertExists()
        compose.onNodeWithText("Holiday photos").assertExists()
        compose.onNodeWithText("248 files, 1.5 GB · Pictures").assertExists()
        compose.onNodeWithText("Without all files access, Android lets sTorrent read this only through a copy in its own folder. Allow it, and sTorrent shares the file where it is, with no copy.").assertExists()
        compose.onNodeWithText("The copy needs 1.5 GB. The phone has 31.2 GB free.").assertExists()

        // "Allow all files access" opens the Android settings, so the file can be shared where it is.
        compose.onNodeWithText("Allow all files access").performClick()
        assertEquals(1, harness.system.allFilesAccessOpened)
        // The default trackers are filled in.
        compose.onNodeWithText("Your default trackers are filled in: they help other people find this phone. One address per line.").assertExists()
    }

    @Test
    fun withAllFilesAccessNothingIsCopied() {
        val harness = ScreenHarness()
        harness.system.allFilesAccess = true
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))
        compose.onNodeWithText("Without all files access, Android lets sTorrent read this only through a copy in its own folder. Allow it, and sTorrent shares the file where it is, with no copy.").assertDoesNotExist()
    }

    @Test
    fun sharingAFolderShowsItsMagnetLink() {
        val harness = ScreenHarness()
        harness.system.prepared = sharedFolder()
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))

        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()

        val shared = harness.engine.torrents.value.single { it.isShared }
        assertEquals("Holiday photos", shared.name)
        compose.onNodeWithText("Ready to share").assertExists()
        compose.onNodeWithText(FakeEngine.magnetFor(shared)).assertExists()
        assertEquals("Sharing started", harness.toast.current?.title)
    }

    @Test
    fun stepTwoShowsTheCopyProgressAndCancelGoesBack() {
        val harness = ScreenHarness()
        harness.system.prepared = sharedFolder()
        harness.system.prepareGate = CompletableDeferred()
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))

        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Copying: 42%").assertExists()

        compose.onNodeWithText("Cancel").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Holiday photos").assertExists()
        assertTrue(harness.engine.torrents.value.none { it.isShared })
    }

    @Test
    fun theSameFolderTwiceSaysAlreadyShared() {
        val harness = ScreenHarness()
        val folder = sharedFolder()
        runBlocking { harness.engine.share(folder, emptyList()) {} }
        harness.system.prepared = folder
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))

        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()

        compose.onNodeWithText("Already shared").assertExists()
        assertEquals(1, harness.engine.torrents.value.count { it.isShared })
    }

    @Test
    fun aWrongTrackerLineIsNamed() {
        val harness = ScreenHarness()
        harness.system.prepared = sharedFolder()
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))

        compose.onNode(hasSetTextAction() and hasContentDescription("Trackers (optional)"))
            .performTextInput("udp://tracker.example.org:6969/announce\ntracker.example.org")
        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()

        compose.onNodeWithText("Line 2 is not a tracker address.").assertExists()
        compose.onNodeWithText("Share a folder").assertExists()
        assertTrue(harness.engine.torrents.value.none { it.isShared })
    }

    @Test
    fun aFailedCopyShowsARedBox() {
        val harness = ScreenHarness()
        harness.system.prepared = null
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))

        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()

        compose.onNodeWithText("sTorrent could not copy the files").assertExists()
        compose.onNodeWithText("No space left on device").assertExists()
    }

    @Test
    fun anEmptyFolderCannotBeShared() {
        val harness = ScreenHarness()
        harness.system.item = PickedItem(name = "Empty", isFolder = true, files = 0, bytes = 0)
        show(harness, ShareStart.NewItem(folderUri, isFolder = true))
        compose.onNodeWithText("This folder has nothing to share").assertExists()
    }

    @Test
    fun aMissingItemSaysSo() {
        val harness = ScreenHarness()
        harness.system.item = null
        show(harness, ShareStart.NewItem(folderUri, isFolder = false))
        compose.onNodeWithText("Share a file").assertExists()
        compose.onNodeWithText("This file or folder does not exist").assertExists()
    }

    @Test
    fun anExistingTorrentOpensReadyAndCopiesItsLink() {
        val harness = ScreenHarness()
        val torrent = harness.engine.torrents.value[1]
        show(harness, ShareStart.Existing(torrent.id))

        compose.onNodeWithText("Share \"${torrent.name}\"").assertExists()
        val magnet = FakeEngine.magnetFor(torrent)
        compose.onNodeWithText(magnet).assertExists()

        compose.onNodeWithText("Copy magnet link").performClick()
        compose.waitForIdle()
        assertEquals("Magnet link copied", harness.toast.current?.title)
        val clipboard = harness.context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        assertEquals(magnet, clipboard.primaryClip?.getItemAt(0)?.text?.toString())

        compose.onNodeWithText("Send link").performClick()
        assertEquals(listOf(magnet), harness.system.sharedTexts)
    }

    @Test
    fun saveWritesTheTorrentFile() {
        val harness = ScreenHarness()
        val torrent = harness.engine.torrents.value[1]
        val target = Uri.parse("content://com.android.providers.downloads.documents/document/42")
        val registry = InstantResultRegistry { target }
        harness.registry = registry
        show(harness, ShareStart.Existing(torrent.id))

        compose.onNodeWithText("Save .torrent file").performClick()
        compose.waitForIdle()

        assertEquals(listOf<Any?>("Big Buck Bunny 4K.torrent"), registry.inputs)
        val expected = runBlocking { harness.engine.torrentFile(torrent.id) }
        assertArrayEquals(expected, harness.system.writtenDocuments[target])
        assertEquals("Torrent file saved", harness.toast.current?.title)
    }

    @Test
    fun aRemovedTorrentCannotBeShared() {
        val harness = ScreenHarness()
        var closed = false
        show(harness, ShareStart.Existing("ffffffffffffffffffffffffffffffffffffffff")) { closed = true }
        compose.onNodeWithText("This torrent is no longer in the list").assertExists()
        compose.onNodeWithText("Close").performClick()
        assertTrue(closed)
    }
}
