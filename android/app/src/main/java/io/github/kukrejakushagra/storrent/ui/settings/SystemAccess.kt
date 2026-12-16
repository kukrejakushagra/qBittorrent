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

import android.app.Activity
import android.content.ActivityNotFoundException
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.provider.Settings
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.platform.LocalContext
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.system.FileOpener
import io.github.kukrejakushagra.storrent.system.Storage
import io.github.kukrejakushagra.storrent.ui.share.PickedItem
import io.github.kukrejakushagra.storrent.ui.share.describePickedItem
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import java.io.File

/**
 * What the share, settings and first-run screens ask of Android. The screens use AndroidSystemAccess;
 * tests provide a fake through LocalSystemAccess, so they need no real storage, picker or settings app.
 */
internal interface SystemAccess {
    /** The folder downloads go to now, for the path in Settings (empty means the default folder). */
    fun downloadDir(settingsPath: String): File

    /** Free bytes in the file system that holds `dir`, or a negative number when unknown. */
    fun freeSpace(dir: File): Long

    /** A short form of a path for people, for example "Download/sTorrent". */
    fun displayPath(dir: File): String

    fun hasAllFilesAccess(): Boolean

    /** True when sharing this item needs a copy first: no All files access, or no real path for the item. */
    fun needsCopyForSharing(uri: Uri, isFolder: Boolean): Boolean = !hasAllFilesAccess()

    /** The real path of a folder picked with the system folder picker, or null when sTorrent cannot use it. */
    fun pathOfPickedFolder(treeUri: Uri): File?

    /** Name, file count and size of a picked file or folder, or null when it cannot be read. */
    suspend fun describe(uri: Uri, isFolder: Boolean): PickedItem?

    /** See Storage.prepareForSharing. */
    suspend fun prepareForSharing(uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): Result<File>

    /** Opens the share sheet with a text. */
    fun shareText(text: String, title: String)

    /** Writes `bytes` to a document the owner chose with the system save dialog. */
    suspend fun writeDocument(uri: Uri, bytes: ByteArray): Result<Unit>

    /** Opens the system screen for "All files access". Returns false when Android has no such screen. */
    fun openAllFilesAccessSettings(): Boolean

    /** Opens the system screen for battery optimisation. Returns false when Android has no such screen. */
    fun openBatterySettings(): Boolean
}

internal class AndroidSystemAccess(private val context: Context) : SystemAccess {
    override fun downloadDir(settingsPath: String): File = Storage.downloadDir(context, settingsPath)

    override fun freeSpace(dir: File): Long = runCatching { Storage.freeSpace(dir) }.getOrDefault(-1L)

    override fun displayPath(dir: File): String {
        val root = Environment.getExternalStorageDirectory().absolutePath
        val path = dir.absolutePath
        return when {
            path == root -> context.getString(R.string.settings_folder_phone)
            path.startsWith("$root/") -> path.removePrefix("$root/")
            else -> path
        }
    }

    override fun hasAllFilesAccess(): Boolean = Storage.hasAllFilesAccess(context)

    override fun needsCopyForSharing(uri: Uri, isFolder: Boolean): Boolean = Storage.needsCopyForSharing(context, uri, isFolder)

    override fun pathOfPickedFolder(treeUri: Uri): File? = Storage.pathOfPickedFolder(context, treeUri)

    override suspend fun describe(uri: Uri, isFolder: Boolean): PickedItem? = withContext(Dispatchers.IO) {
        describePickedItem(context, uri, isFolder)
    }

    override suspend fun prepareForSharing(uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): Result<File> =
        Storage.prepareForSharing(context, uri, isFolder, onProgress)

    override fun shareText(text: String, title: String) = FileOpener.shareText(context, text, title)

    override suspend fun writeDocument(uri: Uri, bytes: ByteArray): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val stream = checkNotNull(context.contentResolver.openOutputStream(uri, "wt")) { "The document cannot be opened." }
            stream.use { it.write(bytes) }
        }
    }

    override fun openAllFilesAccessSettings(): Boolean {
        val packageUri = Uri.fromParts("package", context.packageName, null)
        val intents = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            listOf(
                Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, packageUri),
                Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION),
            )
        } else {
            // Android 9 and 10 have no "All files access"; the storage permission is on the app's page.
            listOf(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, packageUri))
        }
        return intents.any { start(it) }
    }

    override fun openBatterySettings(): Boolean =
        start(Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS)) ||
            start(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.fromParts("package", context.packageName, null)))

    private fun start(intent: Intent): Boolean = try {
        if (context !is Activity) {
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        context.startActivity(intent)
        true
    } catch (_: ActivityNotFoundException) {
        false
    }
}

/** Null means "use AndroidSystemAccess". Tests provide a fake. */
internal val LocalSystemAccess = staticCompositionLocalOf<SystemAccess?> { null }

@Composable
internal fun rememberSystemAccess(): SystemAccess {
    val provided = LocalSystemAccess.current
    val context = LocalContext.current
    return provided ?: remember(context) { AndroidSystemAccess(context) }
}
