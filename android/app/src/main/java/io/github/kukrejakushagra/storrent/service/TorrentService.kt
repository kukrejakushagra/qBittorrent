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
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.os.Build
import android.os.IBinder
import android.os.PowerManager
import android.util.Log
import androidx.core.app.ServiceCompat
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.LibtorrentEngine
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.engine.Totals
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.launch

/**
 * The foreground service that keeps the engine running while a torrent downloads or seeds, with the progress
 * notification. It stops itself (after saving) when nothing runs: everything paused, finished with
 * "Stop sTorrent", or "Exit". It holds a partial wake lock only while something transfers.
 */
class TorrentService : Service() {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var wakeLock: PowerManager.WakeLock? = null
    private var isForeground = false
    private var isStopping = false

    /** False after a failure or a timeout, so the service does not start again in a loop. */
    private var mayRestart = true

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        TorrentRuntime.isServiceRunning = true
        if (!AppGraph.isInstalled) {
            stopSelf()
            return
        }
        val engine = AppGraph.engine
        goForeground(Notifications.ongoing(this, engine.torrents.value, engine.totals.value, isStarting = !engine.isStarted.value))
        // After Android restarted the service in a new process, the engine is not running yet.
        TorrentRuntime.ensureRunning(this)
        scope.launch {
            combine(engine.torrents, engine.totals, engine.isStarted) { torrents, totals, started -> Triple(torrents, totals, started) }
                .collect { (torrents, totals, started) -> onUpdate(torrents, totals, started) }
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (!isForeground && AppGraph.isInstalled) {
            val engine = AppGraph.engine
            goForeground(Notifications.ongoing(this, engine.torrents.value, engine.totals.value, isStarting = !engine.isStarted.value))
        }
        return START_STICKY
    }

    private fun goForeground(notification: Notification) {
        val type = when {
            Build.VERSION.SDK_INT >= Build.VERSION_CODES.UPSIDE_DOWN_CAKE -> ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE
            Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q -> ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC
            else -> 0
        }
        try {
            ServiceCompat.startForeground(this, Notifications.ONGOING_ID, notification, type)
            isForeground = true
        } catch (e: IllegalStateException) {
            // For example ForegroundServiceStartNotAllowedException when Android restarted the service in the background.
            Log.w(TAG, "The service could not go to the foreground", e)
            mayRestart = false
            stopSelf()
        } catch (e: SecurityException) {
            Log.w(TAG, "The service may not go to the foreground", e)
            mayRestart = false
            stopSelf()
        }
    }

    private fun onUpdate(torrents: List<TorrentSnapshot>, totals: Totals, started: Boolean) {
        if (isStopping) {
            return
        }
        if (started && torrents.none { Format.isRunning(it.state) }) {
            stopAndSave()
            return
        }
        Notifications.updateOngoing(this, Notifications.ongoing(this, torrents, totals, isStarting = !started))
        updateWakeLock(totals.networkBlock == null && torrents.any { transfers(it) })
    }

    /** True while a torrent moves data or checks files, so the phone should not sleep. */
    private fun transfers(torrent: TorrentSnapshot): Boolean = when (torrent.state) {
        SimpleState.Downloading, SimpleState.FetchingMetadata, SimpleState.Checking -> true
        SimpleState.Seeding -> torrent.uploadSpeed > 0
        SimpleState.Stalled, SimpleState.Paused, SimpleState.Error, SimpleState.Queued -> false
    }

    @SuppressLint("WakelockTimeout") // The lock has a timeout; it is renewed while something transfers.
    private fun updateWakeLock(needed: Boolean) {
        if (needed) {
            val lock = wakeLock ?: getSystemService(PowerManager::class.java)
                ?.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, "sTorrent:transfer")
                ?.apply { setReferenceCounted(false) }
                ?.also { wakeLock = it }
            lock?.acquire(WAKE_LOCK_TIMEOUT_MILLIS)
        } else {
            releaseWakeLock()
        }
    }

    private fun releaseWakeLock() {
        wakeLock?.let { lock ->
            if (lock.isHeld) {
                lock.release()
            }
        }
    }

    private fun stopAndSave() {
        if (isStopping) {
            return
        }
        isStopping = true
        releaseWakeLock()
        scope.launch {
            (AppGraph.engine as? LibtorrentEngine)?.saveChangedAndWait()
            ServiceCompat.stopForeground(this@TorrentService, ServiceCompat.STOP_FOREGROUND_REMOVE)
            stopSelf()
        }
    }

    /** Android 15 and later stop dataSync services after 6 hours. sTorrent uses specialUse there, but stops cleanly anyway. */
    override fun onTimeout(startId: Int, fgsType: Int) {
        mayRestart = false
        stopAndSave()
    }

    override fun onDestroy() {
        TorrentRuntime.isServiceRunning = false
        releaseWakeLock()
        scope.cancel()
        super.onDestroy()
        if (mayRestart) {
            TorrentRuntime.onServiceStopped(applicationContext)
        }
    }

    companion object {
        private const val TAG = "TorrentService"
        private const val WAKE_LOCK_TIMEOUT_MILLIS = 10 * 60 * 1000L

        /**
         * Starts the engine, and the service when there is something to download or seed. Safe to call often,
         * from the main thread. StorrentApp already calls it when an activity starts.
         */
        fun ensureRunning(context: Context) = TorrentRuntime.ensureRunning(context)

        /** Saves, stops the engine and the service, and removes the notification ("Exit"). */
        fun exit(context: Context) = TorrentRuntime.exit(context)

        /** Emits once each time sTorrent exits, so MainActivity can close itself. */
        val exitEvents: SharedFlow<Unit> get() = TorrentRuntime.exitEvents
    }
}
