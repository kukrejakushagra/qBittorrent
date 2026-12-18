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

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.paneTitle
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.AddResult
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.InspectResult
import io.github.kukrejakushagra.storrent.engine.TorrentMetadata
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.isTablet
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.FileListRow
import io.github.kukrejakushagra.storrent.ui.common.FolderBreadcrumb
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.CheckboxRow
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.PillTextField
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.RowTrailing
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.FileSelection
import io.github.kukrejakushagra.storrent.util.FileTree
import io.github.kukrejakushagra.storrent.util.FilesView
import io.github.kukrejakushagra.storrent.util.FolderNode
import io.github.kukrejakushagra.storrent.util.Format
import io.github.kukrejakushagra.storrent.util.Tick
import io.github.kukrejakushagra.storrent.util.TreeRow
import kotlinx.coroutines.launch

// The Add torrent sheet (spec 3.3, desktop 7.9): a magnet link or a .torrent file, the folder,
// the files to download and one confirm button.

/** `wide` is true when the details show as a pane; the new torrent then opens in it. */
@Composable
fun AddSheet(sheet: AddSheetState, state: AppState, wide: Boolean, modifier: Modifier = Modifier) {
    val engine = AppGraph.engine
    val platform = LocalPlatform.current
    val settings by AppGraph.settings.settings.collectAsState()
    val scope = rememberCoroutineScope()
    val colors = StorrentTheme.colors

    val source = sheet.source
    LaunchedEffect(sheet, source) {
        if (source == null) {
            sheet.onInspected(InspectState.Idle)
            return@LaunchedEffect
        }
        // "Add right away next time" is on: a new link or file is added at once, without waiting for its file list.
        val store = AppGraph.settings
        if (!store.settings.value.showAddScreen && (sheet.problem == null)) {
            val folder = sheet.saveDir ?: platform.downloadDir(store.settings.value.downloadDir)
            state.addRightAway(sheet, source, folder, engine, platform)
            return@LaunchedEffect
        }
        sheet.onInspected(InspectState.Loading)
        val result = when (val inspected = engine.inspect(source)) {
            is InspectResult.Ready -> InspectState.Ready(inspected.metadata)
            is InspectResult.AlreadyAdded -> InspectState.AlreadyAdded(inspected.id, inspected.name)
            is InspectResult.Failed -> InspectState.Failed(inspected.message)
        }
        sheet.onInspected(result)
    }

    val dir = sheet.saveDir ?: platform.downloadDir(settings.downloadDir)
    val freeBytes = remember(dir) { platform.freeSpace(dir) }
    val inspect = sheet.inspect
    val button = sheet.confirmButton()
    val tablet = isTablet()

    fun confirm() {
        val current = sheet.source ?: return
        scope.launch {
            sheet.isAdding = true
            val wanted = if (button.allFiles) null else sheet.wanted
            when (val result = engine.add(current, dir, wanted)) {
                is AddResult.Added -> {
                    state.toast.show(Format.addedToastTitle(1), Format.addedToastText(dir.absolutePath))
                    platform.ensureServiceRunning()
                    if (wide) state.openDetails(result.id) else state.closeAdd()
                }
                is AddResult.AlreadyAdded -> sheet.inspect = InspectState.AlreadyAdded(result.id, result.name)
                is AddResult.Failed -> sheet.problem = result.message
            }
            sheet.isAdding = false
        }
    }

    Surface(
        modifier = modifier.semantics { paneTitle = "Add torrent" },
        shape = RoundedCornerShape(topStart = Radius.pane, topEnd = Radius.pane),
        color = colors.background,
        shadowElevation = 12.dp,
    ) {
        Column(Modifier.fillMaxSize()) {
            Row(
                Modifier.padding(start = Spacing.xl, end = Spacing.sm, top = Spacing.lg),
                verticalAlignment = Alignment.Top,
            ) {
                Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
                    Text("Add torrent", style = StorrentTheme.type.heading, color = colors.foreground, modifier = Modifier.semantics { heading() })
                    Text("Paste a magnet link or choose .torrent files.", style = StorrentTheme.type.body, color = colors.mutedForeground)
                }
                RoundIconButton(StorrentIcons.Close, "Close", onClick = { state.closeAdd() })
            }
            LazyColumn(
                modifier = Modifier.weight(1f).fillMaxWidth().testTag("add:list"),
                contentPadding = PaddingValues(horizontal = Spacing.xl, vertical = Spacing.lg),
                // Small gaps between the file rows; the other parts add the rest of their gap on top.
                verticalArrangement = Arrangement.spacedBy(ROW_GAP),
            ) {
                item(key = "source") { SourcePart(sheet, onChooseFiles = { platform.pickTorrentFiles() }) }
                if (inspect is InspectState.AlreadyAdded) {
                    item(key = "already") {
                        Banner(
                            modifier = Modifier.padding(top = PART_GAP),
                            title = "You already have this torrent",
                            text = "Nothing was added twice.",
                            tone = BannerTone.Info,
                        ) {
                            PillButton("Show it", onClick = { state.openDetails(inspect.id) }, style = PillStyle.Outline, small = true)
                        }
                    }
                }
                if (source != null && inspect !is InspectState.AlreadyAdded) {
                    item(key = "folder") {
                        SaveToPart(path = dir.absolutePath, freeBytes = freeBytes, onChange = { platform.pickSaveFolder() }, modifier = Modifier.padding(top = PART_GAP))
                    }
                    if (inspect is InspectState.Ready) {
                        val needed = sheet.selectedBytes(inspect.metadata)
                        if ((freeBytes > 0) && (needed > freeBytes)) {
                            item(key = "space") {
                                Banner(
                                    modifier = Modifier.padding(top = PART_GAP),
                                    title = "Not enough space",
                                    text = Format.notEnoughSpaceText(needed, freeBytes),
                                    tone = BannerTone.Warning,
                                )
                            }
                        }
                    }
                    when (inspect) {
                        InspectState.Loading -> item(key = "loading") {
                            LoadingFileList(isMagnet = source is TorrentSource.Magnet, modifier = Modifier.padding(top = PART_GAP))
                        }
                        is InspectState.Ready -> {
                            item(key = "filesHeader") {
                                FilesHeader(
                                    name = inspect.metadata.name,
                                    allSelected = sheet.wanted.all { it },
                                    onSelectAll = { sheet.selectAll(it) },
                                )
                            }
                            addFileItems(sheet, inspect.metadata, treeView = tablet)
                        }
                        else -> Unit
                    }
                }
                if ((source != null) && (inspect !is InspectState.AlreadyAdded)) {
                    val isPrivate = (inspect as? InspectState.Ready)?.metadata?.isPrivate == true
                    val trackers = if (settings.useDefaultTrackers) settings.defaultTrackerList.size else 0
                    val note = Format.addSheetTrackersNote(trackers, isPrivate)
                    if (note.isNotEmpty()) {
                        item(key = "trackers") {
                            Text(
                                note,
                                style = StorrentTheme.type.small,
                                color = colors.mutedForeground,
                                modifier = Modifier.padding(top = PART_GAP).testTag("add:trackers"),
                            )
                        }
                    }
                }
                item(key = "skip") {
                    CheckboxRow(
                        checked = !settings.showAddScreen,
                        onCheckedChange = { skip -> AppGraph.settings.update { it.copy(showAddScreen = !skip) } },
                        label = "Add right away next time",
                        tip = "Skip this screen: links and files are added with all files, to " +
                            "${Format.friendlyPath(platform.downloadDir(settings.downloadDir).absolutePath)}. You can change this in Settings.",
                        modifier = Modifier.padding(top = PART_GAP).testTag("add:skip"),
                    )
                }
            }
            HorizontalDivider(color = colors.border)
            PillButton(
                text = button.text,
                onClick = { confirm() },
                enabled = button.enabled,
                style = PillStyle.Brand,
                icon = StorrentIcons.Download,
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = Spacing.xl, vertical = Spacing.md),
            )
        }
    }
}

