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

import androidx.activity.compose.BackHandler
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.PlainTooltip
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TooltipAnchorPosition
import androidx.compose.material3.TooltipBox
import androidx.compose.material3.TooltipDefaults
import androidx.compose.material3.rememberTooltipState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.SpanStyle
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.withStyle
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.FileSnapshot
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.common.FileListRow
import io.github.kukrejakushagra.storrent.ui.common.FolderBreadcrumb
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.RowTrailing
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenu
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuDivider
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuHeading
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuItem
import io.github.kukrejakushagra.storrent.ui.common.progressTone
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.FileFacts
import io.github.kukrejakushagra.storrent.util.FileSelection
import io.github.kukrejakushagra.storrent.util.FileTree
import io.github.kukrejakushagra.storrent.util.FilesView
import io.github.kukrejakushagra.storrent.util.FolderNode
import io.github.kukrejakushagra.storrent.util.Format
import io.github.kukrejakushagra.storrent.util.Tick
import io.github.kukrejakushagra.storrent.util.TreeRow
import java.io.File

// The Files tab: the files of the torrent in folders. Phones show one folder at a time with a breadcrumb,
// wide screens a tree. Tapping a file opens its menu (priority, skip, open); touching and holding a folder
// opens the menu of the folder. "Select all" or "Select none" keeps the selection before it, for "Restore my N".

/** The menu that is open: of a file (by position) or of a folder (from its row, or from the ⋮ of the breadcrumb). */
private sealed interface FilesMenu {
    data class OfFile(val position: Int) : FilesMenu

    data class OfFolder(val path: String, val fromBreadcrumb: Boolean) : FilesMenu
}

private val PRIORITIES = listOf(FilePriority.Normal, FilePriority.High, FilePriority.First)

