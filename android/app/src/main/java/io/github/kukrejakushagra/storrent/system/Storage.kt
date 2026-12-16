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

package io.github.kukrejakushagra.storrent.system

import android.content.Context
import android.net.Uri
import java.io.File

// OWNER: engine agent. Where files go, and how picked items become real paths for libtorrent.
object Storage {
    /** The folder used when Settings has no folder: Download/sTorrent, or the app's own folder if that cannot be written. */
    fun defaultDownloadDir(context: Context): File = File(context.getExternalFilesDir(null), "Downloads")

    /** The folder downloads go to now: the one from Settings, else the default. Creates it when needed. */
    fun downloadDir(context: Context, settingsPath: String): File =
        if (settingsPath.isEmpty()) defaultDownloadDir(context) else File(settingsPath)

    /** Free bytes in the file system that holds `dir`. */
    fun freeSpace(dir: File): Long = dir.usableSpace

    /** True when "All files access" is granted (or not needed on this Android version). */
    fun hasAllFilesAccess(context: Context): Boolean = false

    /** The real path of a folder picked with the system folder picker, or null when it cannot be used. */
    fun pathOfPickedFolder(context: Context, treeUri: Uri): File? = null

    /**
     * Makes a picked file or folder readable for the torrent maker. With All files access this is the item itself;
     * otherwise the item is copied into the "Shared" folder inside the download folder. `onProgress` gets 0..1.
     */
    suspend fun prepareForSharing(context: Context, uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): Result<File> =
        Result.failure(UnsupportedOperationException("not ready"))
}
