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

import android.content.Context
import io.github.kukrejakushagra.storrent.engine.Engine

/**
 * The few app-wide objects. StorrentApp fills them at start; tests fill them with fakes
 * (see AppGraph.install) before they start an activity or a composable.
 */
object AppGraph {
    @Volatile
    private var engineInstance: Engine? = null

    @Volatile
    private var settingsInstance: SettingsStore? = null

    val engine: Engine
        get() = checkNotNull(engineInstance) { "AppGraph.engine is not installed" }

    val settings: SettingsStore
        get() = checkNotNull(settingsInstance) { "AppGraph.settings is not installed" }

    val isInstalled: Boolean
        get() = (engineInstance != null) && (settingsInstance != null)

    fun install(engine: Engine, settings: SettingsStore) {
        engineInstance = engine
        settingsInstance = settings
    }

    /** Installs the real objects unless a test installed others first. */
    fun installDefaults(context: Context, createEngine: (Context) -> Engine) {
        if (isInstalled) {
            return
        }
        install(createEngine(context.applicationContext), SettingsStore(context.applicationContext))
    }
}