@Composable
private fun SourcePart(sheet: AddSheetState, onChooseFiles: () -> Unit) {
    val colors = StorrentTheme.colors
    val inspect = sheet.inspect
    val error = sheet.problem ?: sheet.linkError ?: (inspect as? InspectState.Failed)?.message
    Column(verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
        PillTextField(
            value = sheet.link,
            onValueChange = { sheet.changeLink(it) },
            label = "Paste a magnet link",
            leadingIcon = StorrentIcons.Link,
            onClear = { sheet.changeLink("") },
            isError = sheet.linkError != null,
            keyboardType = KeyboardType.Uri,
        )
        if (error != null) {
            Text(error, style = StorrentTheme.type.small, color = colors.destructiveText, modifier = Modifier.padding(horizontal = Spacing.lg))
        }
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(Spacing.md)) {
            PillButton("Choose .torrent files", onClick = onChooseFiles, style = PillStyle.Outline, icon = StorrentIcons.File)
            val file = sheet.file
            if (file != null) {
                Text(file.fileName, style = StorrentTheme.type.small, color = colors.mutedForeground, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
        }
    }
}

/** "Getting the file list from peers…" with a spinner, in a soft box. A magnet link can be added meanwhile. */
@Composable
private fun LoadingFileList(isMagnet: Boolean, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    Row(
        modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(Radius.row))
            .background(colors.brandSoft)
            .padding(Spacing.md),
        verticalAlignment = Alignment.Top,
        horizontalArrangement = Arrangement.spacedBy(Spacing.md),
    ) {
        CircularProgressIndicator(color = colors.brand, trackColor = Color.Transparent, strokeWidth = 2.dp, modifier = Modifier.padding(top = 2.dp).size(18.dp))
        Column(Modifier.weight(1f)) {
            Text(
                if (isMagnet) "Getting the file list from peers\u2026" else "Reading the file list\u2026",
                style = StorrentTheme.type.bodyMedium,
                color = colors.foreground,
            )
            if (isMagnet) {
                Text(
                    "You can add it now. It starts by itself, with all files, when the list arrives.",
                    style = StorrentTheme.type.small,
                    color = colors.mutedForeground,
                )
            }
        }
    }
}

