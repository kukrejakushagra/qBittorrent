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

import android.annotation.SuppressLint
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Context
import android.content.Intent
import androidx.core.app.NotificationCompat
import androidx.core.app.NotificationManagerCompat
import io.github.kukrejakushagra.storrent.MainActivity
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.engine.EngineMapping
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.engine.Totals
import io.github.kukrejakushagra.storrent.util.Format

/** The notifications of sTorrent: the ongoing progress, "Download finished" and problems. */
object Notifications {
    /**
     * The extra of the intent that a "Download finished" notification opens: the id of the torrent whose
     * details MainActivity should show.
     */
    const val EXTRA_TORRENT_ID = "torrentId"

    const val CHANNEL_PROGRESS = "progress"
    const val CHANNEL_FINISHED = "finished"
    const val CHANNEL_PROBLEMS = "problems"

    const val ONGOING_ID = 1
    private const val PROBLEM_ID = 2
    private const val PROGRESS_MAX = 1000

    fun createChannels(context: Context) {
        val manager = context.getSystemService(NotificationManager::class.java) ?: return
        val progress = NotificationChannel(CHANNEL_PROGRESS, context.getString(R.string.channel_progress_name), NotificationManager.IMPORTANCE_LOW).apply {
            description = context.getString(R.string.channel_progress_description)
            setShowBadge(false)
        }
        val finished = NotificationChannel(CHANNEL_FINISHED, context.getString(R.string.channel_finished_name), NotificationManager.IMPORTANCE_DEFAULT).apply {
            description = context.getString(R.string.channel_finished_description)
            setSound(null, null)
            enableVibration(false)
        }
        val problems = NotificationChannel(CHANNEL_PROBLEMS, context.getString(R.string.channel_problems_name), NotificationManager.IMPORTANCE_DEFAULT).apply {
            description = context.getString(R.string.channel_problems_description)
            setSound(null, null)
        }
        manager.createNotificationChannels(listOf(progress, finished, problems))
    }

    /** The title of the ongoing notification, like the desktop mini view: "2 downloading · 1 seeding". */
    fun summaryTitle(torrents: List<TorrentSnapshot>): String = EngineMapping.summaryLine(torrents.map { it.state })

    /** The text of the ongoing notification: the speed line, "Offline", or "Paused: not on Wi-Fi". */
    fun summaryText(context: Context, totals: Totals): String = when (totals.networkBlock) {
        NetworkBlock.NotOnWifi -> context.getString(R.string.notification_not_on_wifi)
        NetworkBlock.Offline -> Format.speedLine(0, 0, offline = true)
        null -> Format.speedLine(totals.downloadSpeed, totals.uploadSpeed)
    }

    /** The one download whose progress the notification shows, or null when none or several download. */
    fun singleDownload(torrents: List<TorrentSnapshot>): TorrentSnapshot? =
        torrents.filter { (it.state == SimpleState.Downloading) || (it.state == SimpleState.Stalled) }.singleOrNull()

    fun openAppIntent(context: Context, torrentId: String? = null): PendingIntent {
        val intent = Intent(context, MainActivity::class.java)
            .setAction(Intent.ACTION_MAIN)
            .addCategory(Intent.CATEGORY_LAUNCHER)
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_SINGLE_TOP)
        if (torrentId != null) {
            intent.action = ACTION_SHOW_TORRENT
            intent.removeCategory(Intent.CATEGORY_LAUNCHER)
            intent.putExtra(EXTRA_TORRENT_ID, torrentId)
        }
        val requestCode = torrentId?.hashCode() ?: 0
        return PendingIntent.getActivity(context, requestCode, intent, PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
    }

    /** The action of the intent that opens the details of a torrent (with [EXTRA_TORRENT_ID]). */
    const val ACTION_SHOW_TORRENT = "io.github.kukrejakushagra.storrent.action.SHOW_TORRENT"

