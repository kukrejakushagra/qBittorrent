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

/** The "Speed, last minute" samples of each torrent: one per second, oldest first, at most 60. */
class SpeedHistory(private val capacity: Int = 60) {
    private val samples = HashMap<String, ArrayDeque<SpeedSample>>()

    fun add(id: String, sample: SpeedSample) {
        val queue = samples.getOrPut(id) { ArrayDeque(capacity) }
        if (queue.size >= capacity) {
            queue.removeFirst()
        }
        queue.addLast(sample)
    }

    fun samplesOf(id: String): List<SpeedSample> = samples[id]?.toList().orEmpty()

    fun clear(id: String) {
        samples.remove(id)
    }

    /** Forgets torrents that are gone. */
    fun retainOnly(ids: Set<String>) {
        samples.keys.retainAll(ids)
    }
}