/** `treeView` true shows the tree (tablets and the pane of wide screens), false one folder at a time (phones). */
@Composable
fun FilesTab(details: TorrentDetails, actions: TorrentActions, state: AppState, treeView: Boolean, isCurrent: Boolean = true) {
    val engine = AppGraph.engine
    val torrent = details.torrent
    val torrentId = torrent.id
    val files = details.files
    val memory = remember(state, torrentId) { state.files.of(torrentId) }
    memory.files = files
    LaunchedEffect(memory, files) { memory.onReported(files) }

    val priorities = files.map { memory.pending[it.index] ?: it.priority }
    val facts = files.mapIndexed { position, file -> FileFacts(file.size, file.progress, priorities[position]) }
    val paths = files.map { it.path }
    // The engine gives paths without the torrent's own top folder already, so nothing more is taken off here.
    val tree = remember(paths) { FileTree.build(paths) }
    val view = when {
        !tree.hasFolders -> FilesView.Flat
        treeView -> FilesView.Tree
        else -> FilesView.OneFolder
    }
    val tone = progressTone(torrent.state)
    val toast = state.toast
    var menu by remember(torrentId) { mutableStateOf<FilesMenu?>(null) }

    fun apply(after: List<FilePriority>) = memory.apply(engine, torrentId, after)

    fun applyWithUndo(after: List<FilePriority>, message: String) {
        val before = memory.priorities()
        apply(after)
        toast.showWithAction(message, "Undo") { memory.apply(engine, torrentId, before) }
    }

    fun selectAllOrNone() {
        val result = FileSelection.selectAllOrNone(memory.priorities(), memory::remembered)
        result.saved?.let { memory.saved = it }
        val message = result.toast
        if (message == null) apply(result.priorities) else applyWithUndo(result.priorities, message)
    }

    fun restore() {
        val saved = memory.saved ?: return
        applyWithUndo(FileSelection.restore(memory.priorities(), saved), Format.restoredToast(saved.count { it != FilePriority.Skip }))
    }

    /** The folder on the device, from the path of a file in it. */
    fun folderOnDevice(node: FolderNode): File {
        val first = node.allFiles.firstOrNull() ?: return File(torrent.savePath)
        val absolute = files[first].absolutePath.replace('\\', '/')
        val relative = tree.paths[first]
        return if (absolute.endsWith(relative)) File(absolute.removeSuffix(relative) + node.path) else File(absolute).parentFile ?: File(torrent.savePath)
    }

    @Composable
    fun FolderMenuFor(node: FolderNode, fromBreadcrumb: Boolean) {
        val positions = node.allFiles
        val selected = positions.count { priorities[it] != FilePriority.Skip }
        FolderMenu(
            expanded = menu == FilesMenu.OfFolder(node.path, fromBreadcrumb),
            onDismiss = { menu = null },
            name = node.name,
            total = positions.size,
            selected = selected,
            common = FileSelection.commonPriority(priorities, positions),
            onPriority = { priority ->
                apply(FileSelection.setFolderPriority(memory.priorities(), positions, priority))
                toast.show(Format.folderPriorityToast(priority, selected))
            },
            onToggle = { apply(FileSelection.setTicks(memory.priorities(), positions, selected < positions.size, memory::remembered)) },
            onShow = { actions.openFolder(folderOnDevice(node)) },
        )
    }

    @Composable
    fun FolderItem(node: FolderNode, depth: Int, trailing: RowTrailing, onClick: () -> Unit, onClickLabel: String) {
        val summary = FileSelection.summary(facts, node.allFiles)
        FileListRow(
            name = node.name,
            kind = null,
            tick = summary.tick,
            onTick = { apply(FileSelection.toggleFolder(memory.priorities(), node.allFiles, memory::remembered)) },
            line = Format.fileCount(summary.fileCount) + Format.SEPARATOR + Format.size(summary.size),
            status = summary.status,
            badge = FileSelection.commonPriority(priorities, node.allFiles),
            progress = summary.progress,
            tone = tone,
            trailing = trailing,
            depth = depth,
            highlighted = menu == FilesMenu.OfFolder(node.path, false),
            onClick = onClick,
            onClickLabel = onClickLabel,
            onLongClick = { menu = FilesMenu.OfFolder(node.path, false) },
            onLongClickLabel = "Folder menu",
            modifier = Modifier.testTag("folder:${node.path}"),
            menu = { FolderMenuFor(node, fromBreadcrumb = false) },
        )
    }

    @Composable
    fun FileItem(position: Int, depth: Int) {
        val file = files[position]
        val priority = priorities[position]
        val skipped = priority == FilePriority.Skip
        FileListRow(
            name = if (view == FilesView.Flat) file.path else tree.name(position),
            kind = Format.fileKind(file.path),
            tick = if (skipped) Tick.Off else Tick.On,
            onTick = { apply(FileSelection.setTicks(memory.priorities(), listOf(position), skipped, memory::remembered)) },
            line = Format.size(file.size),
            status = Format.fileStatus(file.progress, skipped),
            badge = if (skipped) FilePriority.Normal else priority,
            progress = file.progress,
            tone = tone,
            depth = depth,
            highlighted = menu == FilesMenu.OfFile(position),
            onClick = { menu = FilesMenu.OfFile(position) },
            onClickLabel = "Priority and more",
            modifier = Modifier.testTag("file:${file.path}"),
            menu = {
                FileMenu(
                    expanded = menu == FilesMenu.OfFile(position),
                    onDismiss = { menu = null },
                    file = file,
                    priority = priority,
                    onPriority = { apply(FileSelection.setFilePriority(memory.priorities(), position, it)) },
                    onToggle = { apply(FileSelection.setTicks(memory.priorities(), listOf(position), skipped, memory::remembered)) },
                    onOpen = { actions.openFile(File(file.absolutePath)) },
                    onShow = { File(file.absolutePath).let { actions.openFolder(it.parentFile ?: it) } },
                )
            },
        )
    }

    // On phones the Back button goes up one folder; at the top it closes the details as before.
    val shownFolder = if (view == FilesView.OneFolder) (tree.root.find(memory.folder) ?: tree.root) else tree.root
    // Only the tab on screen takes Back: the pager can keep the Files page ready while another tab shows.
    BackHandler(enabled = isCurrent && shownFolder.path.isNotEmpty()) {
        menu = null
        memory.folder = shownFolder.path.substringBeforeLast('/', "")
    }

    LazyColumn(
        modifier = Modifier.fillMaxSize().testTag("files:list"),
        contentPadding = tabPadding,
        verticalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        if (files.isEmpty()) {
            item(key = "none") { Note("The file list shows when sTorrent has the torrent details. This needs at least one peer.") }
            return@LazyColumn
        }
        val selected = priorities.count { it != FilePriority.Skip }
        val restoreCount = FileSelection.restoreCount(memory.saved, priorities)
        item(key = "header") {
            FilesHeader(
                text = Format.filesHeader(
                    files.size,
                    tree.root.folderCount,
                    selected,
                    files.indices.filter { priorities[it] != FilePriority.Skip }.sumOf { files[it].size },
                ),
                allSelected = selected == files.size,
                restoreCount = restoreCount,
                onSelectAll = { selectAllOrNone() },
                onRestore = { restore() },
            )
        }
        if (selected == 0) {
            item(key = "notice") { NoFilesNotice(Format.noFilesSelectedNotice(restoreCount)) }
        }
        when (view) {
            FilesView.OneFolder -> {
                val folder = shownFolder
                item(key = "breadcrumb") {
                    FolderBreadcrumb(
                        rootName = torrent.name,
                        path = folder.path,
                        onOpen = { memory.folder = it },
                        modifier = Modifier.padding(bottom = Spacing.xs),
                        more = if (folder.path.isEmpty()) {
                            null
                        } else {
                            {
                                Box {
                                    RoundIconButton(StorrentIcons.More, "More for this folder", onClick = { menu = FilesMenu.OfFolder(folder.path, true) })
                                    FolderMenuFor(folder, fromBreadcrumb = true)
                                }
                            }
                        },
                    )
                }
                items(folder.folders, key = { "d:" + it.path }) { node ->
                    FolderItem(node, depth = 0, trailing = RowTrailing.Open, onClick = { memory.folder = node.path }, onClickLabel = "Open folder")
                }
                items(folder.files, key = { "f:$it" }) { FileItem(it, depth = 0) }
            }
            FilesView.Tree -> {
                val rows = tree.visibleRows { node, depth -> memory.open[node.path] ?: FileTree.startsOpen(depth) }
                items(rows, key = { row -> if (row is TreeRow.Folder) "d:" + row.node.path else "f:" + (row as TreeRow.File).position }) { row ->
                    when (row) {
                        is TreeRow.Folder -> FolderItem(
                            row.node,
                            depth = row.depth,
                            trailing = if (row.isOpen) RowTrailing.Expanded else RowTrailing.Closed,
                            onClick = { memory.open[row.node.path] = !row.isOpen },
                            onClickLabel = if (row.isOpen) "Hide what is in it" else "Show what is in it",
                        )
                        is TreeRow.File -> FileItem(row.position, row.depth)
                    }
                }
            }
            FilesView.Flat -> items(files.indices.toList(), key = { "f:$it" }) { FileItem(it, depth = 0) }
        }
        item(key = "help") { Note(Format.filesHelp(view), Modifier.padding(top = Spacing.md)) }
    }
}

