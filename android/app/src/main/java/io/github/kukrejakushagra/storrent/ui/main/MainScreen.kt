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

package io.github.kukrejakushagra.storrent.ui.main

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.ScrollState
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Icon
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.ButtonDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.BlendMode
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.CompositingStrategy
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.role
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.Screen
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.PillTextField
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenu
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuDivider
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuHeading
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuItem
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.FilterChip
import io.github.kukrejakushagra.storrent.util.FilterGroup
import io.github.kukrejakushagra.storrent.util.Format
import io.github.kukrejakushagra.storrent.util.SortField
import io.github.kukrejakushagra.storrent.util.SortOrder

// The main screen (spec 3.1): the top bar, search, filter chips, speed and sort, the network banner and the list.

/** `wide` is true at 600 dp and more. Adding torrents and sharing files start from the floating button. */
@Composable
fun MainScreen(state: AppState, wide: Boolean, modifier: Modifier = Modifier) {
    val engine = AppGraph.engine
    val torrents by engine.torrents.collectAsState()
    val totals by engine.totals.collectAsState()
    val list = state.list
    val actions = rememberTorrentActions(state)
    val offline = totals.networkBlock != null

    LaunchedEffect(torrents) {
        list.keepOnly(torrents.mapTo(HashSet()) { it.id })
    }

    val rows = remember(torrents, list.query, list.filter, list.sortField, list.sortOrder) {
        visibleRows(torrents, list.query, list.filter, list.sortField, list.sortOrder)
    }
    val chips = remember(torrents, list.filter) { Format.filterChips(torrents.map { it.state }, list.filter) }

    Box(modifier.fillMaxSize()) {
        Column(Modifier.fillMaxSize()) {
            if (list.isSelecting) {
                SelectionBar(state, actions, wide)
            } else {
                TopBar(state)
            }
            Column(Modifier.padding(horizontal = Spacing.xl), verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                SearchBox(state)
                when (totals.networkBlock) {
                    NetworkBlock.NotOnWifi -> Banner(
                        title = "Paused: not on Wi-Fi",
                        text = "Downloads continue when you connect to Wi-Fi.",
                        tone = BannerTone.Warning,
                    ) {
                        PillButton(
                            "Use mobile data",
                            onClick = { AppGraph.settings.update { it.copy(wifiOnly = false) } },
                            style = PillStyle.Outline,
                            small = true,
                        )
                    }
                    NetworkBlock.Offline -> Banner(
                        title = "No connection",
                        text = "Downloads and uploads resume when you are back online.",
                        tone = BannerTone.Info,
                    )
                    null -> Unit
                }
            }
            if (torrents.isNotEmpty()) {
                FilterChips(chips, onSelect = { list.filter = it.group })
                SpeedAndSort(
                    speedLine = Format.speedLine(totals.downloadSpeed, totals.uploadSpeed, totals.networkBlock == NetworkBlock.Offline),
                    showSort = torrents.size >= 2,
                    list = list,
                )
            }
            Box(Modifier.weight(1f).fillMaxWidth()) {
                when {
                    torrents.isEmpty() -> NoTorrents()
                    rows.isEmpty() -> NothingMatches(onClear = { list.clearSearchAndFilter() })
                    else -> LazyColumn(
                        modifier = Modifier.fillMaxSize(),
                        state = list.scroll,
                        contentPadding = PaddingValues(start = Spacing.xl, end = Spacing.xl, top = Spacing.xs, bottom = 88.dp),
                        verticalArrangement = Arrangement.spacedBy(Spacing.sm),
                    ) {
                        items(rows, key = { it.torrent.id }) { row ->
                            val id = row.torrent.id
                            TorrentCard(
                                row = row,
                                offline = offline,
                                isOpen = wide && (state.detailsId == id),
                                isSelecting = list.isSelecting,
                                isSelected = id in list.selection,
                                actions = actions,
                                onClick = {
                                    if (list.isSelecting) list.toggleSelection(id) else state.toggleDetails(id)
                                },
                                onLongClick = { list.toggleSelection(id) },
                            )
                        }
                    }
                }
            }
        }
        AddShareButton(state, extended = torrents.isEmpty(), visible = !list.isSelecting)
    }
}

