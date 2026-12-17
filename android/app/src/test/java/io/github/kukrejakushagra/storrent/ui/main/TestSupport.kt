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

import android.content.Context
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.hasAnyAncestor
import androidx.compose.ui.test.hasContentDescription
import androidx.compose.ui.test.hasTestTag
import androidx.compose.ui.test.junit4.ComposeContentTestRule
import androidx.test.core.app.ApplicationProvider
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.SettingsStore
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.engine.InspectResult
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.ui.AppPlatform
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.StorrentRoot
import kotlinx.coroutines.CompletableDeferred
import java.io.File
import java.time.ZoneId
import java.time.ZoneOffset

// Shared helpers of the screen tests: a fake platform, an engine that records what it was asked,
// and the setup that installs both before the screens start.

/** The Android side of the screens, without Android: it records what the screens asked for. */
class TestPlatform : AppPlatform {
    val calls = mutableListOf<String>()
    var clipboard: String? = null
    var freeBytes: Long = 33_500_000_000 // "31.2 GB free"

    override fun pickTorrentFiles() {
        calls += "pickTorrentFiles"
    }

    override fun pickShareItem(isFolder: Boolean) {
        calls += if (isFolder) "pickShareFolder" else "pickShareFile"
    }

    override fun pickSaveFolder() {
        calls += "pickSaveFolder"
    }

    override fun downloadDir(settingsPath: String): File = File(settingsPath.ifEmpty { FakeEngine.DEMO_ROOT })

    override fun freeSpace(dir: File): Long = freeBytes

    override fun ensureServiceRunning() {
        calls += "ensureServiceRunning"
    }

    override fun exitApp() {
        calls += "exitApp"
    }

    override fun openFolder(dir: File): Boolean {
        calls += "openFolder ${dir.path}"
        return true
    }

    override fun openFile(file: File): Boolean {
        calls += "openFile ${file.path}"
        return true
    }

    override fun shareText(text: String, title: String) {
        calls += "shareText $text"
    }

    override fun copyToClipboard(label: String, text: String) {
        clipboard = text
    }

    override fun now(): Long = FakeEngine.DEMO_NOW

    override val is24HourClock: Boolean = true

    override val zone: ZoneId = ZoneOffset.UTC
}

/** FakeEngine with a record of the calls whose effect the fake does not keep. */
class RecordingEngine(val fake: FakeEngine) : Engine by fake {
    var lastRemove: Pair<Collection<String>, Boolean>? = null
        private set
    var lastTrackers: Pair<Collection<String>, List<String>>? = null
        private set

    override suspend fun remove(ids: Collection<String>, deleteFiles: Boolean) {
        lastRemove = ids.toList() to deleteFiles
        fake.remove(ids, deleteFiles)
    }

    override fun addTrackers(ids: Collection<String>, urls: List<String>) {
        lastTrackers = ids.toList() to urls
        fake.addTrackers(ids, urls)
    }

    /** When set, inspect() waits for it: the Add screen keeps showing that it is getting the file list. */
    var inspectGate: CompletableDeferred<Unit>? = null

    override suspend fun inspect(source: TorrentSource, timeoutSeconds: Int): InspectResult {
        inspectGate?.await()
        return fake.inspect(source, timeoutSeconds)
    }

    /** The torrents asked "Ask trackers for peers now", in order. */
    val reannounced = mutableListOf<String>()

    override suspend fun reannounce(id: String): Int {
        reannounced += id
        return fake.reannounce(id)
    }
}

/** The ids of the demo torrents, in the order of FakeEngine.demoTorrents(). */
object DemoIds {
    private val all = FakeEngine.demoTorrents().map { it.id }
    val ubuntu = all[0]
    val bunny = all[1]
    val sintel = all[2]
    val debian = all[3]
    val field = all[4]
    val wikipedia = all[5]
}

/** Installs a recording FakeEngine and fresh settings (first run done) into AppGraph. */
fun installFakes(
    torrents: List<TorrentSnapshot> = FakeEngine.demoTorrents(),
    theme: ThemeChoice = ThemeChoice.Light,
): RecordingEngine {
    val context = ApplicationProvider.getApplicationContext<Context>()
    val prefs = context.getSharedPreferences("test-settings", Context.MODE_PRIVATE)
    prefs.edit().clear().commit()
    val settings = SettingsStore(prefs)
    settings.update { it.copy(firstRunDone = true, theme = theme) }
    val engine = RecordingEngine(FakeEngine(torrents))
    AppGraph.install(engine, settings)
    return engine
}

/** Shows the whole app (as MainActivity does) with a test platform. */
fun ComposeContentTestRule.showApp(state: AppState = AppState(), platform: TestPlatform = TestPlatform()): AppState {
    // No ripples: they are animated by the platform, so a screenshot could catch one half faded.
    setContent {
        CompositionLocalProvider(LocalRippleConfiguration provides null) {
            StorrentRoot(state, platform)
        }
    }
    waitForIdle()
    return state
}

/** The node with this content description inside the card of torrent `id`. */
fun inCard(id: String, description: String): SemanticsMatcher =
    hasContentDescription(description) and hasAnyAncestor(hasTestTag("torrent:$id"))

/** The node with this content description in the selection bar. */
fun inSelectionBar(description: String): SemanticsMatcher =
    hasContentDescription(description) and hasAnyAncestor(hasTestTag("selectionBar"))
