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

package io.github.kukrejakushagra.storrent.ui

import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import io.github.kukrejakushagra.storrent.engine.AddResult
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.ui.add.AddSheetState
import io.github.kukrejakushagra.storrent.ui.common.SpeedRange
import io.github.kukrejakushagra.storrent.ui.common.ToastState
import io.github.kukrejakushagra.storrent.ui.details.DetailsTab
import io.github.kukrejakushagra.storrent.ui.details.FilesMemory
import io.github.kukrejakushagra.storrent.ui.main.MainListState
import io.github.kukrejakushagra.storrent.ui.share.ShareStart
import io.github.kukrejakushagra.storrent.util.Format
import java.io.File
import java.time.ZoneId

// The state of the whole user interface: which screen shows, the open details, the Add sheet and the dialogs.
// MainActivity keeps one AppState in a ViewModel, so it survives a rotation. Tests create their own.

/** What the screens need from Android that a test can replace: system pickers, files, the clock. */
interface AppPlatform {
    /** Opens the system picker for one or more .torrent files. The result goes to AppState.onTorrentFilesPicked. */
    fun pickTorrentFiles()

    /** Opens the system picker for a file or a folder to share. The result opens the Share screen. */
    fun pickShareItem(isFolder: Boolean)

    /** Opens the system folder picker for the Add sheet's "Change". The result goes to AppState.onSaveFolderPicked. */
    fun pickSaveFolder()

    fun downloadDir(settingsPath: String): File

    fun freeSpace(dir: File): Long

    /** Starts the foreground service when there is something to download or seed. */
    fun ensureServiceRunning()

    /** "Exit": stops everything and closes the app. */
    fun exitApp()

    fun openFolder(dir: File): Boolean

    fun openFile(file: File): Boolean

    fun shareText(text: String, title: String)

    fun copyToClipboard(label: String, text: String)

    /** Milliseconds since the epoch. */
    fun now(): Long

    val is24HourClock: Boolean

    val zone: ZoneId
}

val LocalPlatform = staticCompositionLocalOf<AppPlatform> { error("LocalPlatform is not provided") }

/** The full-screen places. The Add sheet, the details on phones and the dialogs show on top of them. */
sealed interface Screen {
    data object Main : Screen

    data object Settings : Screen

    data object About : Screen

    data class Share(val start: ShareStart) : Screen
}

/** "Add trackers" for some torrents (`ids`) or for every torrent. */
data class TrackersRequest(val ids: List<String>, val torrentName: String, val toAllTorrents: Boolean)

@Stable
class AppState {
    val toast = ToastState()
    val list = MainListState()

    /** The open folders and saved selections of the Files tab, per torrent. */
    val files = FilesMemory()

    var stack by mutableStateOf(listOf<Screen>(Screen.Main))
        private set

    /** The torrent whose details show: a full screen on phones, the right pane on wide screens. */
    var detailsId by mutableStateOf<String?>(null)
        private set

    /** The open tab of the details. It stays when another torrent opens, as on the desktop. */
    var detailsTab by mutableStateOf(DetailsTab.Overview)

    /** The time span of the speed graph in the details: "Last minute", "Last hour" or "Since added". */
    var speedRange by mutableStateOf(SpeedRange.LastMinute)

    var addSheet by mutableStateOf<AddSheetState?>(null)
        private set

    /** The torrents the Remove dialog asks about, or null when it is closed. */
    var removeIds by mutableStateOf<List<String>?>(null)

    var trackersRequest by mutableStateOf<TrackersRequest?>(null)

    val screen: Screen
        get() = stack.last()

    fun navigate(screen: Screen) {
        stack = stack + screen
    }

    /** True when the back button has something to close; otherwise Android handles it. */
    val canGoBack: Boolean
        get() = (addSheet != null) || (stack.size > 1) || (detailsId != null) || list.isSelecting || list.query.isNotEmpty()

    /** Goes one step back. False when there is nothing to go back to (the app may close). */
    fun back(): Boolean {
        when {
            addSheet != null -> addSheet = null
            stack.size > 1 -> stack = stack.dropLast(1)
            detailsId != null -> detailsId = null
            list.selection.isNotEmpty() -> list.clearSelection()
            list.query.isNotEmpty() -> list.query = ""
            else -> return false
        }
        return true
    }

