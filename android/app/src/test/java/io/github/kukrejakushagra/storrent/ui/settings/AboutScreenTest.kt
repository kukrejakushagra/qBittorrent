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

import androidx.compose.ui.test.junit4.v2.createComposeRule
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.test.ext.junit.runners.AndroidJUnit4
import io.github.kukrejakushagra.storrent.BuildConfig
import io.github.kukrejakushagra.storrent.ui.ScreenHarness
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.annotation.Config

@RunWith(AndroidJUnit4::class)
@Config(sdk = [37])
class AboutScreenTest {
    @get:Rule
    val compose = createComposeRule()

    @Test
    fun aboutShowsVersionEngineAndLicences() {
        val harness = ScreenHarness()
        compose.setContent { harness.Content { AboutScreen(onBack = {}) } }
        compose.onNodeWithText("sTorrent ${BuildConfig.VERSION_NAME}").assertExists()
        // The native engine does not load on a computer, so the line has no version numbers here.
        compose.onNodeWithText("Engine: libtorrent", substring = true).assertExists()
        compose.onNodeWithText("Licence: GNU General Public License, version 2 or later.").assertExists()
        listOf("libtorrent", "libtorrent4j", "Boost", "OpenSSL", "Geist font").forEach { name ->
            compose.onNodeWithText(name).assertExists()
        }
        compose.onNodeWithText("Apache License 2.0").assertExists()
    }

    @Test
    fun aLicenceOpensAndBackCloses() {
        val harness = ScreenHarness()
        var left = false
        compose.setContent { harness.Content { AboutScreen(onBack = { left = true }) } }
        compose.onNodeWithText("Geist font").performScrollTo().performClick()
        compose.onNodeWithText("Geist font licence").assertExists()
        compose.onNodeWithText("SIL OPEN FONT LICENSE", substring = true).assertExists()
        assertEquals(false, left)
    }

    @Test
    fun reflowJoinsTheLinesOfAParagraph() {
        assertEquals("One two three.\n\nFour.", reflowLicence("One two\n  three.\n\n\nFour.\n"))
        assertTrue(reflowLicence("a\r\nb").contains("a b"))
    }
}
