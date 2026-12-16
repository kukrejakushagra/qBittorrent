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

import android.content.Context
import android.content.Intent
import android.util.Log
import androidx.core.content.ContextCompat
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.WhenFinished
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.EngineEvent
import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.engine.LibtorrentEngine
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.distinctUntilChanged
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

/**
 * Starts and stops the engine, the network monitor and the foreground service, and turns engine events into
 * notifications. Main thread only. It does nothing for FakeEngine, so tests and screenshots stay as they are.
 */
internal object TorrentRuntime {
    private const val TAG = "TorrentRuntime"

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var jobs = emptyList<Job>()
    private var monitor: NetworkMonitor? = null
    private var isActive = false
    private var lastDownloading = 0
    private var stopWhenHidden = false

    /** True between TorrentService.onCreate and onDestroy. */
    var isServiceRunning = false

    private val exits = MutableSharedFlow<Unit>(extraBufferCapacity = 1)
    val exitEvents: SharedFlow<Unit> = exits.asSharedFlow()

    private fun realEngine(): Engine? {
        if (!AppGraph.isInstalled) {
            return null
        }
        return AppGraph.engine.takeUnless { it is FakeEngine }
    }

    fun ensureRunning(context: Context) {
        val app = context.applicationContext
        val engine = realEngine() ?: return
        if (!isActive) {
            activate(app, engine)
        }
        startServiceIfNeeded(app, engine.torrents.value)
    }

    private fun activate(app: Context, engine: Engine) {
        isActive = true
        val settings = AppGraph.settings
        engine.applySettings(settings.settings.value.engineSettings)
        monitor = NetworkMonitor(app, engine, settings).also { it.start() }
        jobs = listOf(
            scope.launch {
                try {
                    engine.start()
                } catch (e: LinkageError) {
                    Log.e(TAG, "The engine library could not be loaded", e)
                }
            },
            scope.launch {
                settings.settings.map { it.engineSettings }.distinctUntilChanged().collect { engine.applySettings(it) }
            },
            scope.launch {
                engine.torrents.collect { onTorrents(app, engine, it) }
            },
            scope.launch {
                engine.events.collect { event ->
                    when (event) {
                        is EngineEvent.TorrentFinished -> Notifications.showFinished(app, event.id, event.name)
                        is EngineEvent.Problem -> if (!AppVisibility.isVisible) Notifications.showProblem(app, event.title, event.text)
                    }
                }
            },
        )
    }

    private fun isDownloading(state: SimpleState): Boolean = when (state) {
        SimpleState.Downloading, SimpleState.Stalled, SimpleState.FetchingMetadata, SimpleState.Checking, SimpleState.Queued -> true
        SimpleState.Seeding, SimpleState.Paused, SimpleState.Error -> false
    }

    private fun onTorrents(app: Context, engine: Engine, torrents: List<TorrentSnapshot>) {
        if (!engine.isStarted.value) {
            return
        }
        startServiceIfNeeded(app, torrents)
        // "When downloads finish: Stop sTorrent". It stops once the owner leaves the app, not while they look at it.
        val downloading = torrents.count { isDownloading(it.state) }
        val stopApp = AppGraph.settings.settings.value.whenFinished == WhenFinished.StopApp
        if (stopApp && (lastDownloading > 0) && (downloading == 0) && torrents.any { it.isFinished }) {
            stopWhenHidden = true
        }
        if ((downloading > 0) || !stopApp) {
            stopWhenHidden = false
        }
        lastDownloading = downloading
        if (stopWhenHidden && !AppVisibility.isVisible) {
            exit(app)
        }
    }

    private fun startServiceIfNeeded(app: Context, torrents: List<TorrentSnapshot>) {
        if (isServiceRunning || torrents.none { Format.isRunning(it.state) }) {
            return
        }
        try {
            ContextCompat.startForegroundService(app, Intent(app, TorrentService::class.java))
        } catch (e: IllegalStateException) {
            // Android does not allow it from the background. The service starts when the app opens.
            Log.w(TAG, "The service could not start now", e)
        } catch (e: SecurityException) {
            Log.w(TAG, "The service may not start", e)
        }
    }

    /** A torrent may have been resumed while the service was stopping: start it again then. */
    fun onServiceStopped(app: Context) {
        val engine = realEngine() ?: return
        if (isActive && engine.isStarted.value) {
            startServiceIfNeeded(app, engine.torrents.value)
        }
    }

    fun onVisibilityChanged(app: Context, visible: Boolean) {
        val engine = realEngine() ?: return
        if (visible) {
            ensureRunning(app)
            return
        }
        (engine as? LibtorrentEngine)?.saveChanged()
        if (stopWhenHidden) {
            exit(app)
        }
    }

    fun exit(context: Context) {
        val app = context.applicationContext
        val engine = realEngine() ?: return
        stopWhenHidden = false
        lastDownloading = 0
        isActive = false
        jobs.forEach { it.cancel() }
        jobs = emptyList()
        monitor?.stop()
        monitor = null
        app.stopService(Intent(app, TorrentService::class.java))
        Notifications.cancelOngoing(app)
        exits.tryEmit(Unit)
        scope.launch {
            withContext(NonCancellable) { engine.stop() }
        }
    }
}
