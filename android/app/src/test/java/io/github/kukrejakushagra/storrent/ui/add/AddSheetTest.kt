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

package io.github.kukrejakushagra.storrent.ui.add

import android.app.Application
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performTextInput
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.engine.InspectResult
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.ui.main.DemoIds
import io.github.kukrejakushagra.storrent.ui.main.TestPlatform
import io.github.kukrejakushagra.storrent.ui.main.installFakes
import io.github.kukrejakushagra.storrent.ui.main.showApp
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import java.io.File

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi", application = Application::class)
class AddSheetTest {
    @get:Rule
    val compose = createComposeRule()

    private val magnet = "magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=Big+Buck+Bunny"

    @Test
    fun addAMagnetLink() {
        val engine = installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        compose.onNode(hasTestTag("fab")).performClick()
        compose.waitForIdle()
        compose.onNode(hasTestTag("fab:add")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Paste a magnet link or choose .torrent files.").assertExists()
        compose.onNodeWithText("Paste a link or choose files").assertIsNotEnabled()

        compose.onNode(hasContentDescription("Paste a magnet link")).performTextInput(magnet)
        compose.waitForIdle()
        compose.onNodeWithText("Files in this torrent").assertExists()
        compose.onNodeWithText("Download/sTorrent").assertExists()
        compose.onNodeWithText("31.2 GB free").assertExists()
        // Phones show one folder at a time: the folders first, then the files.
        compose.onNodeWithText("Extras").assertExists()
        compose.onNodeWithText("5 files · 1.3 GB").assertExists()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()
        compose.onNodeWithText("Making of.mp4").assertDoesNotExist()
        compose.onNodeWithText("Download 10 files, 1.5 GB").assertIsEnabled()

        // open the folder, untick one file, go back up
        compose.onNodeWithText("Extras").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").assertExists()
        compose.onNodeWithText("Making of.mp4").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download 9 files, 419 MB").assertIsEnabled()
        compose.onNode(hasContentDescription("Up one folder")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()

        // the box of a folder with some files ticked ticks them all; once more unticks them all
        compose.onNode(hasContentDescription("Download the folder Extras")).assertExists().performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download 10 files, 1.5 GB").assertIsEnabled()
        compose.onNode(hasContentDescription("Download the folder Extras")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download 5 files, 264 MB").assertIsEnabled()
        compose.onNodeWithText("Select all").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Select none").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Tick at least one file").assertIsNotEnabled()
        compose.onNodeWithText("Select all").performClick()
        compose.waitForIdle()

        compose.onNodeWithText("Download 10 files, 1.5 GB").performClick()
        compose.waitForIdle()
        assertNull(state.addSheet)
        val added = engine.torrents.value.last()
        assertEquals("Big Buck Bunny", added.name)
        assertEquals(SimpleState.Downloading, added.state)
        assertEquals(FakeEngine.DEMO_ROOT, added.savePath)
        assertEquals(7, engine.torrents.value.size)
        assertTrue("ensureServiceRunning" in platform.calls)
    }

    @Test
    fun aMagnetLinkCanBeAddedBeforeItsFileList() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openAdd(link = magnet)
        val sheet = checkNotNull(state.addSheet)
        sheet.onInspected(InspectState.Loading)
        assertEquals(ConfirmButton("Add now", enabled = true, allFiles = true), sheet.confirmButton())
        assertEquals(6, engine.torrents.value.size)
    }

    @Test
    fun withTheAddScreenOffALinkIsAddedRightAway() {
        val engine = installFakes()
        AppGraph.settings.update { it.copy(showAddScreen = false) }
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openAdd(link = magnet)
        compose.waitForIdle()
        assertNull(state.addSheet)
        compose.onNodeWithText("Files in this torrent").assertDoesNotExist()
        val added = engine.torrents.value.last()
        assertEquals("Big Buck Bunny", added.name)
        assertEquals(FakeEngine.DEMO_ROOT, added.savePath)
        assertEquals("Added Big Buck Bunny", state.toast.current?.title)
        assertTrue(state.toast.current?.text.orEmpty().startsWith("All files, to "))
        assertTrue("ensureServiceRunning" in platform.calls)

        // A torrent that is in the list already: nothing new, and a toast says why.
        engine.fake.inspectResult = { InspectResult.AlreadyAdded(DemoIds.bunny, "Big Buck Bunny 4K") }
        state.openAdd(link = magnet)
        compose.waitForIdle()
        assertNull(state.addSheet)
        assertEquals(7, engine.torrents.value.size)
        assertEquals("This torrent is already in the list", state.toast.current?.title)
    }

    @Test
    fun theAddScreenCanBeTurnedOffFromItself() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openAdd()
        compose.waitForIdle()
        val skip = compose.onNode(hasTestTag("add:skip"))
        skip.assertExists().assertIsOff()
        skip.performClick()
        compose.waitForIdle()
        skip.assertIsOn()
        assertFalse(AppGraph.settings.settings.value.showAddScreen)
        // The sheet stays open: the setting counts from the next link on.
        assertEquals(6, engine.torrents.value.size)
        compose.onNode(hasContentDescription("Paste a magnet link")).performTextInput(magnet)
        compose.waitForIdle()
        assertNull(state.addSheet)
        assertEquals(7, engine.torrents.value.size)
        skip.assertDoesNotExist()
    }

