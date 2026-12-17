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

package io.github.kukrejakushagra.storrent.ui.add

import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.TorrentMetadata
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.util.FileSelection
import io.github.kukrejakushagra.storrent.util.Format
import java.io.File

/** What the Add sheet knows about its source. */
sealed interface InspectState {
    /** No source yet. */
    data object Idle : InspectState

    /** "Getting the file list". */
    data object Loading : InspectState

    data class Ready(val metadata: TorrentMetadata) : InspectState

    /** "You already have this torrent". */
    data class AlreadyAdded(val id: String, val name: String) : InspectState

    data class Failed(val message: String) : InspectState
}

/** What the confirm button of the Add sheet shows and does. */
data class ConfirmButton(val text: String, val enabled: Boolean, val allFiles: Boolean)

/** The state of one Add sheet. It lives in AppState, so a picked folder or file can reach it. */
@Stable
class AddSheetState(initialLink: String = "", initialFile: TorrentSource.TorrentFile? = null, initialProblem: String? = null) {
    /** The text of the box "Paste a magnet link". */
    var link by mutableStateOf(initialLink)
        private set

    /** A .torrent file from the picker or from another app. */
    var file by mutableStateOf(initialFile)
        private set

    /** A problem from another app or from the engine, shown under the box. */
    var problem by mutableStateOf(initialProblem)

    /** The folder chosen with "Change"; null means the download folder from Settings. */
    var saveDir by mutableStateOf<File?>(null)

    var inspect by mutableStateOf<InspectState>(InspectState.Idle)

    /** One entry per file of the metadata; true = download. */
    var wanted by mutableStateOf(emptyList<Boolean>())

    var isAdding by mutableStateOf(false)

    /**
     * True when "Show the Add torrent screen" is off but adding right away failed: the sheet then shows, with the
     * problem under the link.
     */
    var rightAwayFailed by mutableStateOf(false)

    /** The folder the one-folder view of the files shows, "" for the top. */
    var folder by mutableStateOf("")

    /** Folders of the tree view opened or closed by hand, by path. */
    val open = mutableStateMapOf<String, Boolean>()

    fun changeLink(text: String) {
        link = text
        file = null
        problem = null
    }

    fun chooseFile(torrentFile: TorrentSource.TorrentFile) {
        link = ""
        file = torrentFile
        problem = null
    }

    /** The source to add: the chosen file, or the link once it is a full magnet link. */
    val source: TorrentSource?
        get() = file ?: link.trim().takeIf { Format.isFullMagnetLink(it) }?.let { TorrentSource.Magnet(it) }

    /** The error under the box: a text that cannot become a full magnet link. */
    val linkError: String?
        get() {
            val text = link.trim()
            if (text.isEmpty() || Format.isFullMagnetLink(text)) {
                return null
            }
            // No error while the start of a link is being typed.
            if (MAGNET_START.startsWith(text.lowercase())) {
                return null
            }
            return Format.NOT_FULL_MAGNET_TEXT
        }

    fun onInspected(result: InspectState) {
        inspect = result
        if (result is InspectState.Ready) {
            wanted = List(result.metadata.files.size) { true }
            folder = ""
            open.clear()
        }
    }

    fun setWanted(index: Int, value: Boolean) {
        wanted = wanted.toMutableList().also { it[index] = value }
    }

    /** The check box of a folder: unticks its files when all are ticked, otherwise ticks them all. */
    fun toggleFolder(positions: List<Int>) {
        val priorities = wanted.map { if (it) FilePriority.Normal else FilePriority.Skip }
        wanted = FileSelection.toggleFolder(priorities, positions) { FilePriority.Normal }.map { it != FilePriority.Skip }
    }

    fun selectAll(value: Boolean) {
        wanted = List(wanted.size) { value }
    }

    val selectedCount: Int
        get() = wanted.count { it }

    fun selectedBytes(metadata: TorrentMetadata): Long =
        metadata.files.withIndex().filter { wanted.getOrElse(it.index) { true } }.sumOf { it.value.size }

    fun confirmButton(): ConfirmButton {
        val currentSource = source ?: return ConfirmButton(Format.addConfirmText(false, 0, 0), enabled = false, allFiles = false)
        val isMagnet = currentSource is TorrentSource.Magnet
        return when (val current = inspect) {
            is InspectState.Ready -> {
                val count = selectedCount
                ConfirmButton(
                    Format.addConfirmText(true, count, selectedBytes(current.metadata)),
                    enabled = Format.isAddConfirmEnabled(true, count) && !isAdding,
                    allFiles = false,
                )
            }
            // A magnet link may be added before its file list arrives; then all files are downloaded.
            InspectState.Idle, InspectState.Loading, is InspectState.Failed ->
                if (isMagnet) {
                    ConfirmButton(Format.ADD_ALL_FILES_TEXT, enabled = !isAdding, allFiles = true)
                } else {
                    ConfirmButton(Format.addConfirmText(false, 0, 0), enabled = false, allFiles = false)
                }
            is InspectState.AlreadyAdded -> ConfirmButton(Format.ADD_ALL_FILES_TEXT, enabled = false, allFiles = true)
        }
    }

    private companion object {
        const val MAGNET_START = "magnet:?xt=urn:btih:"
    }
}
