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
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.performTextReplacement
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.ui.main.DemoIds
import io.github.kukrejakushagra.storrent.ui.main.TestPlatform
import io.github.kukrejakushagra.storrent.ui.main.installFakes
import io.github.kukrejakushagra.storrent.ui.main.showApp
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
        compose.onNodeWithText("Speed, last minute").assertExists()
        compose.onNodeWithText("Downloading").assertExists()

        compose.onNodeWithText("Files").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").assertExists()
        compose.onNodeWithText("263 MB · 28%").assertExists()
        compose.onNodeWithText("1.1 GB · Skipped").assertExists()

        compose.onNodeWithText("Peers").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("81.4.110.23").assertExists()
        compose.onNodeWithText("Showing 3 of 14 connected peers.").assertExists()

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
    fun aFileRowOpensInPlace() {
        installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.en.srt").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Priority").assertExists()
        compose.onNode(hasText("Open file") and hasClickAction()).assertIsEnabled().performClick()
        compose.waitForIdle()
        assertTrue(platform.calls.any { it.startsWith("openFile") && it.endsWith("Big Buck Bunny.en.srt") })
    }

    @Test
    fun openFileWaitsForTheDownload() {
        installFakes()
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Big Buck Bunny.mp4").performClick()
        compose.waitForIdle()
        compose.onNode(hasText("Open file") and hasClickAction()).assertIsNotEnabled()
        // the skipped file shows its box unticked
        compose.onNodeWithText("Extras/Making of.mp4").performClick()
        compose.waitForIdle()
        compose.onAllNodes(isToggleable())[2].assertIsOff()
    }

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
        compose.onNodeWithText("The speed graph shows while the torrent is running.").assertExists()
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
