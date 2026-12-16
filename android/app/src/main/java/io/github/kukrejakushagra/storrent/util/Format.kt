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

package io.github.kukrejakushagra.storrent.util

import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import java.util.Locale
import kotlin.math.floor
import kotlin.math.roundToLong

// Text rules of sTorrent, ported from src/gui/minimal/minimalutils.cpp so both apps use the same words.
// Everything here is pure Kotlin and has unit tests in FormatTest.

object Format {
    const val SEPARATOR = " · "

    private const val KIBI = 1024L
    private const val MEBI = KIBI * 1024
    private const val GIBI = MEBI * 1024
    private const val MAX_KNOWN_ETA = 8_640_000L
    private const val MAX_KNOWN_RATIO = 9998f

    private fun oneDecimal(value: Double): String = String.format(Locale.US, "%.1f", value)

    private fun oneDecimalShort(value: Double): String {
        val rounded = Math.round(value * 10) / 10.0
        return if (rounded == floor(rounded)) rounded.toLong().toString() else oneDecimal(rounded)
    }

    /** "5.8 GB", "702 MB", "57 MB", "1.2 MB", "10 KB". 1024-based. Never less than "1 KB". */
    fun size(bytes: Long): String {
        val size = bytes.coerceAtLeast(0)
        if (size >= GIBI) {
            return "${oneDecimal(size.toDouble() / GIBI)} GB"
        }
        if (size >= MEBI) {
            val megabytes = size.toDouble() / MEBI
            if (megabytes >= 100) {
                val rounded = megabytes.roundToLong()
                return if (rounded >= 1024) "1.0 GB" else "$rounded MB"
            }
            return "${oneDecimalShort(megabytes)} MB"
        }
        val kilobytes = (size.toDouble() / KIBI).roundToLong().coerceAtLeast(1)
        return if (kilobytes >= 1024) "1 MB" else "$kilobytes KB"
    }

    /** "3.2 MB/s", "672 KB/s", "0 KB/s". 1024-based. */
    fun speed(bytesPerSecond: Long): String {
        val speed = bytesPerSecond.coerceAtLeast(0)
        val kilobytes = (speed.toDouble() / KIBI).roundToLong()
        if ((speed >= MEBI) || (kilobytes >= 1024)) {
            return "${oneDecimal(speed.toDouble() / MEBI)} MB/s"
        }
        return "$kilobytes KB/s"
    }

    /** "16 min left", "3 h left". At least "1 min left". Empty when the time is unknown. */
    fun timeLeft(seconds: Long): String {
        if ((seconds < 0) || (seconds >= MAX_KNOWN_ETA)) {
            return ""
        }
        val minutes = (seconds.toDouble() / 60).roundToLong().coerceAtLeast(1)
        if (minutes >= 60) {
            return "${(minutes.toDouble() / 60).roundToLong()} h left"
        }
        return "$minutes min left"
    }

    /** "1.42". An unknown or endless ratio gives "∞". */
    fun ratio(ratio: Float): String {
        if ((ratio < 0) || (ratio > MAX_KNOWN_RATIO) || ratio.isNaN()) {
            return "∞"
        }
        return String.format(Locale.US, "%.2f", ratio)
    }

    /** "64%" for 0.64. Rounds down, so 100% shows only when really complete. */
    fun percent(progress: Float): String {
        val bounded = progress.toDouble().coerceIn(0.0, 1.0)
        val value = floor((bounded * 100) + 1e-6).toInt().coerceAtMost(100)
        return "$value%"
    }

    private fun waitsForConnection(state: SimpleState): Boolean =
        (state == SimpleState.Downloading) || (state == SimpleState.Seeding) || (state == SimpleState.Stalled)

    /** The second line of a row, for example "64% of 5.8 GB · 3.2 MB/s · 16 min left". */
    fun statusLine(torrent: TorrentSnapshot, offline: Boolean = false): String {
        val percent = percent(torrent.progress)
        val size = size(torrent.wantedSize)
        if (offline && waitsForConnection(torrent.state)) {
            return "Waiting for a connection · $percent of $size"
        }
        return when (torrent.state) {
            SimpleState.Downloading -> {
                val timeLeft = timeLeft(torrent.etaSeconds)
                val line = "$percent of $size · ${speed(torrent.downloadSpeed)}"
                if (timeLeft.isEmpty()) line else line + SEPARATOR + timeLeft
            }
            SimpleState.Seeding -> "Seeding, $size · ratio ${ratio(torrent.ratio)} · ${speed(torrent.uploadSpeed)} up"
            SimpleState.Stalled -> "Stalled at $percent of $size · no seeds right now"
            SimpleState.Error -> "Error: ${torrent.errorText.ifEmpty { "something went wrong" }}"
            SimpleState.Checking -> "Checking files · $percent"
            SimpleState.FetchingMetadata -> "Getting torrent details"
            SimpleState.Queued -> "Waiting for its turn · $percent of $size"
            SimpleState.Paused -> if (torrent.isFinished) "Paused, finished · $size" else "Paused at $percent of $size"
        }
    }

    /** The badge word. */
    fun stateWord(state: SimpleState): String = when (state) {
        SimpleState.Downloading -> "Downloading"
        SimpleState.Seeding -> "Seeding"
        SimpleState.Paused -> "Paused"
        SimpleState.Stalled -> "Stalled"
        SimpleState.Error -> "Error"
        SimpleState.Checking -> "Checking"
        SimpleState.FetchingMetadata -> "Getting details"
        SimpleState.Queued -> "Queued"
    }

    /** True for the states that keep running until the owner pauses them. */
    fun isRunning(state: SimpleState): Boolean = (state != SimpleState.Paused) && (state != SimpleState.Error)

    /** "5.3 MB/s down · 672 KB/s up", or "Offline". */
    fun speedLine(downloadSpeed: Long, uploadSpeed: Long, offline: Boolean = false): String =
        if (offline) "Offline" else "${speed(downloadSpeed)} down · ${speed(uploadSpeed)} up"
}