@Composable
private fun TopBar(state: AppState) {
    val engine = AppGraph.engine
    val platform = LocalPlatform.current
    var moreOpen by remember { mutableStateOf(false) }
    Row(
        Modifier
            .fillMaxWidth()
            .heightIn(min = 64.dp)
            .padding(start = Spacing.xl, end = Spacing.sm),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(Spacing.xs),
    ) {
        Text(
            "sTorrent",
            style = StorrentTheme.type.heading,
            color = StorrentTheme.colors.foreground,
            modifier = Modifier.weight(1f).semantics { heading() },
        )
        Box {
            RoundIconButton(StorrentIcons.More, "More", onClick = { moreOpen = true })
            StorrentMenu(expanded = moreOpen, onDismissRequest = { moreOpen = false }) {
                StorrentMenuItem("Settings", {
                    moreOpen = false
                    state.navigate(Screen.Settings)
                }, icon = StorrentIcons.Settings)
                StorrentMenuItem("Pause all", {
                    moreOpen = false
                    val running = engine.torrents.value.count { Format.isRunning(it.state) }
                    engine.pauseAll()
                    state.toast.show(Format.pausedToastTitle(running))
                }, icon = StorrentIcons.Pause)
                StorrentMenuItem("Resume all", {
                    moreOpen = false
                    val stopped = engine.torrents.value.count { !Format.isRunning(it.state) }
                    engine.resumeAll()
                    platform.ensureServiceRunning()
                    state.toast.show(Format.resumedToastTitle(stopped))
                }, icon = StorrentIcons.Play)
                StorrentMenuDivider()
                StorrentMenuItem("About sTorrent", {
                    moreOpen = false
                    state.navigate(Screen.About)
                }, icon = StorrentIcons.Info)
                StorrentMenuItem("Exit", {
                    moreOpen = false
                    platform.exitApp()
                }, icon = StorrentIcons.Exit)
            }
        }
    }
}

/** The top bar while torrents are selected: "3 torrents selected", Pause, Resume, Remove and a close button. */
@Composable
private fun SelectionBar(state: AppState, actions: TorrentActions, wide: Boolean) {
    val list = state.list
    val ids = list.selection.toList()
    Row(
        Modifier
            .fillMaxWidth()
            .testTag("selectionBar")
            .heightIn(min = 64.dp)
            .padding(horizontal = Spacing.sm),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(Spacing.xs),
    ) {
        RoundIconButton(StorrentIcons.Close, "Clear selection", onClick = { list.clearSelection() })
        Text(
            Format.selectionLabel(ids.size),
            style = StorrentTheme.type.title.tabular(),
            color = StorrentTheme.colors.foreground,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            modifier = Modifier.weight(1f),
        )
        if (wide) {
            PillButton("Pause", onClick = { actions.pause(ids) }, style = PillStyle.Outline, icon = StorrentIcons.Pause)
            PillButton("Resume", onClick = { actions.resume(ids) }, style = PillStyle.Outline, icon = StorrentIcons.Play)
            PillButton("Remove", onClick = { actions.remove(ids) }, style = PillStyle.Destructive, icon = StorrentIcons.Trash)
        } else {
            RoundIconButton(StorrentIcons.Pause, "Pause", onClick = { actions.pause(ids) })
            RoundIconButton(StorrentIcons.Play, "Resume", onClick = { actions.resume(ids) })
            RoundIconButton(StorrentIcons.Trash, "Remove", onClick = { actions.remove(ids) })
        }
    }
}

