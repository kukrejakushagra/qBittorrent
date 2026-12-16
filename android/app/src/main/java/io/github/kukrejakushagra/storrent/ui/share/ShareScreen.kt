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

package io.github.kukrejakushagra.storrent.ui.share

import android.net.Uri
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable

// OWNER: share-and-settings agent.

/** Where the share flow starts. */
sealed interface ShareStart {
    /** A file or folder the owner picked with the system picker. Starts at step 1. */
    data class NewItem(val uri: Uri, val isFolder: Boolean) : ShareStart

    /** A torrent in the list ("Share" in its menu). Opens step 3, "Ready to share". */
    data class Existing(val torrentId: String) : ShareStart
}

/** The full-screen share flow: choose, working, ready. Toasts go through LocalToast. */
@Composable
fun ShareScreen(start: ShareStart, onClose: () -> Unit) {
    Text("Share")
}
