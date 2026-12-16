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

import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.shape.RoundedCornerShape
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
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.paneTitle
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.AddResult
import io.github.kukrejakushagra.storrent.engine.InspectResult
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.PillTextField
import io.github.kukrejakushagra.storrent.ui.common.ProgressBar
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.StorrentCheckbox
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format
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
                modifier = Modifier.weight(1f).fillMaxWidth(),
                contentPadding = PaddingValues(horizontal = Spacing.xl, vertical = Spacing.lg),
                verticalArrangement = Arrangement.spacedBy(Spacing.md),
            ) {
                item(key = "source") { SourcePart(sheet, onChooseFiles = { platform.pickTorrentFiles() }) }
                if (inspect is InspectState.AlreadyAdded) {
                    item(key = "already") {
                        Banner(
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
                        SaveToPart(path = dir.absolutePath, freeBytes = freeBytes, onChange = { platform.pickSaveFolder() })
                    }
                    if (inspect is InspectState.Ready) {
                        val needed = sheet.selectedBytes(inspect.metadata)
                        if ((freeBytes > 0) && (needed > freeBytes)) {
                            item(key = "space") {
                                Banner(
                                    title = "Not enough space",
                                    text = Format.notEnoughSpaceText(needed, freeBytes),
                                    tone = BannerTone.Warning,
                                )
                            }
                        }
                    }
                    when (inspect) {
                        InspectState.Loading -> item(key = "loading") {
                            Column(verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                                Text("Getting the file list", style = StorrentTheme.type.body, color = colors.foreground)
                                ProgressBar(progress = null, tone = ProgressTone.Brand, height = 4.dp)
                            }
                        }
                        is InspectState.Ready -> {
                            item(key = "filesHeader") {
                                FilesHeader(
                                    name = inspect.metadata.name,
                                    allSelected = sheet.wanted.all { it },
                                    onSelectAll = { sheet.selectAll(it) },
                                )
                            }
                            itemsIndexed(inspect.metadata.files, key = { index, _ -> "file$index" }) { index, file ->
                                AddFileRow(
                                    path = file.path,
                                    size = file.size,
                                    checked = sheet.wanted.getOrElse(index) { true },
                                    onCheckedChange = { sheet.setWanted(index, it) },
                                )
                            }
                        }
                        else -> Unit
                    }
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

@Composable
private fun SaveToPart(path: String, freeBytes: Long, onChange: () -> Unit) {
    val colors = StorrentTheme.colors
    Column(verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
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
    Column(Modifier.padding(top = Spacing.sm)) {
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

@Composable
private fun AddFileRow(path: String, size: Long, checked: Boolean, onCheckedChange: (Boolean) -> Unit) {
    val colors = StorrentTheme.colors
    val shape = RoundedCornerShape(Radius.row)
    Row(
        Modifier
            .fillMaxWidth()
            .heightIn(min = 48.dp)
            .clip(shape)
            .border(1.dp, colors.border, shape)
            .clickable(role = Role.Checkbox) { onCheckedChange(!checked) }
            .padding(end = Spacing.md),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        StorrentCheckbox(checked = checked, onCheckedChange = null, modifier = Modifier.size(48.dp))
        Text(path, style = StorrentTheme.type.body, color = colors.foreground, modifier = Modifier.weight(1f), maxLines = 2, overflow = TextOverflow.Ellipsis)
        Text(Format.size(size), style = StorrentTheme.type.small.tabular(), color = colors.mutedForeground, modifier = Modifier.padding(start = Spacing.sm))
    }
}