/** "13 files in 5 folders · all selected, 1.2 GB", then "Restore my N" and "Select all" or "Select none". */
@Composable
private fun FilesHeader(text: String, allSelected: Boolean, restoreCount: Int?, onSelectAll: () -> Unit, onRestore: () -> Unit) {
    Row(Modifier.fillMaxWidth().padding(bottom = Spacing.xs), verticalAlignment = Alignment.CenterVertically) {
        Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, modifier = Modifier.weight(1f))
        if (restoreCount != null) {
            RestoreButton(restoreCount, onRestore)
        }
        LinkButton(if (allSelected) "Select none" else "Select all", onSelectAll)
    }
}

@Composable
private fun LinkButton(text: String, onClick: () -> Unit, modifier: Modifier = Modifier) {
    TextButton(onClick = onClick, modifier = modifier.heightIn(min = 40.dp)) {
        Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.brand, maxLines = 1)
    }
}

/** "Restore my N", with a tooltip (touch and hold) that says what it does. */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun RestoreButton(count: Int, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    val tip = Format.restoreSelectionTip(count)
    TooltipBox(
        positionProvider = TooltipDefaults.rememberTooltipPositionProvider(TooltipAnchorPosition.Above),
        tooltip = {
            PlainTooltip(containerColor = colors.primary, contentColor = colors.primaryForeground) {
                Text(tip, style = StorrentTheme.type.small)
            }
        },
        state = rememberTooltipState(),
    ) {
        LinkButton(
            Format.restoreSelectionText(count),
            onClick,
            Modifier.semantics { contentDescription = "${Format.restoreSelectionText(count)}. $tip" },
        )
    }
}

