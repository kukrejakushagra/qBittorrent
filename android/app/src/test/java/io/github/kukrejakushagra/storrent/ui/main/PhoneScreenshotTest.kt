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
import android.os.Looper
import androidx.compose.ui.test.hasClickAction
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.hasText
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.longClick
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.onRoot
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollToNode
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.test.swipeUp
import com.github.takahirom.roborazzi.ExperimentalRoborazziApi
import com.github.takahirom.roborazzi.captureRoboImage
import com.github.takahirom.roborazzi.captureScreenRoboImage
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.ScreenHarness
import io.github.kukrejakushagra.storrent.ui.TrackersRequest
import io.github.kukrejakushagra.storrent.ui.common.SpeedRange
import io.github.kukrejakushagra.storrent.ui.details.DetailsTab
import io.github.kukrejakushagra.storrent.ui.settings.SettingsScreen
import kotlinx.coroutines.CompletableDeferred
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.ParameterizedRobolectricTestRunner
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.time.Duration

// Screenshots of the phone screens in the Light, Dark and Sepia themes.
// Record them with `./gradlew recordRoborazziDebug`; `verifyRoborazziDebug` compares them.

const val SCREENSHOTS = "src/test/screenshots"
const val DEMO_MAGNET = "magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=Big+Buck+Bunny"

@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi", application = Application::class)
class PhoneScreenshotTest(private val theme: ThemeChoice) {
    @get:Rule
    val compose = createComposeRule()

    private fun shot(name: String) {
        // Let ripples of taps fade out. The ripple is a platform drawable, animated by the main looper's clock.
        compose.mainClock.advanceTimeBy(2_000)
        shadowOf(Looper.getMainLooper()).idleFor(Duration.ofSeconds(3))
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/${name}_${theme.name.lowercase()}.png")
    }

    @OptIn(ExperimentalRoborazziApi::class) // codespell:ignore
    private fun screenShot(name: String) {
        compose.waitForIdle()
        captureScreenRoboImage("$SCREENSHOTS/${name}_${theme.name.lowercase()}.png")
    }

    private fun start(state: AppState = AppState()): AppState {
        installFakes(theme = theme)
        return compose.showApp(state)
    }

    @Test
    fun mainList() {
        start()
        shot("main_list")
    }

    @Test
    fun mainSortMenu() {
        start()
        compose.onNode(hasContentDescription("Sort: Date added, newest first")).performClick()
        screenShot("main_sort_menu")
    }

    @Test
    fun mainTorrentMenu() {
        start()
        compose.onNode(inCard(DemoIds.ubuntu, "Torrent menu")).performClick()
        screenShot("main_torrent_menu")
    }

    @Test
    fun mainEmpty() {
        installFakes(torrents = emptyList(), theme = theme)
        compose.showApp()
        shot("main_empty")
    }

    @Test
    fun mainAddOrShareOpen() {
        start()
        compose.onNode(hasTestTag("fab")).performClick()
        shot("main_fab_open")
    }

    @Test
    fun mainSelection() {
        start()
        compose.onNode(hasTestTag("torrent:${DemoIds.ubuntu}")).performTouchInput { longClick() }
        compose.onNode(hasTestTag("torrent:${DemoIds.sintel}")).performClick()
        shot("main_selection")
    }

    @Test
    fun mainWifiBanner() {
        installFakes(theme = theme).setNetworkBlock(NetworkBlock.NotOnWifi)
        compose.showApp()
        shot("main_wifi_banner")
    }

    @Test
    fun detailsOverview() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        shot("details_overview")
    }

    @Test
    fun detailsProblem() {
        val state = start()
        state.openDetails(DemoIds.wikipedia)
        shot("details_error")
    }

    private fun startFiles(): AppState {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        return state
    }

    @Test
    fun detailsFiles() {
        startFiles()
        shot("details_files")
    }

    @Test
    fun detailsFilesInAFolder() {
        startFiles()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        shot("details_files_folder")
    }

    @Test
    fun detailsFolderMenu() {
        startFiles()
        compose.onNode(hasText("Extras") and hasClickAction()).performClick()
        compose.waitForIdle()
        compose.onNode(hasContentDescription("More for this folder")).performClick()
        screenShot("details_files_folder_menu")
    }

    @Test
    fun detailsFileMenu() {
        startFiles()
        compose.onNodeWithText("Big Buck Bunny.mp4").performClick()
        screenShot("details_files_file_menu")
    }

    @Test
    fun detailsNoFilesSelected() {
        startFiles()
        compose.onNodeWithText("Extras").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Select all").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Select none").performClick()
        shot("details_files_none")
    }

    @Test
    fun detailsPeers() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Peers
        shot("details_peers")
    }

    @Test
    fun detailsTrackers() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Trackers
        shot("details_trackers")
    }

    @Test
    fun addSheet() {
        val state = start()
        state.openAdd(link = DEMO_MAGNET)
        shot("add_sheet")
    }

    @Test
    fun mainSearch() {
        val state = start()
        state.list.query = "ubuntu"
        shot("main_search")
    }

    @Test
    fun mainNothingMatches() {
        val state = start()
        state.list.query = "holiday"
        shot("main_nothing_matches")
    }

    @Test
    fun detailsSpeedLastHour() {
        val state = start()
        state.speedRange = SpeedRange.LastHour
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        compose.onNode(hasTestTag("details:overview")).performScrollToNode(hasText("Last hour"))
        shot("details_speed_last_hour")
    }

    @Test
    fun detailsSpeedSinceAdded() {
        val state = start()
        state.speedRange = SpeedRange.SinceAdded
        state.openDetails(DemoIds.bunny)
        compose.waitForIdle()
        compose.onNode(hasTestTag("details:overview")).performScrollToNode(hasText("Since added"))
        shot("details_speed_since_added")
    }

    @Test
    fun addSheetLoading() {
        val state = start()
        state.engine().inspectGate = CompletableDeferred()
        state.openAdd(link = DEMO_MAGNET)
        shot("add_sheet_loading")
    }

    @Test
    fun removeDialog() {
        val state = start()
        state.removeIds = listOf(DemoIds.debian)
        screenShot("remove_dialog")
    }

    @Test
    fun addTrackersDialog() {
        val state = start()
        state.trackersRequest = TrackersRequest(listOf(DemoIds.sintel), "Sintel (2010) open movie", false)
        screenShot("add_trackers_dialog")
    }

    companion object {
        @JvmStatic
        @ParameterizedRobolectricTestRunner.Parameters(name = "{0}")
        fun themes(): List<Array<Any>> = listOf(ThemeChoice.Light, ThemeChoice.Dark, ThemeChoice.Sepia).map { arrayOf(it) }
    }
}

