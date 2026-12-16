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
import androidx.compose.ui.test.performTouchInput
import com.github.takahirom.roborazzi.ExperimentalRoborazziApi
import com.github.takahirom.roborazzi.captureRoboImage
import com.github.takahirom.roborazzi.captureScreenRoboImage
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.TrackersRequest
import io.github.kukrejakushagra.storrent.ui.details.DetailsTab
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.ParameterizedRobolectricTestRunner
import org.robolectric.RobolectricTestRunner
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
        compose.onNode(hasText("Date added") and hasClickAction()).performClick()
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

@RunWith(RobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w1280dp-h800dp-xhdpi", application = Application::class)
class TabletScreenshotTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun twoPane() {
        installFakes(theme = ThemeChoice.Light)
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/tablet_two_pane_light.png")
    }

    @Test
    fun twoPaneFiles() {
        installFakes(theme = ThemeChoice.Light)
        val state = compose.showApp()
        state.openDetails(DemoIds.bunny)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/tablet_two_pane_files_light.png")
    }

    @Test
    fun addSheet() {
        installFakes(theme = ThemeChoice.Light)
        val state = compose.showApp()
        state.openAdd(link = DEMO_MAGNET)
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/tablet_add_sheet_light.png")
    }
}

/** A tablet held upright: the details fill the screen, and the files still show as a tree. */
@RunWith(RobolectricTestRunner::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w800dp-h1280dp-xhdpi", application = Application::class)
class TabletPortraitScreenshotTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun filesTree() {
        installFakes(theme = ThemeChoice.Light)
        val state = compose.showApp()
        state.openDetails(DemoIds.ubuntu)
        state.detailsTab = DetailsTab.Files
        compose.waitForIdle()
        compose.onNodeWithText("Interviews").performClick()
        compose.waitForIdle()
        compose.onRoot().captureRoboImage("$SCREENSHOTS/tablet_portrait_files_tree_light.png")
    }
}
