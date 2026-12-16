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

package io.github.kukrejakushagra.storrent.service

import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.IBinder

// OWNER: engine agent. The foreground service that keeps the engine running, with its progress notification.
class TorrentService : Service() {
    override fun onBind(intent: Intent?): IBinder? = null

    companion object {
        /** Starts the engine and the service when there is something to download or seed. Safe to call often. */
        fun ensureRunning(context: Context) = Unit

        /** Saves, stops the engine and the service, and removes the notification ("Exit"). */
        fun exit(context: Context) = Unit
    }
}