    private fun actionIntent(context: Context, action: String): PendingIntent {
        val intent = Intent(context, NotificationActionReceiver::class.java).setAction(action)
        return PendingIntent.getBroadcast(context, action.hashCode(), intent, PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
    }

    fun ongoing(context: Context, torrents: List<TorrentSnapshot>, totals: Totals, isStarting: Boolean): Notification {
        val running = torrents.any { Format.isRunning(it.state) }
        val builder = NotificationCompat.Builder(context, CHANNEL_PROGRESS)
            .setSmallIcon(R.drawable.ic_notification)
            .setContentTitle(if (isStarting) context.getString(R.string.notification_starting) else summaryTitle(torrents))
            .setContentText(summaryText(context, totals))
            .setContentIntent(openAppIntent(context))
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setSilent(true)
            .setShowWhen(false)
            .setCategory(NotificationCompat.CATEGORY_PROGRESS)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .setForegroundServiceBehavior(NotificationCompat.FOREGROUND_SERVICE_IMMEDIATE)
        if (running) {
            builder.addAction(0, context.getString(R.string.notification_pause_all), actionIntent(context, NotificationActionReceiver.ACTION_PAUSE_ALL))
        } else {
            builder.addAction(0, context.getString(R.string.notification_resume_all), actionIntent(context, NotificationActionReceiver.ACTION_RESUME_ALL))
        }
        builder.addAction(0, context.getString(R.string.notification_exit), actionIntent(context, NotificationActionReceiver.ACTION_EXIT))
        val single = singleDownload(torrents)
        if ((single != null) && (totals.networkBlock == null)) {
            builder.setProgress(PROGRESS_MAX, (single.progress * PROGRESS_MAX).toInt(), false)
            builder.setSubText(single.name)
        }
        return builder.build()
    }

    /** Shows the ongoing notification again with new numbers (the service shows it first). */
    @SuppressLint("MissingPermission") // Checked by canNotify().
    fun updateOngoing(context: Context, notification: Notification) {
        if (canNotify(context)) {
            NotificationManagerCompat.from(context).notify(ONGOING_ID, notification)
        }
    }

    /** "Download finished" with the torrent name. A tap opens its details. */
    @SuppressLint("MissingPermission") // Checked by canNotify().
    fun showFinished(context: Context, id: String, name: String) {
        if (!canNotify(context)) {
            return
        }
        val notification = NotificationCompat.Builder(context, CHANNEL_FINISHED)
            .setSmallIcon(R.drawable.ic_notification)
            .setContentTitle(context.getString(R.string.notification_download_finished))
            .setContentText(name)
            .setContentIntent(openAppIntent(context, id))
            .setAutoCancel(true)
            .setSilent(true)
            .setCategory(NotificationCompat.CATEGORY_STATUS)
            .build()
        NotificationManagerCompat.from(context).notify(finishedId(id), notification)
    }

    /** A problem the owner should know, for example a full phone, while sTorrent is in the background. */
    @SuppressLint("MissingPermission") // Checked by canNotify().
    fun showProblem(context: Context, title: String, text: String) {
        if (!canNotify(context)) {
            return
        }
        val notification = NotificationCompat.Builder(context, CHANNEL_PROBLEMS)
            .setSmallIcon(R.drawable.ic_notification)
            .setContentTitle(title)
            .setContentText(text)
            .setStyle(NotificationCompat.BigTextStyle().bigText(text))
            .setContentIntent(openAppIntent(context))
            .setAutoCancel(true)
            .setCategory(NotificationCompat.CATEGORY_ERROR)
            .build()
        NotificationManagerCompat.from(context).notify(PROBLEM_ID, notification)
    }

    fun cancelOngoing(context: Context) {
        NotificationManagerCompat.from(context).cancel(ONGOING_ID)
    }

    /** A stable notification id per torrent, away from the fixed ids above. */
    fun finishedId(torrentId: String): Int = (torrentId.hashCode() and 0x3fffffff) or 0x40000000

    private fun canNotify(context: Context): Boolean = try {
        NotificationManagerCompat.from(context).areNotificationsEnabled()
    } catch (_: RuntimeException) {
        false
    }
}
