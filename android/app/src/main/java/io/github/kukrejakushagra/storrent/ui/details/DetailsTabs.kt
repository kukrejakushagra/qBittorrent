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

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.PlainTooltip
import androidx.compose.material3.Text
import androidx.compose.material3.TooltipBox
import androidx.compose.material3.TooltipDefaults
import androidx.compose.material3.rememberTooltipState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateMapOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.engine.FileSnapshot
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.engine.TrackerStatus
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.common.Badge
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressBar
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.SegmentedControl
import io.github.kukrejakushagra.storrent.ui.common.SpeedChart
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentCheckbox
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.progressTone
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.FileKind
import io.github.kukrejakushagra.storrent.util.Format
import java.io.File

// The four tabs of the details: Overview, Files, Peers and Trackers.

private val tabPadding = PaddingValues(start = Spacing.xl, end = Spacing.xl, top = Spacing.lg, bottom = Spacing.xl)

@Composable
private fun TabList(content: LazyListScope.() -> Unit) {
    LazyColumn(
        modifier = Modifier.fillMaxSize(),
        contentPadding = tabPadding,
        verticalArrangement = Arrangement.spacedBy(Spacing.sm),
        content = content,
    )
}

@Composable
private fun Note(text: String) {
    Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
}

// --- Overview --------------------------------------------------------------------------------

