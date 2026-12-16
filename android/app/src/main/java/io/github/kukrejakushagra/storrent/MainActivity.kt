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

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Intent
import android.graphics.Color
import android.net.Uri
import android.os.Bundle
import android.provider.OpenableColumns
import android.text.format.DateFormat
import androidx.activity.ComponentActivity
import androidx.activity.SystemBarStyle
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.viewModels
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.lifecycle.ViewModel
import androidx.lifecycle.lifecycleScope
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.service.Notifications
import io.github.kukrejakushagra.storrent.service.TorrentService
import io.github.kukrejakushagra.storrent.system.FileOpener
import io.github.kukrejakushagra.storrent.system.Incoming
import io.github.kukrejakushagra.storrent.system.IncomingIntent
import io.github.kukrejakushagra.storrent.system.Storage
import io.github.kukrejakushagra.storrent.ui.AppPlatform
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.Screen
import io.github.kukrejakushagra.storrent.ui.StorrentRoot
import io.github.kukrejakushagra.storrent.ui.share.ShareStart
import io.github.kukrejakushagra.storrent.ui.theme.colorsFor
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.ByteArrayOutputStream
import java.io.File
import java.time.ZoneId

/** Keeps the user interface state over a rotation. */
class MainViewModel : ViewModel() {
    val state = AppState()
}

// The single activity: it shows the screens, opens the system pickers and handles incoming links and files.
class MainActivity : ComponentActivity() {
    private val model: MainViewModel by viewModels()
    private val state: AppState
        get() = model.state
    private val platform = ActivityPlatform()

    private val torrentFilePicker = registerForActivityResult(ActivityResultContracts.OpenMultipleDocuments()) { uris ->
        if (uris.isNotEmpty()) {
            onTorrentFilesPicked(uris)
        }
    }

    private val shareFilePicker = registerForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) {
            state.navigate(Screen.Share(ShareStart.NewItem(uri, isFolder = false)))
        }
    }

    private val shareFolderPicker = registerForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        if (uri != null) {
            state.navigate(Screen.Share(ShareStart.NewItem(uri, isFolder = true)))
        }
    }

    private val saveFolderPicker = registerForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        if (uri != null) {
            state.onSaveFolderPicked(Storage.pathOfPickedFolder(this, uri))
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        if (savedInstanceState == null) {
            handleIntent(intent)
        }
        // "Exit" from the notification, or "Stop sTorrent" after downloads finish, closes the screen too.
        lifecycleScope.launch {
            TorrentService.exitEvents.collect { finishAndRemoveTask() }
        }
        setContent {
            val settings by AppGraph.settings.settings.collectAsState()
            val dark = colorsFor(settings.theme).isDark
            DisposableEffect(dark) {
                val style = if (dark) {
                    SystemBarStyle.dark(Color.TRANSPARENT)
                } else {
                    SystemBarStyle.light(Color.TRANSPARENT, Color.TRANSPARENT)
                }
                enableEdgeToEdge(statusBarStyle = style, navigationBarStyle = style)
                onDispose {}
            }
            StorrentRoot(state, platform)
        }
    }

    override fun onStart() {
        super.onStart()
        TorrentService.ensureRunning(this)
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        setIntent(intent)
        handleIntent(intent)
    }

    /** A notification opens a torrent's details; a magnet link or a .torrent file opens the Add sheet. */
    private fun handleIntent(intent: Intent?) {
        if (intent == null) {
            return
        }
        val torrentId = intent.getStringExtra(Notifications.EXTRA_TORRENT_ID)
        if (torrentId != null) {
            state.openDetails(torrentId)
            return
        }
        val context = applicationContext
        lifecycleScope.launch {
            val incoming = withContext(Dispatchers.IO) { IncomingIntent.parse(context, intent) }
            when (incoming) {
                is Incoming.Source -> state.openAdd(incoming.source)
                is Incoming.Problem -> state.openAdd(problem = incoming.message)
                null -> Unit
            }
        }
    }

    private fun onTorrentFilesPicked(uris: List<Uri>) {
        lifecycleScope.launch {
            val files = withContext(Dispatchers.IO) { uris.map { readTorrentFile(it) } }
            state.onTorrentFilesPicked(files, AppGraph.engine, platform, AppGraph.settings.settings.value.downloadDir)
        }
    }

    /** Reads a picked file. A file that cannot be read, or is far too big for a .torrent file, gives no bytes. */
    private fun readTorrentFile(uri: Uri): TorrentSource.TorrentFile {
        val name = runCatching {
            contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { cursor ->
                if (cursor.moveToFirst()) cursor.getString(0) else null
            }
        }.getOrNull() ?: uri.lastPathSegment?.substringAfterLast('/') ?: "file.torrent"
        val bytes = runCatching {
            contentResolver.openInputStream(uri)?.use { input ->
                val out = ByteArrayOutputStream()
                val buffer = ByteArray(64 * 1024)
                var tooBig = false
                while (!tooBig) {
                    val read = input.read(buffer)
                    if (read < 0) {
                        break
                    }
                    out.write(buffer, 0, read)
                    tooBig = out.size() > MAX_TORRENT_FILE_BYTES
                }
                if (tooBig) ByteArray(0) else out.toByteArray()
            }
        }.getOrNull() ?: ByteArray(0)
        return TorrentSource.TorrentFile(bytes, name)
    }

    /** The real Android side of the screens. */
    private inner class ActivityPlatform : AppPlatform {
        private val activity: MainActivity
            get() = this@MainActivity

        override fun pickTorrentFiles() = torrentFilePicker.launch(arrayOf("application/x-bittorrent", "application/octet-stream", "*/*"))

        override fun pickShareItem(isFolder: Boolean) {
            if (isFolder) {
                shareFolderPicker.launch(null)
            } else {
                shareFilePicker.launch(arrayOf("*/*"))
            }
        }

        override fun pickSaveFolder() = saveFolderPicker.launch(null)

        override fun downloadDir(settingsPath: String): File = Storage.downloadDir(activity, settingsPath)

        override fun freeSpace(dir: File): Long = Storage.freeSpace(dir)

        override fun ensureServiceRunning() = TorrentService.ensureRunning(activity)

        override fun exitApp() {
            TorrentService.exit(activity)
            finishAndRemoveTask()
        }

        override fun openFolder(dir: File): Boolean = FileOpener.openFolder(activity, dir)

        override fun openFile(file: File): Boolean = FileOpener.openFile(activity, file)

        override fun shareText(text: String, title: String) = FileOpener.shareText(activity, text, title)

        override fun copyToClipboard(label: String, text: String) {
            getSystemService(ClipboardManager::class.java)?.setPrimaryClip(ClipData.newPlainText(label, text))
        }

        override fun now(): Long = System.currentTimeMillis()

        override val is24HourClock: Boolean
            get() = DateFormat.is24HourFormat(activity)

        override val zone: ZoneId
            get() = ZoneId.systemDefault()
    }

    private companion object {
        const val MAX_TORRENT_FILE_BYTES = 32 * 1024 * 1024
    }
}
