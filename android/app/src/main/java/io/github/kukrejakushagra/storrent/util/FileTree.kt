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

package io.github.kukrejakushagra.storrent.util

import io.github.kukrejakushagra.storrent.engine.FilePriority

// The folder view of the files of a torrent: the tree built from the file paths and the rules of its
// check boxes, priorities and saved selection. Plain Kotlin without UI, with unit tests in FileTreeTest.

/** The state of a check box: on, off, or on for only some of the files in a folder. */
enum class Tick {
    On,
    Off,
    Some,
}

/** One folder. `files` are positions in the list given to FileTree.build, sorted by name. */
class FolderNode(
    val name: String,
    /** The path from the root of the tree with '/' separators, "" for the root itself. */
    val path: String,
    val folders: List<FolderNode>,
    val files: List<Int>,
) {
    /** The positions of every file in this folder and in its folders. */
    val allFiles: List<Int> by lazy { files + folders.flatMap { it.allFiles } }

    /** The number of folders inside, at every depth. */
    val folderCount: Int by lazy { folders.size + folders.sumOf { it.folderCount } }

    /** The folder at `path` under this one, or null when there is none. "" is this folder. */
    fun find(path: String): FolderNode? {
        if (path.isEmpty()) {
            return this
        }
        var node = this
        for (part in path.split('/')) {
            node = node.folders.firstOrNull { it.name == part } ?: return null
        }
        return node
    }
}

/** One visible row of the tree view. */
sealed interface TreeRow {
    val depth: Int

    data class Folder(val node: FolderNode, override val depth: Int, val isOpen: Boolean) : TreeRow

    data class File(val position: Int, override val depth: Int) : TreeRow
}

/** What the folder rules need to know of one file. */
data class FileFacts(val size: Long, val progress: Float, val priority: FilePriority) {
    val isWanted: Boolean
        get() = priority != FilePriority.Skip
}

/** The line of a folder row: "5 files · 402 MB · 33%". `progress` is of the wanted files only. */
data class FolderSummary(val fileCount: Int, val size: Long, val tick: Tick, val progress: Float, val status: String)

/** The tree of the files of a torrent. */
class FileTree private constructor(
    val root: FolderNode,
    /** The path of each file from the root of the tree. */
    val paths: List<String>,
) {
    val hasFolders: Boolean
        get() = root.folders.isNotEmpty()

    /** The name of a file without its folders. */
    fun name(position: Int): String = paths[position].substringAfterLast('/')

    /** The rows the tree view shows. A folder shows its content only when `isOpen` says it is open. */
    fun visibleRows(isOpen: (FolderNode, Int) -> Boolean): List<TreeRow> {
        val rows = ArrayList<TreeRow>()
        fun addRows(node: FolderNode, depth: Int) {
            for (folder in node.folders) {
                val open = isOpen(folder, depth)
                rows += TreeRow.Folder(folder, depth, open)
                if (open) {
                    addRows(folder, depth + 1)
                }
            }
            node.files.forEach { rows += TreeRow.File(it, depth) }
        }
        addRows(root, 0)
        return rows
    }

    companion object {
        private val byName: Comparator<String> = String.CASE_INSENSITIVE_ORDER.thenBy { it }

        /** Folders at the top start open; deeper folders start closed. */
        fun startsOpen(depth: Int): Boolean = depth == 0

        /**
         * Builds the tree from paths with '/' separators. When every path starts with the folder `rootName`
         * (the torrent's own top folder), that folder is the root and is not a row.
         */
        fun build(paths: List<String>, rootName: String? = null): FileTree {
            val clean = paths.map { it.replace('\\', '/').trim('/') }
            val prefix = rootName?.let { "$it/" }
            val stripped = if ((prefix != null) && clean.isNotEmpty() && clean.all { it.startsWith(prefix) && (it.length > prefix.length) }) {
                clean.map { it.removePrefix(prefix) }
            } else {
                clean
            }
            return FileTree(buildFolder("", "", stripped.withIndex().map { it.index to it.value }), stripped)
        }

        /** `entries` are (position, path inside this folder). */
        private fun buildFolder(name: String, path: String, entries: List<Pair<Int, String>>): FolderNode {
            val files = ArrayList<Pair<Int, String>>()
            val groups = LinkedHashMap<String, MutableList<Pair<Int, String>>>()
            for ((position, rest) in entries) {
                val slash = rest.indexOf('/')
                if (slash < 0) {
                    files += position to rest
                } else {
                    groups.getOrPut(rest.substring(0, slash)) { mutableListOf() } += position to rest.substring(slash + 1)
                }
            }
            val folders = groups.keys.sortedWith(byName).map { folderName ->
                buildFolder(folderName, if (path.isEmpty()) folderName else "$path/$folderName", groups.getValue(folderName))
            }
            return FolderNode(name, path, folders, files.sortedWith(compareBy(byName) { it.second }).map { it.first })
        }
    }
}

/** The rules of the check boxes, the priorities and the saved selection. Lists are by file position. */
object FileSelection {
    /** On when all `positions` are wanted, Off when none is, Some otherwise. */
    fun tick(priorities: List<FilePriority>, positions: List<Int>): Tick {
        val wanted = positions.count { priorities[it] != FilePriority.Skip }
        return when (wanted) {
            positions.size -> if (positions.isEmpty()) Tick.Off else Tick.On
            0 -> Tick.Off
            else -> Tick.Some
        }
    }

