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

package io.github.kukrejakushagra.storrent.ui.settings

import android.net.Uri
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performImeAction
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTextReplacement
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.WhenFinished
import io.github.kukrejakushagra.storrent.ui.InstantResultRegistry
import io.github.kukrejakushagra.storrent.ui.ScreenHarness
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config
import java.io.File

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37])
class SettingsScreenTest {
    @get:Rule
    val compose = createComposeRule()

    private fun show(harness: ScreenHarness, onBack: () -> Unit = {}, onOpenAbout: () -> Unit = {}) {
        compose.setContent { harness.Content { SettingsScreen(onBack, onOpenAbout) } }
        compose.waitForIdle()
    }

    private fun numberField(description: String) = compose.onNode(hasSetTextAction() and hasContentDescription(description))

    @Test
    fun choosingAThemeChangesItAtOnce() {
        val harness = ScreenHarness()
        show(harness)
        compose.onNodeWithText("Dark").performClick()
        assertEquals(ThemeChoice.Dark, harness.store.settings.value.theme)
        compose.onNodeWithText("Sepia").performClick()
        assertEquals(ThemeChoice.Sepia, harness.store.settings.value.theme)
    }

    @Test
    fun theFolderShowsItsFreeSpace() {
        val harness = ScreenHarness()
        show(harness)
        compose.onNodeWithText("Download/sTorrent · 31.2 GB free").assertExists()
    }

    @Test
    fun wifiOnlyIsASwitch() {
        val harness = ScreenHarness()
        show(harness)
        val switch = compose.onNode(isToggleable() and hasContentDescription("Wi-Fi only"))
        switch.assertIsOn()
        switch.performClick()
        switch.assertIsOff()
        assertFalse(harness.store.settings.value.wifiOnly)
    }

    @Test
    fun aLowerLimitForAllTorrentsLowersThePerTorrentLimit() {
        val harness = ScreenHarness()
        show(harness)
        numberField("Connections, all torrents").performTextReplacement("50")
        numberField("Connections, all torrents").performImeAction()
        compose.waitForIdle()

        assertEquals(50, harness.store.settings.value.maxConnections)
        assertEquals(50, harness.store.settings.value.maxConnectionsPerTorrent)
        compose.onNodeWithText("Lowered to 50. It cannot be higher than the limit for all torrents.").assertExists()
    }

    @Test
    fun thePerTorrentLimitCannotBeHigher() {
        val harness = ScreenHarness()
        show(harness)
        numberField("Connections per torrent").performTextReplacement("900")
        numberField("Connections per torrent").performImeAction()
        compose.waitForIdle()

        assertEquals(500, harness.store.settings.value.maxConnectionsPerTorrent)
        compose.onNodeWithText("Lowered to 500. It cannot be higher than the limit for all torrents.").assertExists()

        numberField("Connections per torrent").performTextReplacement("80")
        numberField("Connections per torrent").performImeAction()
        compose.waitForIdle()
        assertEquals(80, harness.store.settings.value.maxConnectionsPerTorrent)
        compose.onNodeWithText("Lowered to", substring = true).assertDoesNotExist()
    }

    @Test
    fun aNumberOutsideTheRangeIsNotApplied() {
        val harness = ScreenHarness()
        show(harness)
        numberField("Connections, all torrents").performTextReplacement("0")
        numberField("Connections, all torrents").performImeAction()
        compose.waitForIdle()

        assertEquals(500, harness.store.settings.value.maxConnections)
        compose.onNodeWithText("Type a number from 1 to 2000.").assertExists()
    }

    @Test
    fun whenDownloadsFinishHasTwoChoices() {
        val harness = ScreenHarness()
        show(harness)
        compose.onNodeWithText("Stop sTorrent").performScrollTo().performClick()
        assertEquals(WhenFinished.StopApp, harness.store.settings.value.whenFinished)
        compose.onNode(hasContentDescription("Stop sTorrent stops it when nothing is downloading.", substring = true)).assertExists()
    }

    @Test
    fun aFolderThatAndroidRefusesIsExplained() {
        val harness = ScreenHarness()
        harness.registry = InstantResultRegistry { Uri.parse("content://com.android.externalstorage.documents/tree/primary%3ADCIM") }
        harness.system.pickedFolder = null
        show(harness)
        compose.onNodeWithText("Change").performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Android does not let sTorrent save in this folder. Allow all files access, or choose a folder inside Download.")
            .assertExists()
        assertEquals("/storage/emulated/0/Download/sTorrent", harness.store.settings.value.downloadDir)
    }

    @Test
    fun aUsableFolderIsSaved() {
        val harness = ScreenHarness()
        harness.registry = InstantResultRegistry { Uri.parse("content://com.android.externalstorage.documents/tree/primary%3ADownload%2FFilms") }
        harness.system.pickedFolder = File("/storage/emulated/0/Download/Films")
        show(harness)
        compose.onNodeWithText("Change").performClick()
        compose.waitForIdle()
        assertEquals("/storage/emulated/0/Download/Films", harness.store.settings.value.downloadDir)
        compose.onNodeWithText("Download/Films · 31.2 GB free").assertExists()
    }

    @Test
    fun allFilesAccessAndBatteryOpenTheSystemScreens() {
        val harness = ScreenHarness()
        show(harness)
        compose.onNodeWithText("Allow").performScrollTo().performClick()
        assertEquals(1, harness.system.allFilesAccessOpened)
        compose.onNodeWithText("Battery").performScrollTo().performClick()
        assertEquals(1, harness.system.batteryOpened)
    }

    @Test
    fun grantedAccessReadsAllowed() {
        val harness = ScreenHarness()
        harness.system.allFilesAccess = true
        show(harness)
        compose.onNodeWithText("Allowed").assertExists()
        compose.onNodeWithText("Not allowed").assertDoesNotExist()
        compose.onNodeWithText("Allow").assertDoesNotExist()
    }

    @Test
    fun theAddTorrentScreenCanBeSkipped() {
        val harness = ScreenHarness()
        show(harness)
        val switch = compose.onNode(isToggleable() and hasContentDescription("Show the Add torrent screen"))
        switch.performScrollTo().assertIsOn()
        switch.performClick()
        switch.assertIsOff()
        assertFalse(harness.store.settings.value.showAddScreen)
    }

    @Test
    fun longExplanationsAreBehindTheInfoIcon() {
        val harness = ScreenHarness()
        show(harness)
        compose.onNodeWithText("Pauses on mobile data and on metered Wi-Fi.").assertDoesNotExist()
        compose.onNode(hasContentDescription("About \u201cWi-Fi only\u201d: Pauses on mobile data and on metered Wi-Fi.")).performClick()
        compose.waitForIdle()
        compose.onNodeWithText("Pauses on mobile data and on metered Wi-Fi.").assertExists()
        compose.onNodeWithText("Not allowed").assertExists()
        compose.onNodeWithText("Version", substring = true).assertExists()
    }

    @Test
    fun aboutOpensFromTheLastRow() {
        val harness = ScreenHarness()
        var opened = false
        show(harness, onOpenAbout = { opened = true })
        compose.onNodeWithText("About sTorrent").performScrollTo().performClick()
        assertTrue(opened)
    }
}
