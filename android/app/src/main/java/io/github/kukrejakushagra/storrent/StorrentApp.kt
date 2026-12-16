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

package io.github.kukrejakushagra.storrent

import android.app.Application
import io.github.kukrejakushagra.storrent.engine.EngineFactory
import io.github.kukrejakushagra.storrent.service.AppVisibility
import io.github.kukrejakushagra.storrent.service.Notifications

class StorrentApp : Application() {
    override fun onCreate() {
        super.onCreate()
        AppGraph.installDefaults(this, EngineFactory::create)
        Notifications.createChannels(this)
        // Starts the engine when the first activity opens, and saves when the app goes to the background.
        registerActivityLifecycleCallbacks(AppVisibility)
    }
}
