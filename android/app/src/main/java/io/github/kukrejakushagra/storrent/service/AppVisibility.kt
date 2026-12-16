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

import android.app.Activity
import android.app.Application
import android.os.Bundle

/**
 * Counts the started activities, so sTorrent knows when it is on screen. StorrentApp registers it.
 * The first activity also starts the engine (TorrentService.ensureRunning).
 */
object AppVisibility : Application.ActivityLifecycleCallbacks {
    private var startedActivities = 0

    /** True while an activity of sTorrent is on screen. Main thread only. */
    val isVisible: Boolean get() = startedActivities > 0

    override fun onActivityCreated(activity: Activity, savedInstanceState: Bundle?) {
        TorrentService.ensureRunning(activity)
    }

    override fun onActivityStarted(activity: Activity) {
        startedActivities++
        if (startedActivities == 1) {
            TorrentRuntime.onVisibilityChanged(activity.applicationContext, visible = true)
        }
    }

    override fun onActivityStopped(activity: Activity) {
        startedActivities = (startedActivities - 1).coerceAtLeast(0)
        if (startedActivities == 0) {
            TorrentRuntime.onVisibilityChanged(activity.applicationContext, visible = false)
        }
    }

    override fun onActivityResumed(activity: Activity) = Unit

    override fun onActivityPaused(activity: Activity) = Unit

    override fun onActivitySaveInstanceState(activity: Activity, outState: Bundle) = Unit

    override fun onActivityDestroyed(activity: Activity) = Unit
}
