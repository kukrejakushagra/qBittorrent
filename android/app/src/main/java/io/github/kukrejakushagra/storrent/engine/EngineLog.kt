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

package io.github.kukrejakushagra.storrent.engine

import android.util.Log

/** Logging of the engine. JVM tests replace [sink], because android.util.Log does not exist there. */
object EngineLog {
    enum class Level { Info, Warning, Error }

    @Volatile
    var sink: (Level, String, String, Throwable?) -> Unit = { level, tag, message, error ->
        when (level) {
            Level.Info -> Log.i(tag, message, error)
            Level.Warning -> Log.w(tag, message, error)
            Level.Error -> Log.e(tag, message, error)
        }
    }

    fun i(tag: String, message: String, error: Throwable? = null) = sink(Level.Info, tag, message, error)

    fun w(tag: String, message: String, error: Throwable? = null) = sink(Level.Warning, tag, message, error)

    fun e(tag: String, message: String, error: Throwable? = null) = sink(Level.Error, tag, message, error)
}
