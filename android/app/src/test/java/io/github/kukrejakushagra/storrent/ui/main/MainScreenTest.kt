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

package io.github.kukrejakushagra.storrent.ui.main

import android.app.Application
import androidx.compose.ui.test.assertIsSelected
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.longClick
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.performTouchInput
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.ui.Screen
import io.github.kukrejakushagra.storrent.ui.share.ShareStart
import io.github.kukrejakushagra.storrent.util.SortField
import io.github.kukrejakushagra.storrent.util.SortOrder
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi", application = Application::class)
class MainScreenTest {
    @get:Rule
    val compose = createComposeRule()

    private fun chip(label: String, count: Int) =
        compose.onNode(hasText(label) and hasText(count.toString()) and hasClickAction())

    private fun card(id: String) = compose.onNode(hasTestTag("torrent:$id"))

    @Test
    fun filterChipsShowCounts() {
        installFakes()
        compose.showApp()
        chip("All", 6).assertExists().assertIsSelected()
        // stalled counts as downloading
        chip("Downloading", 2).assertExists()
        chip("Seeding", 1).assertExists()
        chip("Paused", 2).assertExists()
        chip("Errors", 1).assertExists()
    }

    @Test
    fun tappingAChipFiltersTheList() {
        installFakes()
        compose.showApp()
        chip("Paused", 2).performClick()
        compose.waitForIdle()
        chip("Paused", 2).assertIsSelected()
        card(DemoIds.debian).assertExists()
        card(DemoIds.field).assertExists()
        card(DemoIds.ubuntu).assertDoesNotExist()
        card(DemoIds.wikipedia).assertDoesNotExist()
    }

    @Test
    fun searchMatchesNamesThenFiles() {
        installFakes()
        val state = compose.showApp()
        compose.onNode(hasContentDescription("Search or paste a magnet link")).performTextInput("debian")
        compose.waitForIdle()
        assertEquals("debian", state.list.query)
        card(DemoIds.debian).assertExists()
        card(DemoIds.ubuntu).assertDoesNotExist()

        state.list.query = "making of"
        compose.waitForIdle()
        card(DemoIds.ubuntu).assertExists()
        compose.onAllNodes(hasText("File match: extras/making of.mp4")).fetchSemanticsNodes().let { assertEquals(6, it.size) }
    }

    @Test
    fun nothingMatchesOffersToClear() {
        installFakes()
        val state = compose.showApp()
        compose.onNode(hasContentDescription("Search or paste a magnet link")).performTextInput("zzz")
        compose.waitForIdle()
        compose.onNodeWithText("Nothing matches").assertExists()
        compose.onNodeWithText("Show all torrents").performClick()
        compose.waitForIdle()
        assertEquals("", state.list.query)
        card(DemoIds.ubuntu).assertExists()
    }

    @Test
    fun pastingAFullMagnetLinkOpensTheAddSheet() {
        installFakes()
        val state = compose.showApp()
        compose.onNode(hasContentDescription("Search or paste a magnet link"))
            .performTextInput("magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=Big+Buck+Bunny")
        compose.waitForIdle()
        assertNotNull(state.addSheet)
        assertEquals("", state.list.query)
        compose.onNodeWithText("Files in this torrent").assertExists()
    }

    @Test
    fun incompleteMagnetLinkShowsTheError() {
        installFakes()
        compose.showApp()
        compose.onNode(hasContentDescription("Search or paste a magnet link")).performTextInput("magnet:?xt=urn:btih:abc")
        compose.waitForIdle()
        compose.onNodeWithText("This magnet link is incomplete").assertExists()
    }