@Composable
fun OverviewTab(details: TorrentDetails) {
    val torrent = details.torrent
    val platform = LocalPlatform.current
    val facts = listOf(
        "Save to" to Format.friendlyPath(torrent.savePath),
        "Size" to Format.selectedSizeText(torrent.wantedSize, torrent.totalSize),
        "Added" to Format.addedText(torrent.addedOn, platform.now(), platform.zone, platform.is24HourClock),
        "Ratio" to Format.ratio(torrent.ratio),
        "Seeds" to Format.swarmText(torrent.seeds, torrent.totalSeeds),
        "Peers" to Format.swarmText(torrent.peers, torrent.totalPeers),
    )
    TabList {
        items(facts, key = { it.first }) { (label, value) ->
            Row(Modifier.fillMaxWidth()) {
                Text(label, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, modifier = Modifier.width(96.dp))
                Text(value, style = StorrentTheme.type.small.tabular(), color = StorrentTheme.colors.foreground, modifier = Modifier.weight(1f))
            }
        }
        item(key = "chart") {
            Column(Modifier.padding(top = Spacing.md), verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                Text("Speed, last minute", style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
                if (Format.isRunning(torrent.state)) {
                    SpeedChart(details.speedHistory)
                } else {
                    Text("The speed graph shows while the torrent is running.", style = StorrentTheme.type.body, color = StorrentTheme.colors.foreground)
                }
            }
        }
    }
}

// --- Files -----------------------------------------------------------------------------------

@Composable
fun FilesTab(details: TorrentDetails, actions: TorrentActions) {
    val engine = AppGraph.engine
    val torrentId = details.torrent.id
    // Priorities the owner just changed, until the engine reports them.
    val pending = remember(torrentId) { mutableStateMapOf<Int, FilePriority>() }
    var openIndex by remember(torrentId) { mutableStateOf<Int?>(null) }
    LaunchedEffect(details.files) {
        details.files.forEach { file ->
            if (pending[file.index] == file.priority) {
                pending.remove(file.index)
            }
        }
    }
    fun setPriority(file: FileSnapshot, priority: FilePriority) {
        pending[file.index] = priority
        engine.setFilePriority(torrentId, file.index, priority)
    }

    TabList {
        item(key = "hint") { Note("Untick a file to skip it. Tap a file for its folder and priority.") }
        if (details.files.isEmpty()) {
            item(key = "none") { Note("The file list shows when sTorrent has the torrent details. This needs at least one peer.") }
        }
        items(details.files, key = { it.index }) { file ->
            val priority = pending[file.index] ?: file.priority
            FileRow(
                file = file,
                priority = priority,
                isOpen = openIndex == file.index,
                onToggleOpen = { openIndex = if (openIndex == file.index) null else file.index },
                onTick = { ticked -> setPriority(file, if (ticked) FilePriority.Normal else FilePriority.Skip) },
                onPriority = { setPriority(file, it) },
                actions = actions,
                tone = progressTone(details.torrent.state),
            )
        }
    }
}

@Composable
private fun FileRow(
    file: FileSnapshot,
    priority: FilePriority,
    isOpen: Boolean,
    onToggleOpen: () -> Unit,
    onTick: (Boolean) -> Unit,
    onPriority: (FilePriority) -> Unit,
    actions: TorrentActions,
    tone: ProgressTone,
) {
    val colors = StorrentTheme.colors
    val shape = RoundedCornerShape(Radius.row)
    val skipped = priority == FilePriority.Skip
    Column(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(if (isOpen) colors.accent else colors.background)
            .border(1.dp, colors.border, shape),
    ) {
        // The checkbox, the file-type tile, the name with its line and a thin bar. Nothing at the end:
        // tapping the row opens the folder and priority of the file under it.
        Row(verticalAlignment = Alignment.CenterVertically) {
            StorrentCheckbox(checked = !skipped, onCheckedChange = onTick)
            Row(
                Modifier
                    .weight(1f)
                    .heightIn(min = 48.dp)
                    .clickable(onClickLabel = if (isOpen) "Close" else "Show folder and priority", role = Role.Button, onClick = onToggleOpen)
                    .semantics { stateDescription = if (isOpen) "Open" else "Closed" }
                    .padding(top = Spacing.sm, bottom = Spacing.sm, end = Spacing.md),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                FileTile(Format.fileKind(file.path), Modifier.alpha(if (skipped) SKIPPED_ALPHA else 1f))
                Column(Modifier.weight(1f).padding(start = Spacing.md)) {
                    Text(
                        file.path,
                        style = StorrentTheme.type.body,
                        color = colors.foreground,
                        maxLines = 2,
                        overflow = TextOverflow.Ellipsis,
                        modifier = Modifier.alpha(if (skipped) SKIPPED_ALPHA else 1f),
                    )
                    Text(
                        Format.fileLine(file.size, file.progress, skipped),
                        style = StorrentTheme.type.small.tabular(),
                        color = colors.mutedForeground,
                    )
                    if (Format.showsFileProgress(file.progress, skipped)) {
                        ProgressBar(progress = file.progress, tone = tone, height = 3.dp, modifier = Modifier.padding(top = 5.dp))
                    }
                }
            }
        }
        if (isOpen) {
            Column(
                Modifier.padding(start = Spacing.md, end = Spacing.md, bottom = Spacing.md),
                verticalArrangement = Arrangement.spacedBy(Spacing.sm),
            ) {
                Text(file.absolutePath, style = StorrentTheme.type.small, color = colors.mutedForeground)
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text("Priority", style = StorrentTheme.type.small, color = colors.mutedForeground, modifier = Modifier.width(64.dp))
                    SegmentedControl(
                        options = listOf<FilePriority?>(FilePriority.Normal, FilePriority.High, FilePriority.First),
                        selected = if (skipped) null else priority,
                        label = { it?.name ?: "" },
                        onSelect = { it?.let(onPriority) },
                        modifier = Modifier.weight(1f),
                    )
                }
                FlowRow(horizontalArrangement = Arrangement.spacedBy(Spacing.sm), verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                    val path = File(file.absolutePath)
                    PillButton(
                        "Open folder",
                        onClick = { actions.openFolder(path.parentFile ?: path) },
                        style = PillStyle.Outline,
                        small = true,
                        icon = StorrentIcons.Folder,
                    )
                    PillButton(
                        "Open file",
                        onClick = { actions.openFile(path) },
                        style = PillStyle.Outline,
                        small = true,
                        enabled = !skipped && (file.progress >= 1f),
                        icon = StorrentIcons.File,
                    )
                }
            }
        }
    }
}

private const val SKIPPED_ALPHA = 0.45f

/** A rounded square with the icon of the kind of file, in the colour of that kind. */
@Composable
private fun FileTile(kind: FileKind, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    val (icon, fill, ink) = when (kind) {
        FileKind.Video -> Triple(StorrentIcons.FileVideo, colors.warningSoft, colors.warning)
        FileKind.Image -> Triple(StorrentIcons.FileImage, colors.secondary, colors.success)
        FileKind.Audio -> Triple(StorrentIcons.FileAudio, colors.brandSoft, colors.brand)
        FileKind.Document -> Triple(StorrentIcons.FileDoc, colors.destructiveSoft, colors.destructiveText)
        FileKind.Code -> Triple(StorrentIcons.FileCode, colors.secondary, colors.mutedForeground)
        FileKind.Archive -> Triple(StorrentIcons.FileArchive, colors.secondary, colors.mutedForeground)
        FileKind.Other -> Triple(StorrentIcons.File, colors.secondary, colors.mutedForeground)
    }
    Box(
        modifier
            .size(34.dp)
            .clip(RoundedCornerShape(10.dp))
            .background(fill),
        contentAlignment = Alignment.Center,
    ) {
        Icon(icon, contentDescription = null, tint = ink, modifier = Modifier.size(17.dp))
    }
}