    fun openDetails(id: String) {
        stack = listOf(Screen.Main)
        addSheet = null
        detailsId = id
    }

    /** A tap on a card: opens its details, or closes them when they already show (the desktop behaviour). */
    fun toggleDetails(id: String) {
        detailsId = if (detailsId == id) null else id
    }

    fun closeDetails() {
        detailsId = null
    }

    fun openAdd(link: String = "", file: TorrentSource.TorrentFile? = null, problem: String? = null) {
        stack = listOf(Screen.Main)
        addSheet = AddSheetState(initialLink = link, initialFile = file, initialProblem = problem)
    }

    fun openAdd(source: TorrentSource) {
        when (source) {
            is TorrentSource.Magnet -> openAdd(link = source.uri)
            is TorrentSource.TorrentFile -> openAdd(file = source)
        }
    }

    fun closeAdd() {
        addSheet = null
    }

    /** A folder picked for the Add sheet. Null when Android gave a folder sTorrent cannot write to. */
    fun onSaveFolderPicked(dir: File?) {
        if (dir == null) {
            toast.show("sTorrent cannot save to this folder", "Choose a folder in the phone storage, for example in Download.")
            return
        }
        addSheet?.saveDir = dir
    }

    /**
     * .torrent files picked in the system picker. One file opens the Add sheet with it; several are added at once
     * with the default folder and all their files.
     */
    suspend fun onTorrentFilesPicked(files: List<TorrentSource.TorrentFile>, engine: Engine, platform: AppPlatform, settingsPath: String) {
        when (files.size) {
            0 -> return
            1 -> {
                val sheet = addSheet
                if (sheet != null) {
                    sheet.chooseFile(files.first())
                } else {
                    openAdd(file = files.first())
                }
            }
            else -> {
                closeAdd()
                addAll(files, engine, platform, settingsPath)
            }
        }
    }

    /**
     * Adds the source of `sheet` at once, with all files, to `dir`: "Show the Add torrent screen" is off, or the
     * owner chose "Add now". Closes the sheet when it worked; otherwise the sheet shows the problem.
     */
    suspend fun addRightAway(sheet: AddSheetState, source: TorrentSource, dir: File, engine: Engine, platform: AppPlatform) {
        sheet.isAdding = true
        when (val result = engine.add(source, dir, null)) {
            is AddResult.Added -> {
                toast.show(Format.addedRightAwayTitle(result.name), Format.addedRightAwayText(source is TorrentSource.Magnet, dir.absolutePath))
                platform.ensureServiceRunning()
                if (addSheet === sheet) {
                    closeAdd()
                }
            }
            is AddResult.AlreadyAdded -> {
                toast.show(Format.ALREADY_ADDED_TITLE, result.name)
                if (addSheet === sheet) {
                    closeAdd()
                }
            }
            is AddResult.Failed -> {
                sheet.problem = result.message
                sheet.rightAwayFailed = true
            }
        }
        sheet.isAdding = false
    }

    private suspend fun addAll(files: List<TorrentSource.TorrentFile>, engine: Engine, platform: AppPlatform, settingsPath: String) {
        val dir = platform.downloadDir(settingsPath)
        var added = 0
        var firstProblem: String? = null
        var failed = 0
        files.forEach { file ->
            when (val result = engine.add(file, dir, null)) {
                is AddResult.Added, is AddResult.AlreadyAdded -> added += 1
                is AddResult.Failed -> {
                    failed += 1
                    if (firstProblem == null) {
                        firstProblem = result.message
                    }
                }
            }
        }
        if (added > 0) {
            platform.ensureServiceRunning()
        }
        val problem = firstProblem
        if (problem == null) {
            toast.show(Format.addedToastTitle(added), Format.addedToastText(dir.absolutePath))
        } else {
            toast.show(Format.someNotAddedTitle(failed, files.size), Format.someNotAddedText(problem, added))
        }
    }
}