    @Test
    fun aTextThatIsNotAMagnetLinkShowsTheError() {
        installFakes()
        val state = compose.showApp()
        state.openAdd()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("Paste a magnet link")).performTextInput("magnet:?xt=urn:btih:abc&dn=x")
        compose.waitForIdle()
        compose.onNodeWithText("This is not a full magnet link. It should start with magnet:?xt=urn:btih:").assertExists()
        compose.onNodeWithText("Paste a link or choose files").assertIsNotEnabled()
    }

    @Test
    fun alreadyInTheListOffersToShowIt() {
        val engine = installFakes()
        engine.fake.inspectResult = { InspectResult.AlreadyAdded(DemoIds.bunny, "Big Buck Bunny 4K") }
        val state = compose.showApp()
        state.openAdd(link = magnet)
        compose.waitForIdle()
        compose.onNodeWithText("You already have this torrent").assertExists()
        compose.onNodeWithText("Show it").performClick()
        compose.waitForIdle()
        assertNull(state.addSheet)
        assertEquals(DemoIds.bunny, state.detailsId)
    }

    @Test
    fun aDamagedFileShowsTheEngineMessage() {
        val engine = installFakes()
        engine.fake.inspectResult = { InspectResult.Failed("holiday.torrent is damaged or is not a torrent file.") }
        val state = compose.showApp()
        state.openAdd(file = TorrentSource.TorrentFile(ByteArray(3), "holiday.torrent"))
        compose.waitForIdle()
        compose.onNodeWithText("holiday.torrent is damaged or is not a torrent file.").assertExists()
        compose.onNodeWithText("Paste a link or choose files").assertIsNotEnabled()
    }

    @Test
    fun notEnoughSpaceWarnsButStillAdds() {
        installFakes()
        val platform = TestPlatform().apply { freeBytes = 500_000_000 }
        val state = compose.showApp(platform = platform)
        state.openAdd(link = magnet)
        compose.waitForIdle()
        compose.onNodeWithText("Not enough space").assertExists()
        compose.onNodeWithText("This torrent needs 1.5 GB and the phone has 477 MB free.").assertExists()
        compose.onNodeWithText("Download 10 files, 1.5 GB").assertIsEnabled()
    }

    @Test
    fun aPickedFolderAndSeveralFiles() {
        val engine = installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openAdd(link = magnet)
        compose.waitForIdle()
        compose.onNodeWithText("Change").performClick()
        assertEquals("pickSaveFolder", platform.calls.last())
        state.onSaveFolderPicked(File("/storage/emulated/0/Movies"))
        compose.waitForIdle()
        compose.onNodeWithText("Movies").assertExists()
        state.onSaveFolderPicked(null)
        assertEquals("sTorrent cannot save to this folder", state.toast.current?.title)

        val files = listOf("a.torrent", "b.torrent", "c.torrent").map { TorrentSource.TorrentFile(ByteArray(1), it) }
        runBlocking { state.onTorrentFilesPicked(files, engine, platform, "") }
        assertNull(state.addSheet)
        assertEquals(9, engine.torrents.value.size)
        assertEquals("3 torrents added", state.toast.current?.title)
        assertEquals("Saving to Download/sTorrent", state.toast.current?.text)
    }
}
