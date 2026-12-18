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
import android.content.SharedPreferences
import io.github.kukrejakushagra.storrent.engine.EngineSettings
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

enum class ThemeChoice {
    System,
    Light,
    Dark,
    Sepia,
}

enum class WhenFinished {
    /** "Keep seeding": sTorrent keeps sharing what it downloaded. */
    KeepSeeding,

    /** "Stop sTorrent": the engine and its notification stop when nothing is downloading. */
    StopApp,
}

/** Everything the owner can choose in Settings. Defaults are the first-run values. */
data class AppSettings(
    val theme: ThemeChoice = ThemeChoice.System,
    /** Absolute path. Empty means the default folder (see system/Storage.kt). */
    val downloadDir: String = "",
    val wifiOnly: Boolean = true,
    /** "Show the Add torrent screen". Off: links and .torrent files are added at once, with all files, to downloadDir. */
    val showAddScreen: Boolean = true,
    val maxConnections: Int = 500,
    val maxConnectionsPerTorrent: Int = 100,
    val whenFinished: WhenFinished = WhenFinished.KeepSeeding,
    /** True once the first-run screen was completed. */
    val firstRunDone: Boolean = false,
    /** "Default trackers": added to every new torrent that is not private. */
    val useDefaultTrackers: Boolean = true,
    /** One tracker address per line. */
    val defaultTrackers: String = DefaultTrackers.TEXT,
) {
    /** The default tracker addresses, without empty lines and repeats. */
    val defaultTrackerList: List<String>
        get() = DefaultTrackers.parse(defaultTrackers)

    val engineSettings: EngineSettings
        get() = EngineSettings(
            maxConnections = maxConnections,
            maxConnectionsPerTorrent = maxConnectionsPerTorrent,
            defaultTrackers = if (useDefaultTrackers) defaultTrackerList else emptyList(),
        )
}

/** The default trackers of a new installation: large public trackers that have worked for years. */
object DefaultTrackers {
    val LIST = listOf(
        "udp://tracker.opentrackr.org:1337/announce",
        "udp://open.demonii.com:1337/announce",
        "udp://open.stealth.si:80/announce",
        "udp://tracker.torrent.eu.org:451/announce",
        "udp://exodus.desync.com:6969/announce",
        "udp://explodie.org:6969/announce",
        "udp://tracker.theoks.net:6969/announce",
        "udp://tracker.qu.ax:6969/announce",
        "udp://opentracker.io:6969/announce",
        "udp://tracker.tiny-vps.com:6969/announce",
        "udp://tracker.dler.org:6969/announce",
        "http://tracker.opentrackr.org:1337/announce",
    )

    val TEXT = LIST.joinToString("\n")

    fun parse(text: String): List<String> = text.lines().map { it.trim() }.filter { it.isNotEmpty() }.distinct()
}

/** Keeps AppSettings in SharedPreferences and publishes them as a StateFlow. */
class SettingsStore(private val prefs: SharedPreferences) {
    constructor(context: Context) : this(context.getSharedPreferences("settings", Context.MODE_PRIVATE))

    private val state = MutableStateFlow(read())
    val settings: StateFlow<AppSettings> = state.asStateFlow()

    fun update(change: (AppSettings) -> AppSettings) {
        val next = change(state.value)
        write(next)
        state.value = next
    }

    private fun read(): AppSettings {
        val defaults = AppSettings()
        return AppSettings(
            theme = enumValueOrDefault(prefs.getString(KEY_THEME, null), defaults.theme),
            downloadDir = prefs.getString(KEY_DOWNLOAD_DIR, defaults.downloadDir) ?: defaults.downloadDir,
            wifiOnly = prefs.getBoolean(KEY_WIFI_ONLY, defaults.wifiOnly),
            showAddScreen = prefs.getBoolean(KEY_SHOW_ADD_SCREEN, defaults.showAddScreen),
            maxConnections = prefs.getInt(KEY_MAX_CONNECTIONS, defaults.maxConnections),
            maxConnectionsPerTorrent = prefs.getInt(KEY_MAX_CONNECTIONS_PER_TORRENT, defaults.maxConnectionsPerTorrent),
            whenFinished = enumValueOrDefault(prefs.getString(KEY_WHEN_FINISHED, null), defaults.whenFinished),
            firstRunDone = prefs.getBoolean(KEY_FIRST_RUN_DONE, defaults.firstRunDone),
            useDefaultTrackers = prefs.getBoolean(KEY_USE_DEFAULT_TRACKERS, defaults.useDefaultTrackers),
            defaultTrackers = prefs.getString(KEY_DEFAULT_TRACKERS, defaults.defaultTrackers) ?: defaults.defaultTrackers,
        )
    }

    private fun write(settings: AppSettings) {
        prefs.edit()
            .putString(KEY_THEME, settings.theme.name)
            .putString(KEY_DOWNLOAD_DIR, settings.downloadDir)
            .putBoolean(KEY_WIFI_ONLY, settings.wifiOnly)
            .putBoolean(KEY_SHOW_ADD_SCREEN, settings.showAddScreen)
            .putInt(KEY_MAX_CONNECTIONS, settings.maxConnections)
            .putInt(KEY_MAX_CONNECTIONS_PER_TORRENT, settings.maxConnectionsPerTorrent)
            .putString(KEY_WHEN_FINISHED, settings.whenFinished.name)
            .putBoolean(KEY_FIRST_RUN_DONE, settings.firstRunDone)
            .putBoolean(KEY_USE_DEFAULT_TRACKERS, settings.useDefaultTrackers)
            .putString(KEY_DEFAULT_TRACKERS, settings.defaultTrackers)
            .apply()
    }

    private inline fun <reified T : Enum<T>> enumValueOrDefault(name: String?, default: T): T =
        enumValues<T>().firstOrNull { it.name == name } ?: default

    private companion object {
        const val KEY_THEME = "theme"
        const val KEY_DOWNLOAD_DIR = "downloadDir"
        const val KEY_WIFI_ONLY = "wifiOnly"
        const val KEY_SHOW_ADD_SCREEN = "showAddScreen"
        const val KEY_MAX_CONNECTIONS = "maxConnections"
        const val KEY_MAX_CONNECTIONS_PER_TORRENT = "maxConnectionsPerTorrent"
        const val KEY_WHEN_FINISHED = "whenFinished"
        const val KEY_FIRST_RUN_DONE = "firstRunDone"
        const val KEY_USE_DEFAULT_TRACKERS = "useDefaultTrackers"
        const val KEY_DEFAULT_TRACKERS = "defaultTrackers"
    }
}