@Composable
private fun NoFilesNotice(text: String) {
    val shape = RoundedCornerShape(12.dp)
    Text(
        text,
        style = StorrentTheme.type.small,
        color = StorrentTheme.colors.foreground,
        modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = Spacing.sm)
            .border(1.dp, StorrentTheme.colors.border, shape)
            .padding(horizontal = Spacing.md, vertical = Spacing.sm),
    )
}

/** The menu of a file: its path, the three priorities, skip or download, open, and show in Files. */
@Composable
private fun FileMenu(
    expanded: Boolean,
    onDismiss: () -> Unit,
    file: FileSnapshot,
    priority: FilePriority,
    onPriority: (FilePriority) -> Unit,
    onToggle: () -> Unit,
    onOpen: () -> Unit,
    onShow: () -> Unit,
) {
    val skipped = priority == FilePriority.Skip
    val done = !skipped && (file.progress >= 1f)
    StorrentMenu(expanded = expanded, onDismissRequest = onDismiss) {
        MenuTitle(Format.friendlyPath(file.absolutePath))
        StorrentMenuDivider()
        PRIORITIES.forEach { choice ->
            StorrentMenuItem(
                Format.priorityMenuText(choice),
                onClick = {
                    onDismiss()
                    onPriority(choice)
                },
                checked = priority == choice,
                checkAtStart = true,
            )
        }
        StorrentMenuDivider()
        StorrentMenuItem(
            if (skipped) "Download this file" else "Skip this file",
            onClick = {
                onDismiss()
                onToggle()
            },
            icon = if (skipped) StorrentIcons.Download else StorrentIcons.Minus,
        )
        StorrentMenuItem(
            if (done) "Open file" else "Open file (when done)",
            onClick = {
                onDismiss()
                onOpen()
            },
            enabled = done,
            icon = StorrentIcons.File,
        )
        StorrentMenuItem(
            "Show in Files",
            onClick = {
                onDismiss()
                onShow()
            },
            icon = StorrentIcons.Folder,
        )
    }
}

/** The menu of a folder. The priorities apply to its ticked files and show only when some are ticked. */
@Composable
private fun FolderMenu(
    expanded: Boolean,
    onDismiss: () -> Unit,
    name: String,
    total: Int,
    selected: Int,
    common: FilePriority?,
    onPriority: (FilePriority) -> Unit,
    onToggle: () -> Unit,
    onShow: () -> Unit,
) {
    StorrentMenu(expanded = expanded, onDismissRequest = onDismiss) {
        MenuTitle(name + Format.SEPARATOR + Format.fileCount(total), boldPart = name)
        StorrentMenuDivider()
        StorrentMenuHeading(Format.folderMenuLine(selected, total))
        if (selected > 0) {
            PRIORITIES.forEach { choice ->
                StorrentMenuItem(
                    Format.priorityMenuText(choice),
                    onClick = {
                        onDismiss()
                        onPriority(choice)
                    },
                    checked = common == choice,
                    checkAtStart = true,
                )
            }
        }
        StorrentMenuDivider()
        StorrentMenuItem(
            if (selected == total) "Skip this folder" else "Download all in this folder",
            onClick = {
                onDismiss()
                onToggle()
            },
            icon = if (selected == total) StorrentIcons.Minus else StorrentIcons.Download,
        )
        StorrentMenuItem(
            "Show in Files",
            onClick = {
                onDismiss()
                onShow()
            },
            icon = StorrentIcons.Folder,
        )
    }
}

/** The muted first line of a menu, for example the path of the file. `boldPart` (at its start) shows in the text colour. */
@Composable
private fun MenuTitle(text: String, boldPart: String? = null) {
    val colors = StorrentTheme.colors
    val styled = buildAnnotatedString {
        if ((boldPart != null) && text.startsWith(boldPart)) {
            withStyle(SpanStyle(fontWeight = FontWeight.SemiBold, color = colors.foreground)) { append(boldPart) }
            append(text.removePrefix(boldPart))
        } else {
            append(text)
        }
    }
    Text(
        styled,
        style = StorrentTheme.type.small,
        color = colors.mutedForeground,
        modifier = Modifier
            .widthIn(max = 260.dp)
            .padding(horizontal = Spacing.lg, vertical = Spacing.sm),
    )
}
