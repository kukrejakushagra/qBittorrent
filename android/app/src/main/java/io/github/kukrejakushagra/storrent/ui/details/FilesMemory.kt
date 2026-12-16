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

package io.github.kukrejakushagra.storrent.ui.details

import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.FileSnapshot
import io.github.kukrejakushagra.storrent.util.FileSelection

/** What the Files tab remembers of one torrent while the app runs. */
@Stable
class TorrentFilesMemory {
    /** The folder the one-folder view shows, "" for the top. */
    var folder by mutableStateOf("")

    /** Folders of the tree view opened or closed by hand, by path. The others use FileTree.startsOpen. */
    val open = mutableStateMapOf<String, Boolean>()

    /** The selection kept by "Select all" or "Select none", by file position. */
    var saved by mutableStateOf<List<FilePriority>?>(null)

    /** Priorities sent to the engine that it has not reported yet, by file index. */
    val pending = mutableStateMapOf<Int, FilePriority>()

    /** The priority a file had before it was unticked, by file index, so ticking it again brings it back. */
    private val beforeSkip = mutableMapOf<Int, FilePriority>()

    /** The files as the engine reported them last. */
    var files: List<FileSnapshot> = emptyList()

    /** The priorities the tab shows now, by position: what the engine reported, or what was just chosen. */
    fun priorities(): List<FilePriority> = files.map { pending[it.index] ?: it.priority }

    /** The priority to give back to the file at `position` when it is ticked again. */
    fun remembered(position: Int): FilePriority = files.getOrNull(position)?.let { beforeSkip[it.index] } ?: FilePriority.Normal

    /** Forgets the pending priorities the engine now reports. */
    fun onReported(reported: List<FileSnapshot>) {
        files = reported
        reported.forEach { file ->
            if (pending[file.index] == file.priority) {
                pending.remove(file.index)
            }
        }
    }

    /** Sends the priorities that differ from what shows now to the engine. */
    fun apply(engine: Engine, torrentId: String, after: List<FilePriority>) {
        val before = priorities()
        val changes = FileSelection.changes(before, after)
        if (changes.isEmpty()) {
            return
        }
        val byIndex = HashMap<Int, FilePriority>()
        changes.forEach { (position, priority) ->
            val file = files.getOrNull(position) ?: return@forEach
            if ((priority == FilePriority.Skip) && (before[position] != FilePriority.Skip)) {
                beforeSkip[file.index] = before[position]
            }
            byIndex[file.index] = priority
        }
        pending.putAll(byIndex)
        engine.setFilePriorities(torrentId, byIndex)
    }
}

/** The memory of the Files tab for every torrent opened since the app started. */
class FilesMemory {
    private val torrents = HashMap<String, TorrentFilesMemory>()

    fun of(torrentId: String): TorrentFilesMemory = torrents.getOrPut(torrentId) { TorrentFilesMemory() }
}
