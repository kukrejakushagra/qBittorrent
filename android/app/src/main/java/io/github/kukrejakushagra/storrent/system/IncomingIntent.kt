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
import android.content.Intent
import io.github.kukrejakushagra.storrent.engine.TorrentSource

// OWNER: engine agent. Turns an incoming Intent (magnet link, .torrent file, shared text) into a torrent source.
sealed interface Incoming {
    data class Source(val source: TorrentSource) : Incoming

    /** A plain sentence for the add sheet, for example "holiday.torrent is damaged or is not a torrent file." */
    data class Problem(val message: String) : Incoming
}

object IncomingIntent {
    /** Null when the intent carries nothing for sTorrent (for example the launcher intent). */
    fun parse(context: Context, intent: Intent?): Incoming? = null
}
