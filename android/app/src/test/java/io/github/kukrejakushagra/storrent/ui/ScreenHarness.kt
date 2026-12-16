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

import android.content.Context
import android.net.Uri
import androidx.activity.compose.LocalActivityResultRegistryOwner
import androidx.activity.result.ActivityResultRegistry
import androidx.activity.result.ActivityResultRegistryOwner
import androidx.activity.result.contract.ActivityResultContract
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.core.app.ActivityOptionsCompat
import androidx.test.core.app.ApplicationProvider
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.SettingsStore
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.ui.common.LocalToast
import io.github.kukrejakushagra.storrent.ui.common.ToastState
import io.github.kukrejakushagra.storrent.ui.settings.LocalSystemAccess
import io.github.kukrejakushagra.storrent.ui.settings.SystemAccess
import io.github.kukrejakushagra.storrent.ui.share.PickedItem
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import kotlinx.coroutines.CompletableDeferred
import java.io.File
import java.io.IOException

/** A SystemAccess with fixed answers, so tests and screenshots need no real storage or system screens. */
internal class FakeSystemAccess : SystemAccess {
    var allFilesAccess = false
    var free = 33_500_000_000L
    var item: PickedItem? = PickedItem(name = "Holiday photos", isFolder = true, files = 248, bytes = 1_610_612_736, parent = "Pictures")

    /** What prepareForSharing returns; null makes it fail like a full disk. */
    var prepared: File? = null

    /** When set, prepareForSharing reports 42% and waits for it, so a test can see step 2. */
    var prepareGate: CompletableDeferred<Unit>? = null

    /** What pathOfPickedFolder returns. */
    var pickedFolder: File? = null

    val sharedTexts = mutableListOf<String>()
    val writtenDocuments = mutableMapOf<Uri, ByteArray>()
    var allFilesAccessOpened = 0
    var batteryOpened = 0

    override fun downloadDir(settingsPath: String): File = File(settingsPath.ifEmpty { FakeEngine.DEMO_ROOT })

    override fun freeSpace(dir: File): Long = free

    override fun displayPath(dir: File): String = dir.path.removePrefix("/storage/emulated/0/")

    override fun hasAllFilesAccess(): Boolean = allFilesAccess

    override fun pathOfPickedFolder(treeUri: Uri): File? = pickedFolder

    override suspend fun describe(uri: Uri, isFolder: Boolean): PickedItem? = item

    override suspend fun prepareForSharing(uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): Result<File> {
        onProgress(0.42f)
        prepareGate?.await()
        onProgress(1f)
        return prepared?.let { Result.success(it) } ?: Result.failure(IOException("No space left on device"))
    }

    override fun shareText(text: String, title: String) {
        sharedTexts += text
    }

    override suspend fun writeDocument(uri: Uri, bytes: ByteArray): Result<Unit> {
        writtenDocuments[uri] = bytes
        return Result.success(Unit)
    }

    override fun openAllFilesAccessSettings(): Boolean {
        allFilesAccessOpened += 1
        return true
    }

    override fun openBatterySettings(): Boolean {
        batteryOpened += 1
        return true
    }
}

/** An activity result registry that answers every request at once with `answer(input)`. */
internal class InstantResultRegistry(private val answer: (Any?) -> Any?) : ActivityResultRegistry() {
    val inputs = mutableListOf<Any?>()

    override fun <I, O> onLaunch(requestCode: Int, contract: ActivityResultContract<I, O>, input: I, options: ActivityOptionsCompat?) {
        inputs += input
        dispatchResult(requestCode, answer(input))
    }
}

/** The fakes behind one screen test: the engine, the settings, the toast and the system access. */
internal class ScreenHarness(theme: ThemeChoice = ThemeChoice.Light) {
    val context: Context = ApplicationProvider.getApplicationContext()
    val engine = FakeEngine()
    val store: SettingsStore
    val toast = ToastState()
    val system = FakeSystemAccess()
    var registry: ActivityResultRegistry? = null

    init {
        val prefs = context.getSharedPreferences("screen-test", Context.MODE_PRIVATE)
        prefs.edit().clear().commit()
        store = SettingsStore(prefs)
        store.update { it.copy(theme = theme, downloadDir = FakeEngine.DEMO_ROOT) }
        AppGraph.install(engine, store)
    }

    /** The screen as the app shows it: the theme follows the settings, as in MainActivity. */
    @Composable
    fun Content(content: @Composable () -> Unit) {
        val settings by store.settings.collectAsState()
        val customRegistry = registry
        val owner = customRegistry?.let { reg -> object : ActivityResultRegistryOwner { override val activityResultRegistry = reg } }
        if (owner != null) {
            CompositionLocalProvider(LocalActivityResultRegistryOwner provides owner) {
                Themed(settings.theme, content)
            }
        } else {
            Themed(settings.theme, content)
        }
    }

    @Composable
    private fun Themed(theme: ThemeChoice, content: @Composable () -> Unit) {
        CompositionLocalProvider(LocalToast provides toast, LocalSystemAccess provides system) {
            StorrentTheme(theme, content)
        }
    }
}
