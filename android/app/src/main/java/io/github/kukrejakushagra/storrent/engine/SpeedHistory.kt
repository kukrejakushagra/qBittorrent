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

import java.io.ByteArrayInputStream
import java.io.ByteArrayOutputStream
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.IOException

// The speed history of the torrents, with less detail over time (the same as the desktop):
// one sample per second for the last minute, one average per minute for the last hour and one average per hour
// since the torrent was added. It is kept next to the resume data ("<id>.speed"), a few KB per torrent.

/**
 * The speed history of one torrent. `add` gets one sample about every second; time is wall-clock time, so the time
 * while sTorrent did not run counts as zero speed. Not thread-safe: the engine uses it on its own thread.
 */
class TorrentSpeedHistory {
    private class Point(val time: Long, val down: Long, val up: Long)

    /** The second of the first sample ever, or -1. */
    private var firstSecond = -1L

    /** The samples of the last minute, oldest first; `time` is the second. */
    private val seconds = ArrayDeque<Point>()

    /** The minute being filled, or -1; the sums and the number of its samples. */
    private var minute = -1L
    private var minuteDown = 0L
    private var minuteUp = 0L
    private var minuteCount = 0L

    /** The averages of the last complete minutes, oldest first; `time` is the minute. */
    private val minutes = ArrayDeque<Point>()

    /** The hour being filled, or -1, with the sums of the averages of its complete minutes. */
    private var hour = -1L
    private var hourDown = 0L
    private var hourUp = 0L

    /**
     * The complete hours since the first sample. Point i covers `span` hours from hour firstHour + i * span and keeps
     * the sum of their hourly averages. When there are too many points, two neighbours become one and `span` doubles.
     */
    private var span = 1L
    private val hourDowns = ArrayList<Long>()
    private val hourUps = ArrayList<Long>()

    private val firstHour: Long
        get() = if (firstSecond < 0) -1 else firstSecond / SECONDS_PER_HOUR

    val isEmpty: Boolean
        get() = firstSecond < 0

    fun add(sample: SpeedSample, nowMillis: Long) {
        val second = nowMillis / 1000
        advanceTo(second)
        if (firstSecond < 0) {
            firstSecond = second
        }
        val down = sample.downloadSpeed.coerceAtLeast(0)
        val up = sample.uploadSpeed.coerceAtLeast(0)
        if (minute < 0) {
            minute = second / 60
            minuteDown = 0
            minuteUp = 0
            minuteCount = 0
        }
        minuteDown += down
        minuteUp += up
        minuteCount += 1
        seconds.addLast(Point(second, down, up))
        trimSeconds(second)
    }

    /** The three graphs at `nowMillis`. */
    fun graphs(nowMillis: Long): SpeedGraphs {
        val second = nowMillis / 1000
        advanceTo(second)
        trimSeconds(second)
        if (firstSecond < 0) {
            return SpeedGraphs()
        }
        val lastMinute = seconds.map { SpeedSample(it.down, it.up) }
        val nowMinute = second / 60
        val lastHour = minuteSeries((firstSecond / 60).coerceAtLeast(nowMinute - 59), nowMinute)
        val nowHour = second / SECONDS_PER_HOUR
        val sinceAdded = if (nowHour == firstHour) minuteSeries(firstSecond / 60, nowMinute) else hourSeries(nowMinute)
        return SpeedGraphs(lastMinute, lastHour, sinceAdded, firstSecond * 1000)
    }

    /** Closes the minute and the hour that are over at `second`. */
    private fun advanceTo(second: Long) {
        val nowMinute = second / 60
        if ((minute >= 0) && (nowMinute != minute)) {
            closeMinute()
        }
        val nowHour = nowMinute / 60
        if ((hour >= 0) && (nowHour != hour)) {
            closeHour()
        }
    }

    private fun closeMinute() {
        val count = minuteCount.coerceAtLeast(1)
        val average = Point(minute, minuteDown / count, minuteUp / count)
        val minuteHour = minute / 60
        if ((hour >= 0) && (hour != minuteHour)) {
            closeHour()
        }
        if (hour < 0) {
            hour = minuteHour
            hourDown = 0
            hourUp = 0
        }
        hourDown += average.down
        hourUp += average.up
        minutes.addLast(average)
        while ((minutes.size > 60) || ((minutes.isNotEmpty()) && (minutes.first().time <= minute - 60))) {
            minutes.removeFirst()
        }
        minute = -1
    }

    private fun closeHour() {
        val slot = (hour - firstHour) / span
        if (slot >= 0) {
            while (hourDowns.size <= slot) {
                hourDowns.add(0)
                hourUps.add(0)
            }
            hourDowns[slot.toInt()] += hourDown / 60
            hourUps[slot.toInt()] += hourUp / 60
            while (hourDowns.size > MAX_HOUR_POINTS) {
                mergePairs()
            }
        }
        hour = -1
    }

    private fun mergePairs() {
        fun merged(values: List<Long>) = values.chunked(2).map { it.sum() }
        val downs = merged(hourDowns)
        val ups = merged(hourUps)
        hourDowns.clear()
        hourDowns.addAll(downs)
        hourUps.clear()
        hourUps.addAll(ups)
        span *= 2
    }

    private fun trimSeconds(second: Long) {
        while ((seconds.size > 60) || ((seconds.isNotEmpty()) && (seconds.first().time <= second - 60))) {
            seconds.removeFirst()
        }
    }

