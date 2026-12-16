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

package io.github.kukrejakushagra.storrent.ui.firstrun

import android.Manifest
import android.app.Application
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.ui.InstantResultRegistry
import io.github.kukrejakushagra.storrent.ui.ScreenHarness
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37])
class FirstRunScreenTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun getStartedSetsTheFlagAndAsksForNotifications() {
        val harness = ScreenHarness()
        val registry = InstantResultRegistry { input -> (input as Array<*>).associate { it to false } }
        harness.registry = registry
        var done = false
        compose.setContent { harness.Content { FirstRunScreen(onDone = { done = true }) } }
        assertFalse(harness.store.settings.value.firstRunDone)

        compose.onNodeWithText("Get started").performClick()
        compose.waitForIdle()

        assertTrue(harness.store.settings.value.firstRunDone)
        // A "no" is fine: the first start still ends.
        assertTrue(done)
        assertEquals(listOf(Manifest.permission.POST_NOTIFICATIONS), (registry.inputs.single() as Array<*>).toList())
    }

    @Test
    fun nothingIsAskedWhenAlreadyAllowed() {
        val harness = ScreenHarness()
        shadowOf(harness.context as Application).grantPermissions(Manifest.permission.POST_NOTIFICATIONS)
        val registry = InstantResultRegistry { null }
        harness.registry = registry
        var done = false
        compose.setContent { harness.Content { FirstRunScreen(onDone = { done = true }) } }
        compose.onNodeWithText("Get started").performClick()
        assertTrue(done)
        assertTrue(registry.inputs.isEmpty())
    }

    @Test
    fun wifiOnlyCanBeTurnedOff() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { FirstRunScreen(onDone = {}) } }
        compose.onNode(isToggleable() and hasContentDescription("Wi-Fi only")).performClick()
        assertFalse(harness.store.settings.value.wifiOnly)
    }

    @Test
    fun permissionsDependOnTheAndroidVersion() {
        assertEquals(listOf(Manifest.permission.WRITE_EXTERNAL_STORAGE), firstRunPermissions(28))
        assertEquals(listOf(Manifest.permission.WRITE_EXTERNAL_STORAGE), firstRunPermissions(29))
        assertEquals(emptyList<String>(), firstRunPermissions(30))
        assertEquals(listOf(Manifest.permission.POST_NOTIFICATIONS), firstRunPermissions(33))
        assertEquals(listOf(Manifest.permission.POST_NOTIFICATIONS), firstRunPermissions(37))
    }
}
