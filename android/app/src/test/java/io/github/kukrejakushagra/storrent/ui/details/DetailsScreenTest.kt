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

package io.github.kukrejakushagra.storrent.ui.details

import android.app.Application
import androidx.activity.ComponentActivity
import androidx.compose.ui.test.assertIsDisplayed
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.junit4.v2.createAndroidComposeRule
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.longClick
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollToIndex
import androidx.compose.ui.test.performScrollToNode
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.performTextReplacement
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.test.swipeLeft
import androidx.compose.ui.test.swipeRight
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.engine.EngineSettings
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.ui.main.DemoIds
import io.github.kukrejakushagra.storrent.ui.main.RecordingEngine
import io.github.kukrejakushagra.storrent.ui.main.TestPlatform
import io.github.kukrejakushagra.storrent.ui.main.installFakes
import io.github.kukrejakushagra.storrent.ui.main.showApp
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.runBlocking
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi", application = Application::class)
class DetailsScreenTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun tapOpensDetailsAndTheTabsSwitch() {
        installFakes()
        val state = compose.showApp()
        compose.onNode(hasTestTag("torrent:${DemoIds.ubuntu}")).performClick()
        compose.waitForIdle()
        assertEquals(DemoIds.ubuntu, state.detailsId)

        // Overview
        compose.onNodeWithText("Download/sTorrent").assertExists()
        compose.onNodeWithText("5.8 GB of 5.8 GB selected").assertExists()
        compose.onNodeWithText("Today, 09:00").assertExists()
        compose.onNodeWithText("38 connected of 114").assertExists()
        compose.onNodeWithText("Speed").assertExists()
        compose.onNodeWithText("Last minute").assertExists()
        compose.onNode(hasContentDescription("Download and upload speed from 1 min ago to now", substring = true)).assertExists()
        compose.onNodeWithText("Downloading").assertExists()