    /** One average per minute from `from` to `to`; minutes without samples are zero. */
    private fun minuteSeries(from: Long, to: Long): List<SpeedSample> {
        val byMinute = minutes.associateBy { it.time }
        return (from..to).map { m ->
            when {
                (m == minute) && (minuteCount > 0) -> SpeedSample(minuteDown / minuteCount, minuteUp / minuteCount)
                else -> byMinute[m]?.let { SpeedSample(it.down, it.up) } ?: SpeedSample(0, 0)
            }
        }
    }

    /** One average per hour (or per `span` hours) since the first sample; the last point is the time so far. */
    private fun hourSeries(nowMinute: Long): List<SpeedSample> {
        val nowHour = nowMinute / 60
        val first = firstHour
        val lastSlot = (nowHour - first) / span
        // The hour so far: its complete minutes and the minute being filled, as a part of an hour.
        var partDown = if (hour == nowHour) hourDown else 0L
        var partUp = if (hour == nowHour) hourUp else 0L
        if ((minute >= 0) && (minute / 60 == nowHour) && (minuteCount > 0)) {
            partDown += minuteDown / minuteCount
            partUp += minuteUp / minuteCount
        }
        val minutesSoFar = nowMinute - nowHour * 60 + 1
        return (0..lastSlot).map { slot ->
            val down = hourDowns.getOrElse(slot.toInt()) { 0 }
            val up = hourUps.getOrElse(slot.toInt()) { 0 }
            if (slot < lastSlot) {
                SpeedSample(down / span, up / span)
            } else {
                // Hours are weighted by sixtieths, so the part of the current hour counts as much as it lasted.
                val completeHours = nowHour - (first + slot * span)
                val sixtieths = completeHours * 60 + minutesSoFar
                SpeedSample((down * 60 + partDown) / sixtieths, (up * 60 + partUp) / sixtieths)
            }
        }
    }

    /** The history as bytes for the file "<id>.speed". */
    fun encode(): ByteArray {
        val bytes = ByteArrayOutputStream()
        DataOutputStream(bytes).use { out ->
            out.writeInt(FORMAT)
            out.writeLong(firstSecond)
            writePoints(out, seconds)
            out.writeLong(minute)
            out.writeLong(minuteDown)
            out.writeLong(minuteUp)
            out.writeLong(minuteCount)
            writePoints(out, minutes)
            out.writeLong(hour)
            out.writeLong(hourDown)
            out.writeLong(hourUp)
            out.writeLong(span)
            out.writeInt(hourDowns.size)
            for (i in hourDowns.indices) {
                out.writeLong(hourDowns[i])
                out.writeLong(hourUps[i])
            }
        }
        return bytes.toByteArray()
    }

    private fun writePoints(out: DataOutputStream, points: Collection<Point>) {
        out.writeInt(points.size)
        for (point in points) {
            out.writeLong(point.time)
            out.writeLong(point.down)
            out.writeLong(point.up)
        }
    }

    companion object {
        private const val FORMAT = 1
        private const val SECONDS_PER_HOUR = 3600L

        /** At most this many points for "Since added": 512 hours (three weeks) at one hour each, then coarser. */
        const val MAX_HOUR_POINTS = 512

        /** Reads what encode() wrote. Null when the bytes are not a speed history. */
        fun decode(data: ByteArray): TorrentSpeedHistory? = try {
            DataInputStream(ByteArrayInputStream(data)).use { input -> read(input) }
        } catch (_: IOException) {
            null
        } catch (_: IllegalArgumentException) {
            null
        }

        private fun read(input: DataInputStream): TorrentSpeedHistory? {
            if (input.readInt() != FORMAT) {
                return null
            }
            val history = TorrentSpeedHistory()
            history.firstSecond = input.readLong()
            readPoints(input, 60).forEach { history.seconds.addLast(it) }
            history.minute = input.readLong()
            history.minuteDown = input.readLong()
            history.minuteUp = input.readLong()
            history.minuteCount = input.readLong()
            readPoints(input, 60).forEach { history.minutes.addLast(it) }
            history.hour = input.readLong()
            history.hourDown = input.readLong()
            history.hourUp = input.readLong()
            history.span = input.readLong()
            require(history.span >= 1)
            val count = input.readInt()
            require(count in 0..MAX_HOUR_POINTS)
            repeat(count) {
                history.hourDowns.add(input.readLong())
                history.hourUps.add(input.readLong())
            }
            return history
        }

        private fun readPoints(input: DataInputStream, max: Int): List<Point> {
            val count = input.readInt()
            require(count in 0..max)
            return List(count) { Point(input.readLong(), input.readLong(), input.readLong()) }
        }
    }
}

/** The speed histories of all torrents, by torrent id. */
class SpeedHistory {
    private val histories = HashMap<String, TorrentSpeedHistory>()

    fun add(id: String, sample: SpeedSample, nowMillis: Long) {
        histories.getOrPut(id) { TorrentSpeedHistory() }.add(sample, nowMillis)
    }

    fun graphsOf(id: String, nowMillis: Long): SpeedGraphs = histories[id]?.graphs(nowMillis) ?: SpeedGraphs()

    /** The history read from disk when a torrent is restored. */
    fun put(id: String, history: TorrentSpeedHistory) {
        histories[id] = history
    }

    fun encode(id: String): ByteArray? = histories[id]?.takeIf { !it.isEmpty }?.encode()

    fun clear(id: String) {
        histories.remove(id)
    }

    /** Forgets torrents that are gone. */
    fun retainOnly(ids: Set<String>) {
        histories.keys.retainAll(ids)
    }
}
