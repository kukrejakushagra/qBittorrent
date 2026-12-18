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

package io.github.kukrejakushagra.storrent

import android.content.Context
import androidx.test.core.app.ApplicationProvider
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.engine.EngineMapping
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Before
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37])
class SettingsStoreTest {
    private val prefs = ApplicationProvider.getApplicationContext<Context>().getSharedPreferences("settings-store-test", Context.MODE_PRIVATE)

    @Before
    fun clear() {
        prefs.edit().clear().commit()
    }

    @Test
    fun emptyPreferencesGiveTheDefaults() {
        val settings = SettingsStore(prefs).settings.value
        assertEquals(AppSettings(), settings)
        assertEquals(ThemeChoice.System, settings.theme)
        assertEquals("", settings.downloadDir)
        assertEquals(true, settings.wifiOnly)
        assertEquals(true, settings.showAddScreen)
        assertEquals(500, settings.maxConnections)
        assertEquals(100, settings.maxConnectionsPerTorrent)
        assertEquals(WhenFinished.KeepSeeding, settings.whenFinished)
        assertEquals(false, settings.firstRunDone)
    }

    @Test
    fun everyValueSurvivesARestart() {
        val changed = AppSettings(
            theme = ThemeChoice.Sepia,
            downloadDir = "/storage/emulated/0/Download/Films",
            wifiOnly = false,
            showAddScreen = false,
            maxConnections = 300,
            maxConnectionsPerTorrent = 40,
            whenFinished = WhenFinished.StopApp,
            firstRunDone = true,
            useDefaultTrackers = false,
            defaultTrackers = "udp://a.example:1/announce\nudp://b.example:2/announce",
        )
        val store = SettingsStore(prefs)
        store.update { changed }
        assertEquals(changed, store.settings.value)
        assertEquals(changed, SettingsStore(prefs).settings.value)
    }

    @Test
    fun updateChangesOnlyWhatItCopies() {
        val store = SettingsStore(prefs)
        store.update { it.copy(theme = ThemeChoice.Dark) }
        assertEquals(AppSettings(theme = ThemeChoice.Dark), store.settings.value)
    }

    @Test
    fun unknownNamesFallBackToTheDefaults() {
        prefs.edit()
            .putString("theme", "Purple")
            .putString("whenFinished", "ShutDownThePhone")
            .putInt("maxConnections", 250)
            .commit()
        val settings = SettingsStore(prefs).settings.value
        assertEquals(ThemeChoice.System, settings.theme)
        assertEquals(WhenFinished.KeepSeeding, settings.whenFinished)
        assertEquals(250, settings.maxConnections)
    }

    @Test
    fun engineSettingsCarryTheLimits() {
        val settings = AppSettings(maxConnections = 321, maxConnectionsPerTorrent = 12)
        assertEquals(321, settings.engineSettings.maxConnections)
        assertEquals(12, settings.engineSettings.maxConnectionsPerTorrent)
    }

    @Test
    fun defaultTrackersReachTheEngineOnlyWhenOn() {
        val settings = AppSettings(defaultTrackers = " udp://a.example:1/announce \n\nudp://a.example:1/announce\nhttp://b.example/announce")
        assertEquals(listOf("udp://a.example:1/announce", "http://b.example/announce"), settings.defaultTrackerList)
        assertEquals(settings.defaultTrackerList, settings.engineSettings.defaultTrackers)
        assertEquals(emptyList<String>(), settings.copy(useDefaultTrackers = false).engineSettings.defaultTrackers)
        // A new installation starts with the built-in list, and every line of it is a tracker address.
        assertEquals(DefaultTrackers.LIST, AppSettings().engineSettings.defaultTrackers)
        assertTrue(DefaultTrackers.LIST.all { EngineMapping.isTrackerUrl(it) })
    }
}