/** The engine installFakes() put in AppGraph. */
private fun AppState.engine(): RecordingEngine = AppGraph.engine as RecordingEngine

/** The screens of other sizes, in the Light and Dark themes. */
abstract class SizeScreenshotTest(private val prefix: String, protected val theme: ThemeChoice) {
    @get:Rule
    val compose = createComposeRule()

    protected fun start(): AppState {
        installFakes(theme = theme)
        return compose.showApp()
    }

    /** The settings, with the fake folder and free space of the other screen tests. */
    protected fun settingsShot() {
        val harness = ScreenHarness(theme)
        compose.setContent { harness.Content { SettingsScreen(onBack = {}, onOpenAbout = {}) } }
        shot("settings")
    }

    protected fun shot(name: String) {
        compose.mainClock.advanceTimeBy(2_000)
        shadowOf(Looper.getMainLooper()).idleFor(Duration.ofSeconds(3))
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/${prefix}_${name}_${theme.name.lowercase()}.png")
    }

    companion object {
        @JvmStatic
        @ParameterizedRobolectricTestRunner.Parameters(name = "{0}")
        fun themes(): List<Array<Any>> = listOf(ThemeChoice.Light, ThemeChoice.Dark).map { arrayOf(it) }
    }
}

/** A tablet held sideways: the list and the details side by side, the overview above the tabs. */
@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w1280dp-h800dp-xhdpi", application = Application::class)
class TabletScreenshotTest(theme: ThemeChoice) : SizeScreenshotTest("tablet", theme) {
    @Test
    fun twoPane() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        shot("two_pane")
    }

    @Test
    fun twoPaneFiles() {
        val state = start()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        shot("two_pane_files")
    }

    @Test
    fun twoPaneSinceAdded() {
        val state = start()
        state.speedRange = SpeedRange.SinceAdded
        state.openDetails(DemoIds.sintel)
        state.detailsTab = DetailsTab.Peers
        shot("two_pane_since_added")
    }

    @Test
    fun addSheet() {
        val state = start()
        state.openAdd(link = DEMO_MAGNET)
        shot("add_sheet")
    }

    @Test
    fun settings() = settingsShot()
}

/** A tablet held upright: still side by side, with a narrower details pane. */
@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w800dp-h1280dp-xhdpi", application = Application::class)
class TabletPortraitScreenshotTest(theme: ThemeChoice) : SizeScreenshotTest("tablet_portrait", theme) {
    @Test
    fun twoPane() {
        val state = start()
        state.speedRange = SpeedRange.LastHour
        state.openDetails(DemoIds.ubuntu)
        shot("two_pane")
    }

    @Test
    fun filesTree() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").performClick()
        shot("files_tree")
    }

    @Test
    fun settings() = settingsShot()
}

/** A small tablet: the pane is short, so the overview scrolls away and the tab row stays. */
@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w960dp-h600dp-mdpi", application = Application::class)
class SmallTabletScreenshotTest(theme: ThemeChoice) : SizeScreenshotTest("tablet_short", theme) {
    @Test
    fun details() {
        val state = start()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        shot("details")
    }

    @Test
    fun detailsScrolled() {
        val state = start()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        repeat(2) { compose.onNode(hasTestTag("files:list")).performTouchInput { swipeUp() } }
        shot("details_scrolled")
    }
}

/** A phone held sideways: still one column, and the details fill the screen. */
@RunWith(ParameterizedRobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w891dp-h411dp-land-xxhdpi", application = Application::class)
class PhoneLandscapeScreenshotTest(theme: ThemeChoice) : SizeScreenshotTest("phone_landscape", theme) {
    @Test
    fun mainList() {
        start()
        shot("main_list")
    }

    @Test
    fun details() {
        val state = start()
        state.openDetails(DemoIds.ubuntu)
        shot("details")
    }
}