    /** The priority the wanted files among `positions` share: Normal when none is wanted, null when they differ. */
    fun commonPriority(priorities: List<FilePriority>, positions: List<Int>): FilePriority? {
        val used = positions.map { priorities[it] }.filter { it != FilePriority.Skip }.toSet()
        return when (used.size) {
            0 -> FilePriority.Normal
            1 -> used.first()
            else -> null
        }
    }

    /** The folder line: the files, their size, the tick and "Done", "Skipped" or the percent of the wanted files. */
    fun summary(files: List<FileFacts>, positions: List<Int>): FolderSummary {
        val wanted = positions.filter { files[it].isWanted }
        val size = positions.sumOf { files[it].size }
        val wantedBytes = wanted.sumOf { files[it].size }
        val doneBytes = wanted.sumOf { files[it].size * files[it].progress.toDouble().coerceIn(0.0, 1.0) }
        val progress = if (wantedBytes > 0) (doneBytes / wantedBytes).toFloat() else 1f
        val status = when {
            wanted.isEmpty() -> "Skipped"
            progress >= DONE -> "Done"
            else -> Format.percent(progress)
        }
        return FolderSummary(positions.size, size, tick(files.map { it.priority }, positions), progress, status)
    }

    /** "Done" from 99.9 %, as the thin bar. */
    const val DONE = 0.999f

    /** Ticks or unticks `positions`. A ticked file gets back `remembered` (its priority before it was skipped). */
    fun setTicks(current: List<FilePriority>, positions: Collection<Int>, ticked: Boolean, remembered: (Int) -> FilePriority): List<FilePriority> =
        current.mapIndexed { position, priority ->
            when {
                position !in positions -> priority
                !ticked -> FilePriority.Skip
                priority != FilePriority.Skip -> priority
                else -> remembered(position).takeIf { it != FilePriority.Skip } ?: FilePriority.Normal
            }
        }

    /** The check box of a folder: when all its files are ticked it unticks them, otherwise (some or none) it ticks them all. */
    fun toggleFolder(current: List<FilePriority>, positions: List<Int>, remembered: (Int) -> FilePriority): List<FilePriority> =
        setTicks(current, positions, tick(current, positions) != Tick.On, remembered)

    /** A priority from the folder menu: for the ticked files among `positions` only. */
    fun setFolderPriority(current: List<FilePriority>, positions: Collection<Int>, priority: FilePriority): List<FilePriority> =
        current.mapIndexed { position, old -> if ((position in positions) && (old != FilePriority.Skip)) priority else old }

    /** A priority from the file menu. It also ticks the file. */
    fun setFilePriority(current: List<FilePriority>, position: Int, priority: FilePriority): List<FilePriority> =
        current.mapIndexed { index, old -> if (index == position) priority else old }

    /** What "Select all" or "Select none" did. `saved` is the selection to keep, null to keep the one kept before. */
    data class SelectAllResult(val priorities: List<FilePriority>, val saved: List<FilePriority>?, val toast: String?)

    /**
     * "Select none" when every file is ticked, otherwise "Select all". When only some files were ticked, that
     * selection is saved, so "Restore my N" can bring it back.
     */
    fun selectAllOrNone(current: List<FilePriority>, remembered: (Int) -> FilePriority): SelectAllResult {
        val wanted = current.count { it != FilePriority.Skip }
        val all = current.isNotEmpty() && (wanted == current.size)
        val some = (wanted > 0) && !all
        val next = setTicks(current, current.indices.toList(), !all, remembered)
        val toast = when {
            all -> Format.NONE_SELECTED_TOAST
            some -> Format.allSelectedToast(current.size)
            else -> null
        }
        return SelectAllResult(next, if (some) current else null, toast)
    }

    /** The number for "Restore my N": shown while the saved selection has other ticks than now. Null hides it. */
    fun restoreCount(saved: List<FilePriority>?, current: List<FilePriority>): Int? {
        if ((saved == null) || (saved.size != current.size)) {
            return null
        }
        val differs = saved.indices.any { (saved[it] != FilePriority.Skip) != (current[it] != FilePriority.Skip) }
        return if (differs) saved.count { it != FilePriority.Skip } else null
    }

    /** Brings back the ticks of the saved selection. Files ticked in both keep their priority of now. */
    fun restore(current: List<FilePriority>, saved: List<FilePriority>): List<FilePriority> =
        current.mapIndexed { position, priority ->
            val wanted = saved.getOrElse(position) { priority }
            when {
                wanted == FilePriority.Skip -> FilePriority.Skip
                priority != FilePriority.Skip -> priority
                else -> wanted
            }
        }

    /** The changes from `before` to `after`, by position. */
    fun changes(before: List<FilePriority>, after: List<FilePriority>): Map<Int, FilePriority> =
        after.withIndex().filter { (position, priority) -> before.getOrNull(position) != priority }.associate { it.index to it.value }
}

/** How the files show: one folder at a time (phones), a tree (wide screens), or a plain list (no folders). */
enum class FilesView {
    OneFolder,
    Tree,
    Flat,
}
