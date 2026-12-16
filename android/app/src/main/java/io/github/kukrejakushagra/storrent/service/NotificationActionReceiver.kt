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

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import io.github.kukrejakushagra.storrent.AppGraph
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch

/** Handles "Pause all", "Resume all" and "Exit" from the ongoing notification. */
class NotificationActionReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (!AppGraph.isInstalled) {
            return
        }
        val app = context.applicationContext
        when (intent.action) {
            ACTION_EXIT -> TorrentService.exit(app)
            ACTION_PAUSE_ALL, ACTION_RESUME_ALL -> {
                val pending = goAsync()
                scope.launch {
                    try {
                        TorrentService.ensureRunning(app)
                        val engine = AppGraph.engine
                        engine.start()
                        if (intent.action == ACTION_PAUSE_ALL) engine.pauseAll() else engine.resumeAll()
                        TorrentService.ensureRunning(app)
                    } finally {
                        pending.finish()
                    }
                }
            }
        }
    }

    companion object {
        const val ACTION_PAUSE_ALL = "io.github.kukrejakushagra.storrent.action.PAUSE_ALL"
        const val ACTION_RESUME_ALL = "io.github.kukrejakushagra.storrent.action.RESUME_ALL"
        const val ACTION_EXIT = "io.github.kukrejakushagra.storrent.action.EXIT"

        private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    }
}