    @Test
    fun longPressSelectsAndPauseActsOnTheSelection() {
        val engine = installFakes()
        val state = compose.showApp()
        card(DemoIds.ubuntu).performTouchInput { longClick() }
        compose.waitForIdle()
        compose.onNodeWithText("1 selected").assertExists()
        card(DemoIds.bunny).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("2 selected").assertExists()

        compose.onNode(inSelectionBar("Pause")).performClick()
        compose.waitForIdle()
        val states = engine.torrents.value.associate { it.id to it.state }
        assertEquals(SimpleState.Paused, states[DemoIds.ubuntu])
        assertEquals(SimpleState.Paused, states[DemoIds.bunny])
        assertEquals(SimpleState.Stalled, states[DemoIds.sintel])

        // "Select all" takes every torrent the list shows.
        compose.onNode(inSelectionBar("Select all")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("6 selected").assertExists()

        // back clears the selection
        assertTrue(state.back())
        compose.waitForIdle()
        assertTrue(state.list.selection.isEmpty())
        compose.onNodeWithText("6 selected").assertDoesNotExist()
    }

    @Test
    fun removeKeepsTheFilesByDefault() {
        val engine = installFakes()
        compose.showApp()
        compose.onNode(inCard(DemoIds.debian, "Torrent menu")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Remove").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Remove this torrent?").assertExists()
        compose.onNodeWithText("Debian 13 netinst leaves the list. The downloaded files stay on your phone.").assertExists()
        compose.onNode(hasText("Remove") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(listOf(DemoIds.debian) to false, engine.lastRemove)
        assertFalse(engine.torrents.value.any { it.id == DemoIds.debian })
        card(DemoIds.debian).assertDoesNotExist()
    }

    @Test
    fun removeCanDeleteTheFiles() {
        val engine = installFakes()
        compose.showApp()
        card(DemoIds.sintel).performTouchInput { longClick() }
        card(DemoIds.field).performClick()
        compose.waitForIdle()
        compose.onNode(inSelectionBar("Remove")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Remove 2 torrents?").assertExists()
        compose.onNodeWithText("Also delete the downloaded files").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("They leave the list. The downloaded files are deleted from your phone. This cannot be undone.").assertExists()
        compose.onNodeWithText("Remove and delete files").performClick()
        compose.waitForIdle()
        val (ids, deleteFiles) = checkNotNull(engine.lastRemove)
        assertEquals(setOf(DemoIds.sintel, DemoIds.field), ids.toSet())
        assertTrue(deleteFiles)
        assertEquals(4, engine.torrents.value.size)
    }

    @Test
    fun pauseAndResumeButtonChangesTheRow() {
        installFakes()
        compose.showApp()
        // Screen readers hear "Download speed" in place of the blue arrow.
        compose.onNodeWithText("64% of 5.8 GB · Download speed 3.2 MB/s · 16 min left").assertExists()
        compose.onNode(inCard(DemoIds.ubuntu, "Pause")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Paused at 64% of 5.8 GB").assertExists()
        compose.onNode(inCard(DemoIds.ubuntu, "Resume")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Paused at 64% of 5.8 GB").assertDoesNotExist()
        compose.onNode(inCard(DemoIds.ubuntu, "Pause")).assertExists()
    }

    @Test
    fun wifiBannerTurnsWifiOnlyOff() {
        val engine = installFakes()
        engine.setNetworkBlock(NetworkBlock.NotOnWifi)
        compose.showApp()
        compose.onNodeWithText("Paused: not on Wi-Fi").assertExists()
        compose.onNodeWithText("Waiting for a connection · 64% of 5.8 GB").assertExists()
        assertTrue(AppGraph.settings.settings.value.wifiOnly)
        compose.onNodeWithText("Use mobile data").performClick()
        compose.waitForIdle()
        assertFalse(AppGraph.settings.settings.value.wifiOnly)
    }

    @Test
    fun emptyListHasOneButtonThatOffersAddAndShare() {
        installFakes(torrents = emptyList())
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        compose.onNodeWithText("No torrents yet").assertExists()
        // The top bar has no add or share button: the floating button is the only call to action.
        compose.onNode(hasText("Add torrent") and hasClickAction()).assertDoesNotExist()
        compose.onNodeWithText("Share files").assertDoesNotExist()
        compose.onNode(hasTestTag("fab") and hasText("Add or share")).assertExists()

        compose.onNode(hasTestTag("fab")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Share a folder").performClick()
        compose.waitForIdle()
        assertEquals(listOf("pickShareFolder"), platform.calls)
        compose.onNodeWithText("Share a folder").assertDoesNotExist()

        compose.onNode(hasTestTag("fab")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Share a file").performClick()
        compose.waitForIdle()
        assertEquals(listOf("pickShareFolder", "pickShareFile"), platform.calls)

        compose.onNode(hasTestTag("fab")).performClick()
        compose.waitForIdle()
        compose.onNode(hasTestTag("fab:add")).performClick()
        compose.waitForIdle()
        assertNotNull(state.addSheet)
    }

    @Test
    fun floatingButtonIsSmallWithTorrentsAndHiddenWhileSelecting() {
        installFakes()
        compose.showApp()
        compose.onNode(hasTestTag("fab")).assertExists()
        compose.onNode(hasTestTag("fab") and hasText("Add or share")).assertDoesNotExist()

        // A tap outside the actions closes them.
        compose.onNode(hasTestTag("fab")).performClick()
        compose.waitForIdle()
        compose.onNode(hasTestTag("fab:add")).assertExists()
        compose.onNode(hasTestTag("fab:scrim")).performClick()
        compose.waitForIdle()
        compose.onNode(hasTestTag("fab:add")).assertDoesNotExist()

        card(DemoIds.bunny).performTouchInput { longClick() }
        compose.waitForIdle()
        compose.onNode(hasTestTag("selectionBar")).assertExists()
        compose.onNode(hasTestTag("fab")).assertDoesNotExist()
    }

    @Test
    fun torrentMenuCopiesAndShares() {
        installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        compose.onNode(inCard(DemoIds.bunny, "Torrent menu")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Copy magnet link").performClick()
        compose.waitForIdle()
        assertTrue(checkNotNull(platform.clipboard).startsWith("magnet:?xt=urn:btih:${DemoIds.bunny}"))

        compose.onNode(inCard(DemoIds.bunny, "Torrent menu")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Share").performClick()
        compose.waitForIdle()
        assertEquals(Screen.Share(ShareStart.Existing(DemoIds.bunny)), state.screen)
        assertTrue(state.back())
        assertEquals(Screen.Main, state.screen)
    }

    @Test
    fun torrentMenuAsksTrackersForPeersWhileRunning() {
        val engine = installFakes()
        val state = compose.showApp()
        compose.onNode(inCard(DemoIds.sintel, "Torrent menu")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Ask trackers for peers now").performClick()
        compose.waitForIdle()
        assertEquals(listOf(DemoIds.sintel), engine.reannounced)
        assertEquals("Asked 3 trackers for more peers", state.toast.current?.title)
        assertEquals("Sintel (2010) open movie", state.toast.current?.text)

        // A paused torrent does not offer it.
        compose.onNode(inCard(DemoIds.debian, "Torrent menu")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Add trackers").assertExists()
        compose.onNodeWithText("Ask trackers for peers now").assertDoesNotExist()
    }

    @Test
    fun sortMenuChangesTheFieldAndTheOrder() {
        installFakes()
        val state = compose.showApp()
        compose.onNode(hasContentDescription("Sort: Date added, newest first")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Name").performClick()
        compose.waitForIdle()
        assertEquals(SortField.Name, state.list.sortField)
        assertEquals(SortOrder.Ascending, state.list.sortOrder)
        compose.onNode(hasContentDescription("Sort: Name, a to z")).performClick()
        compose.waitForIdle()
        compose.onNode(hasText("Z to A") and hasClickAction()).performClick()
        compose.waitForIdle()
        assertEquals(SortField.Name, state.list.sortField)
        assertEquals(SortOrder.Descending, state.list.sortOrder)
    }

    @Test
    fun moreMenuOpensSettingsAndExits() {
        installFakes()
        val platform = TestPlatform()
        val state = compose.showApp(platform = platform)
        compose.onNode(hasContentDescription("More")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Settings").performClick()
        compose.waitForIdle()
        assertEquals(Screen.Settings, state.screen)
        state.back()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("More")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Exit").performClick()
        compose.waitForIdle()
        assertTrue("exitApp" in platform.calls)
        assertNull(state.addSheet)
    }
}