@Composable
private fun SaveToPart(path: String, freeBytes: Long, onChange: () -> Unit, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    Column(modifier, verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
        Text("Save to", style = StorrentTheme.type.small, color = colors.mutedForeground)
        Row(
            Modifier
                .fillMaxWidth()
                .border(1.dp, colors.border, RoundedCornerShape(Radius.row))
                .padding(start = Spacing.md, end = Spacing.sm, top = Spacing.sm, bottom = Spacing.sm),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Icon(StorrentIcons.Folder, contentDescription = null, tint = colors.mutedForeground, modifier = Modifier.size(18.dp))
            Column(Modifier.weight(1f).padding(horizontal = Spacing.md)) {
                Text(Format.friendlyPath(path), style = StorrentTheme.type.body, color = colors.foreground, maxLines = 2, overflow = TextOverflow.Ellipsis)
                if (freeBytes > 0) {
                    Text(Format.freeSpaceText(freeBytes), style = StorrentTheme.type.small.tabular(), color = colors.mutedForeground)
                }
            }
            PillButton("Change", onClick = onChange, style = PillStyle.Outline, small = true)
        }
    }
}

@Composable
private fun FilesHeader(name: String, allSelected: Boolean, onSelectAll: (Boolean) -> Unit) {
    val colors = StorrentTheme.colors
    Column(Modifier.padding(top = PART_GAP + Spacing.sm)) {
        Text(name, style = StorrentTheme.type.bodyMedium, color = colors.foreground)
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text("Files in this torrent", style = StorrentTheme.type.small, color = colors.mutedForeground, modifier = Modifier.weight(1f))
            PillButton(
                if (allSelected) "Select none" else "Select all",
                onClick = { onSelectAll(!allSelected) },
                style = PillStyle.Ghost,
                small = true,
            )
        }
    }
}

