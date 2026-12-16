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
import java.io.File

// OWNER: engine agent. Opens downloaded files and folders in other apps.
object FileOpener {
    /** Opens a finished file with the app Android picks. Returns false when no app can open it. */
    fun openFile(context: Context, file: File): Boolean = false

    /** Opens a folder in the Files app, where possible. Returns false when no app can show it. */
    fun openFolder(context: Context, dir: File): Boolean = false

    /** Opens the Android share sheet with a text, for example a magnet link. */
    fun shareText(context: Context, text: String, title: String) = Unit

    /** Opens the Android share sheet with a file, for example a made .torrent file. */
    fun shareFile(context: Context, file: File, mimeType: String, title: String) = Unit
}