        // the longer ranges show averages
        compose.onNodeWithText("Last hour").performClick()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("Average download and upload speed from 1 hour ago to now", substring = true)).assertExists()
        compose.onNodeWithText("Since added").performClick()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("Average download and upload speed from Today, 09:00 to now", substring = true)).assertExists()

        compose.onNodeWithText("Files").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("10 files in 4 folders · 9 selected, 419 MB").assertExists()
        compose.onNodeWithText("Extras").assertExists()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()

        compose.onNodeWithText("Peers").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("81.4.110.23").assertExists()
        compose.onNodeWithText("Showing 3 of 14 connected peers. sTorrent knows 24 more peers and keeps trying to connect.").assertExists()

        compose.onNodeWithText("Trackers").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Working").assertExists()
        compose.onNodeWithText("Not working").assertExists()
        compose.onNodeWithText("Other trackers and DHT still find peers.").assertExists()

        // back closes the details
        assertTrue(state.back())
        compose.waitForIdle()
        assertNull(state.detailsId)
        compose.onNode(hasTestTag("torrent:${DemoIds.ubuntu}")).assertExists()
    }

    @Test
    fun flickingLeftAndRightMovesBetweenTheTabs() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        assertEquals(DetailsTab.Overview, state.detailsTab)

        val pages = compose.onNode(hasTestTag("details:pages"))
        pages.performTouchInput { swipeLeft() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Files, state.detailsTab)
        compose.onNodeWithText("10 files in 4 folders · 9 selected, 419 MB").assertIsDisplayed()

        pages.performTouchInput { swipeLeft() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Peers, state.detailsTab)
        compose.onNodeWithText("81.4.110.23").assertIsDisplayed()

        pages.performTouchInput { swipeRight() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Files, state.detailsTab)

        // A tap on a tab still works, and a flick goes on from there.
        compose.onNodeWithText("Trackers").performClick()
        compose.waitForIdle()
        assertEquals(DetailsTab.Trackers, state.detailsTab)
        pages.performTouchInput { swipeLeft() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Trackers, state.detailsTab)
        pages.performTouchInput { swipeRight() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Peers, state.detailsTab)
    }

    @Test
    fun tappingAFileOpensItsMenu() {
        installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.en.srt").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download/sTorrent/Big Buck Bunny 4K/Big Buck Bunny.en.srt").assertExists()
        compose.onNodeWithText("High priority").assertExists()
        compose.onNodeWithText("Skip this file").assertExists()
        compose.onNodeWithText("Show in Files").assertExists()
        compose.onNode(hasText("Open file") and hasClickAction()).assertIsEnabled().performClick()
        compose.waitForIdle()
        assertTrue(platform.calls.any { it.startsWith("openFile") && it.endsWith("Big Buck Bunny.en.srt") })
    }

    @Test
    fun aFilePriorityFromItsMenuAlsoTicksIt() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").performClick()
        compose.waitForIdle()
        compose.onNode(hasText("Open file (when done)") and hasClickAction()).assertIsNotEnabled()
        compose.onNodeWithText("Download first").performClick()
        compose.waitForIdle()
        assertEquals(FilePriority.First, priorities(engine, DemoIds.ubuntu)[0])

        // The skipped file: its menu offers to download it, and a priority ticks it.
        compose.onNodeWithText("Extras").performClick()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("Download Making of.mp4")).assertIsOff()
        compose.onNodeWithText("Making of.mp4").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download this file").assertExists()
        compose.onNodeWithText("High priority").performClick()
        compose.waitForIdle()
        assertEquals(FilePriority.High, priorities(engine, DemoIds.ubuntu)[2])
        compose.onNode(hasContentDescription("Download Making of.mp4")).assertIsOn()
    }

    @Test
    fun openAFolderAndGoBackUp() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").assertDoesNotExist()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").assertExists()
        compose.onNodeWithText("Concept art").assertExists()
        compose.onNodeWithText("Making of.mp4").assertExists()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertDoesNotExist()
        compose.onNode(hasContentDescription("More for this folder")).assertExists()

        // Deeper, then back to the top with the breadcrumb.
        compose.onNodeWithText("Interviews").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Director.mp4").assertExists()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Making of.mp4").assertExists()

        // The open folder is remembered per torrent while the app runs.
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()
        state.openDetails(DemoIds.bunny)
        compose.waitForIdle()
        compose.onNodeWithText("Making of.mp4").assertExists()

        compose.onNode(hasContentDescription("Up one folder")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()
    }

    @Test
    fun theFolderMenuSetsThePriorityOfItsTickedFiles() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        // "Interviews" has a High and a First file.
        compose.onNodeWithText("Mixed").assertExists()
        compose.onNode(hasTestTag("folder:Extras/Interviews")).performTouchInput { longClick() }
        compose.waitForIdle()
        compose.onNodeWithText("Priority for all 2 files in it").assertExists()
        compose.onNodeWithText("Skip this folder").assertExists()
        compose.onNodeWithText("High priority").performClick()
        compose.waitForIdle()
        assertEquals(listOf(FilePriority.High, FilePriority.High), priorities(engine, DemoIds.ubuntu).slice(4..5))
        assertEquals("High priority for 2 files", state.toast.current?.title)
        compose.onNodeWithText("Mixed").assertDoesNotExist()

        // The ⋮ of the breadcrumb opens the menu of "Extras": 4 of its 5 files are ticked.
        compose.onNode(hasContentDescription("More for this folder")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Priority for the 4 selected files in it").assertExists()
        compose.onNodeWithText("Download first").performClick()
        compose.waitForIdle()
        assertEquals("Download first for 4 files", state.toast.current?.title)
        val after = priorities(engine, DemoIds.ubuntu)
        assertEquals(FilePriority.Skip, after[2])
        assertEquals(List(4) { FilePriority.First }, after.slice(4..7))

        compose.onNode(hasContentDescription("More for this folder")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Download all in this folder").performClick()
        compose.waitForIdle()
        assertEquals(FilePriority.Normal, priorities(engine, DemoIds.ubuntu)[2])

        // Unticking a folder skips its files; ticking it again brings their priority back.
        compose.onNode(hasContentDescription("Download the folder Interviews")).performClick()
        compose.waitForIdle()
        assertEquals(listOf(FilePriority.Skip, FilePriority.Skip), priorities(engine, DemoIds.ubuntu).slice(4..5))
        compose.onNode(hasContentDescription("Download the folder Interviews")).performClick()
        compose.waitForIdle()
        assertEquals(listOf(FilePriority.First, FilePriority.First), priorities(engine, DemoIds.ubuntu).slice(4..5))
    }

    @Test
    fun selectNoneUndoAndRestore() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()

        // 9 of 10 are ticked: "Select all" keeps those 9.
        compose.onNodeWithText("Select all").performClick()
        compose.waitForIdle()
        assertEquals("All 10 files selected.", state.toast.current?.title)
        compose.onNodeWithText("10 files in 4 folders · all selected, 1.5 GB").assertExists()
        compose.onNodeWithText("Restore my 9").assertExists()

        compose.onNodeWithText("Select none").performClick()
        compose.waitForIdle()
        assertEquals("No files selected. Nothing downloads now.", state.toast.current?.title)
        assertTrue(priorities(engine, DemoIds.ubuntu).all { it == FilePriority.Skip })
        compose.onNodeWithText("10 files in 4 folders · none selected").assertExists()
        compose.onNodeWithText(
            "No files are selected, so nothing downloads. The torrent is not paused. Tap \u201cRestore my 9\u201d to get your last picks back.",
        ).assertExists()
        compose.onNodeWithText("64% of 5.8 GB · no files selected, nothing to download").assertExists()

        // Undo puts back the ticks from just before.
        compose.onNodeWithText("Undo").performClick()
        compose.waitForIdle()
        assertTrue(priorities(engine, DemoIds.ubuntu).none { it == FilePriority.Skip })
        assertNull(state.toast.current)

        // Restore brings back the 9 picked files, with their priorities.
        compose.onNodeWithText("Restore my 9").performClick()
        compose.waitForIdle()
        assertEquals("Your 9 picked files are back.", state.toast.current?.title)
        val restored = priorities(engine, DemoIds.ubuntu)
        assertEquals(FilePriority.Skip, restored[2])
        assertEquals(FilePriority.High, restored[4])
        assertEquals(FilePriority.First, restored[5])
        compose.onNodeWithText("Restore my 9").assertDoesNotExist()
        compose.onNodeWithText("Select all").assertExists()
    }

    private fun priorities(engine: RecordingEngine, id: String): List<FilePriority> =
        runBlocking { engine.details(id).first()!!.files.map { it.priority } }

    @Test
    fun problemBannerAndPauseButton() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.wikipedia)
        compose.waitForIdle()
        compose.onNodeWithText("Files are missing").assertExists()
        compose.onNodeWithText("Check files again").performClick()
        compose.waitForIdle()
        assertEquals(SimpleState.Checking, engine.torrents.value.first { it.id == DemoIds.wikipedia }.state)

        state.openDetails(DemoIds.sintel)
        compose.waitForIdle()
        compose.onNodeWithText("Waiting for seeds").assertExists()
        compose.onNode(hasContentDescription("Pause") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(SimpleState.Paused, engine.torrents.value.first { it.id == DemoIds.sintel }.state)
        compose.onNodeWithText("Waiting for seeds").assertDoesNotExist()
        compose.onNodeWithText("Not running in the last minute", substring = true).assertExists()
    }

    @Test
    fun addTrackersFromTheTrackersTab() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Trackers
        compose.waitForIdle()
        compose.onNode(hasText("Add trackers") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Trackers help find more peers. These are added to Big Buck Bunny 4K.").assertExists()
        compose.onNodeWithText("Type an address to start").assertIsNotEnabled()
        compose.onNode(hasContentDescription("Tracker addresses")).performTextInput("udp://a.example:1/announce\nbad")
        compose.waitForIdle()
        compose.onNodeWithText("Line 2 is not a tracker address.").assertExists()
        compose.onNode(hasContentDescription("Tracker addresses")).performTextReplacement("udp://a.example:1/announce\nudp://b.example:1")
        compose.waitForIdle()
        compose.onNodeWithText("Line 2 is not a tracker address.").assertDoesNotExist()
        compose.onNodeWithText("Add 2 trackers").assertIsEnabled().performClick()
        compose.waitForIdle()
        assertEquals(listOf(DemoIds.bunny) to listOf("udp://a.example:1/announce", "udp://b.example:1"), engine.lastTrackers)
        assertNull(state.trackersRequest)
    }

    @Test
    fun copyAndRemoveTrackersFromTheirMenus() {
        val engine = installFakes()
        engine.fake.applySettings(EngineSettings(defaultTrackers = listOf("udp://tracker.opentrackr.org:1337/announce")))
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Trackers
        compose.waitForIdle()
        val demonii = "udp://open.demonii.com:1337/announce"
        compose.onNodeWithText("1 tracker comes from your default trackers. Change the list in Settings.").assertExists()
        compose.onNodeWithText("Default · Last contact 2 min ago · 3 seeds, 12 peers").assertExists()

        compose.onNode(hasContentDescription("More for $demonii")).performClick()
        compose.onNodeWithText("Copy address").performClick()
        compose.waitForIdle()
        assertEquals(demonii, platform.clipboard)
        assertEquals("Tracker address copied", state.toast.current?.title)

        compose.onNode(hasContentDescription("More for $demonii")).performClick()
        compose.onNodeWithText("Remove").performClick()
        compose.waitForIdle()
        compose.onNodeWithText(demonii).assertDoesNotExist()
        assertEquals("Tracker removed", state.toast.current?.title)
        compose.onNodeWithText("Undo").performClick()
        compose.waitForIdle()
        compose.onNodeWithText(demonii).assertExists()

        compose.onNode(hasText("Copy all") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(3, platform.clipboard?.lines()?.size)
        assertEquals("3 tracker addresses copied", state.toast.current?.title)
    }

    @Test
    fun copyPeerAddressesWithTheirPorts() {
        installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Peers
        compose.waitForIdle()
        compose.onNodeWithText("Showing 3 of 14 connected peers.", substring = true).assertExists()
        compose.onNodeWithText("qBittorrent 5.1.2 · Tracker, DHT").assertExists()
        compose.onNodeWithText("libtorrent 2.0.11 · Incoming").assertExists()
        compose.onNodeWithText("Found through: Tracker 1 · DHT 1 · PeX 1 · Incoming 1").assertExists()
        compose.onNode(hasContentDescription("More for 81.4.110.23")).performClick()
        compose.onNodeWithText("Copy address").performClick()
        compose.waitForIdle()
        assertEquals("81.4.110.23:51413", platform.clipboard)

        compose.onNode(hasText("Copy all addresses") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(listOf("81.4.110.23:51413", "[2a02:8108:13c0::4f1]:6881", "203.0.113.77:42000"), platform.clipboard?.lines())
    }

    @Test
    fun askForPeersFromTheTrackersTab() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Trackers
        compose.waitForIdle()
        compose.onNode(hasText("Ask for peers now") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(listOf(DemoIds.bunny), engine.reannounced)
        assertEquals("Asked 3 trackers for more peers", state.toast.current?.title)

        // Not while the torrent is paused.
        state.openDetails(DemoIds.debian)
        compose.waitForIdle()
        compose.onNodeWithText("Ask for peers now").assertDoesNotExist()
    }

    @Test
    fun aRemovedTorrentClosesItsDetails() {
        val engine = installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.field)
        compose.waitForIdle()
        compose.onNodeWithText("Field recordings, spring").assertExists()
        kotlinx.coroutines.runBlocking { engine.remove(listOf(DemoIds.field), false) }
        compose.waitForIdle()
        assertNull(state.detailsId)
    }
}

