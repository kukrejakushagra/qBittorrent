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

package io.github.kukrejakushagra.storrent.ui

import android.net.Uri
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.onRoot
import androidx.compose.ui.test.performClick
import androidx.test.ext.junit.runners.AndroidJUnit4
import com.github.takahirom.roborazzi.captureRoboImage
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.ui.firstrun.FirstRunScreen
import io.github.kukrejakushagra.storrent.ui.settings.AboutScreen
import io.github.kukrejakushagra.storrent.ui.settings.SettingsScreen
import io.github.kukrejakushagra.storrent.ui.share.ShareScreen
import io.github.kukrejakushagra.storrent.ui.share.ShareStart
import kotlinx.coroutines.CompletableDeferred
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import org.robolectric.annotation.GraphicsMode
import java.io.File

/**
 * Screenshots of the share, settings, about and first-run screens in Light, Dark and Sepia on a phone.
 * `./gradlew recordRoborazziDebug` writes them to src/test/screenshots; `verifyRoborazziDebug` compares.
 * Each test shows one screen and switches the theme in the settings, as the owner would.
 */
@RunWith(AndroidJUnit4::class)
@GraphicsMode(GraphicsMode.Mode.NATIVE)
@Config(sdk = [37], qualifiers = "w411dp-h891dp-xxhdpi")
class ShareAndSettingsScreenshotTest {
    @get:Rule
    val compose = createComposeRule()

    @get:Rule
    val temp = TemporaryFolder()

    private val folderUri: Uri = Uri.parse("content://com.android.externalstorage.documents/tree/primary%3APictures%2FHoliday%20photos")

    private fun captureInEveryTheme(harness: ScreenHarness, name: String) {
        for (theme in listOf(ThemeChoice.Light, ThemeChoice.Dark, ThemeChoice.Sepia)) {
            harness.store.update { it.copy(theme = theme) }
            compose.waitForIdle()
            compose.onRoot().captureRoboImage("src/test/screenshots/${name}_${theme.name.lowercase()}.png")
        }
    }

    private fun preparedFolder(): File = File(temp.root, "Holiday photos").apply { mkdirs() }

    @Test
    fun shareChoose() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { ShareScreen(ShareStart.NewItem(folderUri, isFolder = true), onClose = {}) } }
        captureInEveryTheme(harness, "share_choose")
    }

    @Test
    fun shareWorking() {
        val harness = ScreenHarness()
        harness.system.prepared = preparedFolder()
        harness.system.prepareGate = CompletableDeferred()
        compose.setContent { harness.Content { ShareScreen(ShareStart.NewItem(folderUri, isFolder = true), onClose = {}) } }
        compose.onNodeWithText("Share").performClick()
        captureInEveryTheme(harness, "share_working")
    }

    @Test
    fun shareReady() {
        val harness = ScreenHarness()
        harness.system.prepared = preparedFolder()
        compose.setContent { harness.Content { ShareScreen(ShareStart.NewItem(folderUri, isFolder = true), onClose = {}) } }
        compose.onNodeWithText("Share").performClick()
        captureInEveryTheme(harness, "share_ready")
    }

    @Test
    fun settings() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { SettingsScreen(onBack = {}, onOpenAbout = {}) } }
        captureInEveryTheme(harness, "settings")
    }

    @Test
    fun about() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { AboutScreen(onBack = {}) } }
        captureInEveryTheme(harness, "about")
    }

    @Test
    fun firstRun() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { FirstRunScreen(onDone = {}) } }
        captureInEveryTheme(harness, "firstrun")
    }
}