private val ROW_GAP = 2.dp
private val PART_GAP = Spacing.md - ROW_GAP

/**
 * The files of the new torrent in the folder view: one folder at a time on phones, a tree on tablets.
 * Only check boxes: no menus and no progress.
 */
private fun LazyListScope.addFileItems(sheet: AddSheetState, metadata: TorrentMetadata, treeView: Boolean) {
    // The paths come without the torrent's own top folder already.
    val tree = FileTree.build(metadata.files.map { it.path })
    val wanted = sheet.wanted
    val priorities = metadata.files.indices.map { if (wanted.getOrElse(it) { true }) FilePriority.Normal else FilePriority.Skip }
    val view = when {
        !tree.hasFolders -> FilesView.Flat
        treeView -> FilesView.Tree
        else -> FilesView.OneFolder
    }

    fun folderItem(scope: LazyListScope, node: FolderNode, depth: Int, trailing: RowTrailing, onClick: () -> Unit, onClickLabel: String) {
        scope.item(key = "d:" + node.path) {
            FileListRow(
                name = node.name,
                kind = null,
                tick = FileSelection.tick(priorities, node.allFiles),
                onTick = { sheet.toggleFolder(node.allFiles) },
                line = Format.fileCount(node.allFiles.size) + Format.SEPARATOR + Format.size(node.allFiles.sumOf { metadata.files[it].size }),
                trailing = trailing,
                depth = depth,
                onClick = onClick,
                onClickLabel = onClickLabel,
                modifier = Modifier.testTag("folder:${node.path}"),
            )
        }
    }

    fun fileItem(scope: LazyListScope, position: Int, depth: Int) {
        scope.item(key = "f:$position") {
            val file = metadata.files[position]
            val checked = wanted.getOrElse(position) { true }
            FileListRow(
                name = if (view == FilesView.Flat) file.path else tree.name(position),
                kind = Format.fileKind(file.path),
                tick = if (checked) Tick.On else Tick.Off,
                onTick = { sheet.setWanted(position, !checked) },
                line = Format.size(file.size),
                depth = depth,
                onClick = { sheet.setWanted(position, !checked) },
                onClickLabel = if (checked) "Skip" else "Download",
                modifier = Modifier.testTag("file:${file.path}"),
            )
        }
    }

    when (view) {
        FilesView.OneFolder -> {
            val folder = tree.root.find(sheet.folder) ?: tree.root
            item(key = "breadcrumb") {
                FolderBreadcrumb(rootName = metadata.name, path = folder.path, onOpen = { sheet.folder = it }, modifier = Modifier.padding(top = PART_GAP))
            }
            folder.folders.forEach { node ->
                folderItem(this, node, 0, RowTrailing.Open, onClick = { sheet.folder = node.path }, onClickLabel = "Open folder")
            }
            folder.files.forEach { fileItem(this, it, 0) }
        }
        FilesView.Tree -> tree.visibleRows { node, depth -> sheet.open[node.path] ?: FileTree.startsOpen(depth) }.forEach { row ->
            when (row) {
                is TreeRow.Folder -> folderItem(
                    this,
                    row.node,
                    row.depth,
                    if (row.isOpen) RowTrailing.Expanded else RowTrailing.Closed,
                    onClick = { sheet.open[row.node.path] = !row.isOpen },
                    onClickLabel = if (row.isOpen) "Hide what is in it" else "Show what is in it",
                )
                is TreeRow.File -> fileItem(this, row.position, row.depth)
            }
        }
        FilesView.Flat -> metadata.files.indices.forEach { fileItem(this, it, 0) }
    }
}