/** The tree view of the Files tab, in the pane of a wide screen. */
@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], qualifiers = "w1280dp-h800dp-xhdpi", application = Application::class)
class FilesTreeTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun foldersOpenAndCloseInPlace() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        // Top folders start open, deeper ones closed. No breadcrumb.
        compose.onNodeWithText("Making of.mp4").assertExists()
        compose.onNodeWithText("Interviews").assertExists()
        compose.onNodeWithText("Director.mp4").assertDoesNotExist()
        compose.onNode(hasContentDescription("Up one folder")).assertDoesNotExist()
        val help = "Tap a folder to show or hide what is in it. Untick a file or a folder to skip it. Tap a file, or touch and hold a folder, for priority and more."
        // The overview sits above the tabs, so the help can be below the fold.
        compose.onNode(hasTestTag("files:list"))
            .performScrollToNode(hasText(help))
        compose.onNodeWithText(help).assertExists()
        compose.onNode(hasTestTag("files:list"))
            .performScrollToIndex(0)

        compose.onNodeWithText("Interviews").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Director.mp4").assertExists()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Making of.mp4").assertDoesNotExist()
        compose.onNodeWithText("Director.mp4").assertDoesNotExist()

        // Remembered per torrent while the app runs.
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        compose.onNodeWithText("Making of.mp4").assertExists()
        state.openDetails(DemoIds.bunny)
        compose.waitForIdle()
        compose.onNodeWithText("Making of.mp4").assertDoesNotExist()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Director.mp4").assertExists()
    }

    @Test
    fun flickingMovesBetweenTheTabsUnderTheOverview() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        // The overview is above the tabs, so the first tab is Files.
        assertEquals(DetailsTab.Files, state.detailsTab)
        val pages = compose.onNode(hasTestTag("details:pages"))
        pages.performTouchInput { swipeLeft() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Peers, state.detailsTab)
        pages.performTouchInput { swipeLeft() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Trackers, state.detailsTab)
        pages.performTouchInput { swipeRight() }
        pages.performTouchInput { swipeRight() }
        compose.waitForIdle()
        assertEquals(DetailsTab.Files, state.detailsTab)
    }
}

/** The system Back button on a phone: up one folder in the Files tab, then it closes the details. */
@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi", application = Application::class)
class FilesBackTest {
    @get:Rule
    val compose = createAndroidComposeRule<ComponentActivity>()

    private fun pressBack() {
        compose.runOnUiThread { compose.activity.onBackPressedDispatcher.onBackPressed() }
        compose.waitForIdle()
    }

    @Test
    fun backGoesUpOneFolderThenClosesTheDetails() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Director.mp4").assertExists()

        pressBack()
        compose.onNodeWithText("Making of.mp4").assertExists()
        compose.onNodeWithText("Director.mp4").assertDoesNotExist()
        pressBack()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()
        assertEquals(DemoIds.bunny, state.detailsId)

        // At the top level Back closes the details as before.
        pressBack()
        assertNull(state.detailsId)
    }
}