// --- Peers -----------------------------------------------------------------------------------

@Composable
fun PeersTab(details: TorrentDetails) {
    val colors = StorrentTheme.colors
    TabList {
        items(details.peers, key = { it.address }) { peer ->
            DetailsRow {
                Column(Modifier.weight(1f)) {
                    Text(peer.address, style = StorrentTheme.type.body, color = colors.foreground, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    Text(peer.client.ifBlank { "Unknown program" }, style = StorrentTheme.type.small, color = colors.mutedForeground, maxLines = 1)
                }
                SpeedText(
                    Format.peerSpeedText(peer.downloadSpeed, peer.uploadSpeed),
                    style = StorrentTheme.type.small.tabular(),
                    color = colors.foreground,
                    modifier = Modifier.padding(start = Spacing.sm),
                )
            }
        }
        item(key = "note") {
            Note(Format.peerNote(details.peers.size, details.connectedPeers, Format.isRunning(details.torrent.state)))
        }
    }
}

// --- Trackers --------------------------------------------------------------------------------

@Composable
fun TrackersTab(details: TorrentDetails, actions: TorrentActions) {
    val colors = StorrentTheme.colors
    TabList {
        if (Format.canAskForPeers(details.torrent.state)) {
            item(key = "ask") {
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.End) {
                    AskForPeersButton(onClick = { actions.askForPeers(details.torrent) })
                }
            }
        }
        items(details.trackers, key = { it.url }) { tracker ->
            DetailsRow {
                Column(Modifier.weight(1f)) {
                    Text(tracker.url, style = StorrentTheme.type.body, color = colors.foreground, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    if (tracker.note.isNotEmpty()) {
                        Text(tracker.note, style = StorrentTheme.type.small, color = colors.mutedForeground)
                    }
                }
                Spacer(Modifier.width(Spacing.sm))
                Badge(Format.trackerBadge(tracker.status), trackerTone(tracker.status))
            }
        }
        val footnote = Format.trackerFootnote(details.trackers.map { it.status })
        if (footnote.isNotEmpty()) {
            item(key = "note") { Note(footnote) }
        }
        item(key = "buttons") {
            FlowRow(
                Modifier.padding(top = Spacing.xs),
                horizontalArrangement = Arrangement.spacedBy(Spacing.sm),
                verticalArrangement = Arrangement.spacedBy(Spacing.sm),
            ) {
                PillButton("Add trackers", onClick = { actions.addTrackers(details.torrent) }, style = PillStyle.Outline, small = true, icon = StorrentIcons.Add)
                PillButton("Add to all torrents", onClick = { actions.addTrackersToAll() }, style = PillStyle.Ghost, small = true)
            }
        }
    }
}

/** "Ask for peers now", with a tooltip (touch and hold) that says sTorrent also asks on its own. */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun AskForPeersButton(onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    TooltipBox(
        positionProvider = TooltipDefaults.rememberPlainTooltipPositionProvider(),
        tooltip = {
            PlainTooltip(containerColor = colors.primary, contentColor = colors.primaryForeground) {
                Text(ASK_FOR_PEERS_TIP, style = StorrentTheme.type.small)
            }
        },
        state = rememberTooltipState(),
    ) {
        PillButton(
            "Ask for peers now",
            onClick = onClick,
            style = PillStyle.Outline,
            small = true,
            icon = StorrentIcons.Wifi,
            modifier = Modifier.semantics { contentDescription = "Ask for peers now. $ASK_FOR_PEERS_TIP" },
        )
    }
}

private const val ASK_FOR_PEERS_TIP = "Normally sTorrent asks on its own every few minutes"

private fun trackerTone(status: TrackerStatus): ProgressTone = when (status) {
    TrackerStatus.Working -> ProgressTone.Success
    TrackerStatus.NotWorking -> ProgressTone.Danger
    TrackerStatus.NotContacted, TrackerStatus.Paused -> ProgressTone.Muted
}

@Composable
private fun DetailsRow(content: @Composable RowScope.() -> Unit) {
    val shape = RoundedCornerShape(Radius.row)
    Row(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .border(1.dp, StorrentTheme.colors.border, shape)
            .padding(horizontal = Spacing.md, vertical = Spacing.sm),
        verticalAlignment = Alignment.CenterVertically,
        content = content,
    )
}