/** "Search or paste a magnet link". A full magnet link opens the Add sheet with it. */
@Composable
private fun SearchBox(state: AppState) {
    val list = state.list
    Column(verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
        PillTextField(
            value = list.query,
            onValueChange = { text ->
                if (Format.isFullMagnetLink(text)) {
                    list.query = ""
                    state.openAdd(link = text.trim())
                } else {
                    list.query = text
                }
            },
            label = "Search or paste a magnet link",
            leadingIcon = StorrentIcons.Search,
            onClear = { list.query = "" },
            isError = Format.isIncompleteMagnetLink(list.query),
        )
        if (Format.isIncompleteMagnetLink(list.query)) {
            Column(Modifier.padding(horizontal = Spacing.lg)) {
                Text(Format.INCOMPLETE_MAGNET_TITLE, style = StorrentTheme.type.bodyMedium, color = StorrentTheme.colors.destructiveText)
                Text(Format.INCOMPLETE_MAGNET_TEXT, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
            }
        }
    }
}

/**
 * The chips "All", "Downloading", "Seeding", "Paused", "Errors" with counts, on one line.
 * When they do not fit they scroll sideways, and a soft fade shows the side where more chips are hidden.
 */
@Composable
private fun FilterChips(chips: List<FilterChip>, onSelect: (FilterChip) -> Unit) {
    val scroll = rememberScrollState()
    Row(
        Modifier
            .fillMaxWidth()
            .edgeFade(scroll)
            .horizontalScroll(scroll)
            .padding(horizontal = Spacing.xl, vertical = Spacing.xs),
        horizontalArrangement = Arrangement.spacedBy(Spacing.sm),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        chips.forEach { chip -> FilterChipButton(chip, onClick = { onSelect(chip) }) }
    }
}

private val EDGE_FADE = 28.dp

/** Fades the content out at the left and the right edge while it can scroll that way. */
private fun Modifier.edgeFade(scroll: ScrollState): Modifier = this
    .graphicsLayer { compositingStrategy = CompositingStrategy.Offscreen }
    .drawWithContent {
        drawContent()
        val fade = EDGE_FADE.toPx().coerceAtMost(size.width / 2)
        if (scroll.canScrollBackward) {
            drawRect(
                Brush.horizontalGradient(listOf(Color.Transparent, Color.Black), startX = 0f, endX = fade),
                size = Size(fade, size.height),
                blendMode = BlendMode.DstIn,
            )
        }
        if (scroll.canScrollForward) {
            drawRect(
                Brush.horizontalGradient(listOf(Color.Black, Color.Transparent), startX = size.width - fade, endX = size.width),
                topLeft = Offset(size.width - fade, 0f),
                size = Size(fade, size.height),
                blendMode = BlendMode.DstIn,
            )
        }
    }

private fun chipIcon(group: FilterGroup): ImageVector = when (group) {
    FilterGroup.All -> StorrentIcons.ChipAll
    FilterGroup.Downloading -> StorrentIcons.ChipDownloading
    FilterGroup.Seeding -> StorrentIcons.ChipSeeding
    FilterGroup.Paused -> StorrentIcons.ChipPaused
    FilterGroup.Errors -> StorrentIcons.ChipErrors
}

@Composable
private fun FilterChipButton(chip: FilterChip, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    // The selected filter is blue, like the selected filter on the desktop.
    val fill = if (chip.selected) colors.brand else colors.background
    val ink = if (chip.selected) colors.brandForeground else colors.foreground
    Surface(
        onClick = onClick,
        shape = CircleShape,
        color = fill,
        contentColor = ink,
        border = if (chip.selected) null else BorderStroke(1.dp, colors.border),
        modifier = Modifier.semantics {
            selected = chip.selected
            role = Role.Tab
        },
    ) {
        Row(
            Modifier
                .heightIn(min = 32.dp)
                .padding(horizontal = Spacing.md),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Icon(
                chipIcon(chip.group),
                contentDescription = null,
                tint = if (chip.selected) ink else colors.mutedForeground,
                modifier = Modifier.size(15.dp),
            )
            Text(chip.label, style = StorrentTheme.type.small, color = ink, maxLines = 1)
            Text(
                chip.count.toString(),
                style = StorrentTheme.type.small.tabular(),
                color = if (chip.selected) ink.copy(alpha = 0.7f) else colors.mutedForeground,
            )
        }
    }
}

/** "↓5.3 MB/s · ↑672 KB/s" (with arrow icons) and "Sort by" with the field menu and the order button. */
@Composable
private fun SpeedAndSort(speedLine: String, showSort: Boolean, list: MainListState) {
    FlowRow(
        Modifier
            .fillMaxWidth()
            .padding(start = Spacing.xl, end = Spacing.md),
        horizontalArrangement = Arrangement.SpaceBetween,
        itemVerticalAlignment = Alignment.CenterVertically,
    ) {
        SpeedText(
            speedLine,
            style = StorrentTheme.type.small.tabular(),
            color = StorrentTheme.colors.mutedForeground,
            modifier = Modifier.padding(vertical = Spacing.sm),
        )
        if (showSort) {
            SortControls(list)
        }
    }
}

@Composable
private fun SortControls(list: MainListState) {
    var open by remember { mutableStateOf(false) }
    val colors = StorrentTheme.colors
    val buttonColors = ButtonDefaults.textButtonColors(contentColor = colors.foreground)
    val padding = PaddingValues(horizontal = Spacing.sm)
    Row(verticalAlignment = Alignment.CenterVertically) {
        Text("Sort by", style = StorrentTheme.type.small, color = colors.mutedForeground)
        Box {
            TextButton(onClick = { open = true }, colors = buttonColors, contentPadding = padding) {
                Text(Format.fieldLabel(list.sortField), style = StorrentTheme.type.small)
                Spacer(Modifier.width(2.dp))
                Icon(StorrentIcons.ChevronDown, contentDescription = null, modifier = Modifier.size(14.dp))
            }
            StorrentMenu(expanded = open, onDismissRequest = { open = false }) {
                StorrentMenuHeading("Sort by")
                Format.sortFields.forEach { field ->
                    StorrentMenuItem(Format.fieldLabel(field), {
                        open = false
                        list.sortBy(field)
                    }, checked = field == list.sortField, icon = sortFieldIcon(field))
                }
                StorrentMenuDivider()
                listOf(SortOrder.Descending, SortOrder.Ascending).forEach { order ->
                    StorrentMenuItem(
                        Format.orderButtonText(list.sortField, order),
                        {
                            open = false
                            list.sortOrder = order
                        },
                        checked = order == list.sortOrder,
                        icon = if (order == SortOrder.Descending) StorrentIcons.ArrowDown else StorrentIcons.ArrowUp,
                    )
                }
            }
        }
        TextButton(
            onClick = {
                list.sortOrder = if (list.sortOrder == SortOrder.Ascending) SortOrder.Descending else SortOrder.Ascending
            },
            colors = buttonColors,
            contentPadding = padding,
        ) {
            Icon(StorrentIcons.Sort, contentDescription = null, modifier = Modifier.size(14.dp))
            Spacer(Modifier.width(4.dp))
            Text(Format.orderButtonText(list.sortField, list.sortOrder), style = StorrentTheme.type.small)
        }
    }
}

private fun sortFieldIcon(field: SortField): ImageVector = when (field) {
    SortField.DateAdded -> StorrentIcons.Calendar
    SortField.Name -> StorrentIcons.TextType
    SortField.Size -> StorrentIcons.Disk
    SortField.Progress -> StorrentIcons.Pie
    SortField.Status -> StorrentIcons.Activity
    SortField.DownloadSpeed -> StorrentIcons.DownloadLine
    SortField.UploadSpeed -> StorrentIcons.UploadLine
    SortField.Ratio -> StorrentIcons.Ratio
}

/** The empty list. It has no buttons: the floating "Add or share" button is the one thing to tap. */
@Composable
private fun NoTorrents() {
    EmptyMessage(
        title = "No torrents yet",
        text = "Tap \u201cAdd or share\u201d to add a torrent or share your own files. "
            + "You can also paste a magnet link in the search box, or open one from your browser.",
    )
}

@Composable
private fun NothingMatches(onClear: () -> Unit) {
    EmptyMessage(
        title = "Nothing matches",
        text = "No torrent or file name contains what you typed. Try fewer letters, or show all torrents.",
    ) {
        PillButton("Clear search and filters", onClick = onClear, style = PillStyle.Outline)
    }
}

@Composable
private fun EmptyMessage(title: String, text: String, buttons: (@Composable () -> Unit)? = null) {
    Column(
        Modifier
            .fillMaxSize()
            .padding(horizontal = 32.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Column(Modifier.widthIn(max = 420.dp), horizontalAlignment = Alignment.CenterHorizontally) {
            Text(
                title,
                style = StorrentTheme.type.title,
                color = StorrentTheme.colors.foreground,
                textAlign = TextAlign.Center,
                modifier = Modifier.semantics { heading() },
            )
            Spacer(Modifier.height(Spacing.sm))
            Text(text, style = StorrentTheme.type.body, color = StorrentTheme.colors.mutedForeground, textAlign = TextAlign.Center)
            if (buttons != null) {
                Spacer(Modifier.height(Spacing.xl))
                FlowRow(
                    horizontalArrangement = Arrangement.spacedBy(Spacing.sm, Alignment.CenterHorizontally),
                    verticalArrangement = Arrangement.spacedBy(Spacing.sm),
                ) {
                    buttons()
                }
            }
        }
        Spacer(Modifier.height(64.dp))
    }
}
