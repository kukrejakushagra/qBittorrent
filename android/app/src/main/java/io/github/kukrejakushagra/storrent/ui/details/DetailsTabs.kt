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

import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.LazyListScope
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.PlainTooltip
import androidx.compose.material3.Text
import androidx.compose.material3.TooltipAnchorPosition
import androidx.compose.material3.TooltipBox
import androidx.compose.material3.TooltipDefaults
import androidx.compose.material3.rememberTooltipState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.engine.TrackerStatus
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.common.Badge
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.SegmentedControl
import io.github.kukrejakushagra.storrent.ui.common.SpeedChart
import io.github.kukrejakushagra.storrent.ui.common.SpeedRange
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenu
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuItem
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

// The tabs of the details (Overview, Files, Peers and Trackers) and the overview parts of tablets.

internal val tabPadding = PaddingValues(start = Spacing.xl, end = Spacing.xl, top = Spacing.lg, bottom = Spacing.xl)

@Composable
private fun TabList(modifier: Modifier = Modifier, content: LazyListScope.() -> Unit) {
    LazyColumn(
        modifier = modifier.fillMaxSize(),
        contentPadding = tabPadding,
        verticalArrangement = Arrangement.spacedBy(Spacing.sm),
        content = content,
    )
}

@Composable
internal fun Note(text: String, modifier: Modifier = Modifier) {
    Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, modifier = modifier)
}

// --- Overview --------------------------------------------------------------------------------

@Composable
fun OverviewTab(details: TorrentDetails, state: AppState) {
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
    TabList(Modifier.testTag("details:overview")) {
        items(facts, key = { it.first }) { (label, value) ->
            Row(Modifier.fillMaxWidth()) {
                Text(label, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, modifier = Modifier.width(96.dp))
                Text(value, style = StorrentTheme.type.small.tabular(), color = StorrentTheme.colors.foreground, modifier = Modifier.weight(1f))
            }
        }
        item(key = "chart") {
            SpeedGraphPart(details, state, compact = false, modifier = Modifier.padding(top = Spacing.md))
        }
    }
}

/**
 * The facts of the tablet overview: the speed on its own line while the torrent runs, then two columns of
 * "Save to", "Size", "Ratio", "Seeds", "Peers" and "Added". One column when the pane is too narrow for two.
 */
@Composable
internal fun OverviewFacts(torrent: TorrentSnapshot) {
    val platform = LocalPlatform.current
    val running = Format.isRunning(torrent.state)
    val pairs = listOf(
        "Save to" to Format.friendlyPath(torrent.savePath),
        "Size" to Format.ofText(Format.size(torrent.wantedSize), Format.size(torrent.totalSize)),
        "Ratio" to Format.ratio(torrent.ratio),
        "Seeds" to Format.countOf(if (running) torrent.seeds else 0, torrent.totalSeeds),
        "Peers" to Format.countOf(if (running) torrent.peers else 0, torrent.totalPeers),
        "Added" to Format.addedText(torrent.addedOn, platform.now(), platform.zone, platform.is24HourClock),
    )
    BoxWithConstraints {
        val columns = if (maxWidth >= TWO_FACT_COLUMNS_FROM) 2 else 1
        Column(verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
            if (running) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    FactLabel("Speed")
                    SpeedText(
                        Format.speedLine(torrent.downloadSpeed, torrent.uploadSpeed),
                        style = StorrentTheme.type.small.tabular(),
                        color = StorrentTheme.colors.foreground,
                        modifier = Modifier.weight(1f),
                    )
                }
            }
            pairs.chunked(columns).forEach { row ->
                Row(horizontalArrangement = Arrangement.spacedBy(Spacing.md)) {
                    row.forEach { (label, value) ->
                        Row(Modifier.weight(1f)) {
                            FactLabel(label)
                            Text(value, style = StorrentTheme.type.small.tabular(), color = StorrentTheme.colors.foreground, modifier = Modifier.weight(1f))
                        }
                    }
                }
            }
        }
    }
}

/** Below this width "Download/sTorrent" and "5.8 GB of 5.8 GB" no longer fit in half of it. */
private val TWO_FACT_COLUMNS_FROM = 340.dp

@Composable
private fun FactLabel(text: String) {
    Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, maxLines = 1, modifier = Modifier.width(56.dp))
}

/**
 * "Speed" (or "Speed graph") with the range buttons "Last minute", "Last hour" and "Since added", and the graph.
 * `compact` is the small graph of the tablet overview.
 */
@Composable
internal fun SpeedGraphPart(details: TorrentDetails, state: AppState, compact: Boolean, modifier: Modifier = Modifier) {
    val torrent = details.torrent
    val platform = LocalPlatform.current
    val graphs = details.speedHistory
    val range = state.speedRange
    Column(modifier, verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
        FlowRow(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalArrangement = Arrangement.spacedBy(Spacing.xs),
            itemVerticalAlignment = Alignment.CenterVertically,
        ) {
            Text(
                if (compact) "Speed graph" else "Speed",
                style = StorrentTheme.type.small,
                color = StorrentTheme.colors.mutedForeground,
                modifier = Modifier.padding(end = Spacing.sm),
            )
            SegmentedControl(
                options = SpeedRange.entries,
                selected = range,
                label = { it.label },
                onSelect = { state.speedRange = it },
                compact = true,
            )
        }
        val samples = when (range) {
            SpeedRange.LastMinute -> graphs.lastMinute
            SpeedRange.LastHour -> graphs.lastHour
            SpeedRange.SinceAdded -> graphs.sinceAdded
        }
        val quiet = samples.none { (it.downloadSpeed > 0) || (it.uploadSpeed > 0) }
        when {
            (range == SpeedRange.LastMinute) && (!Format.isRunning(torrent.state) || quiet) -> Text(
                "Not running in the last minute. Pick \u201cLast hour\u201d or \u201cSince added\u201d to see earlier speeds.",
                style = if (compact) StorrentTheme.type.small else StorrentTheme.type.body,
                color = StorrentTheme.colors.foreground,
            )
            samples.size < 2 -> Text(
                "No speeds yet. The graph fills while the torrent runs.",
                style = if (compact) StorrentTheme.type.small else StorrentTheme.type.body,
                color = StorrentTheme.colors.foreground,
            )
            else -> {
                val now = platform.now()
                val step = when (range) {
                    SpeedRange.LastMinute -> 1_000L
                    SpeedRange.LastHour -> 60_000L
                    SpeedRange.SinceAdded -> ((now - graphs.sinceAddedStart) / samples.size).coerceAtLeast(60_000L)
                }
                val start = when (range) {
                    SpeedRange.SinceAdded -> Format.addedText(torrent.addedOn, now, platform.zone, platform.is24HourClock)
                        .ifEmpty { Format.agoText(step * samples.size) }
                    else -> Format.agoText(step * samples.size)
                }
                SpeedChart(
                    samples = samples,
                    height = if (compact) 100.dp else 140.dp,
                    average = range != SpeedRange.LastMinute,
                    startLabel = start,
                    pointAgo = { points -> if (points == 0) "now" else Format.agoText(step * points) },
                )
            }
        }
    }
}

// --- Peers -----------------------------------------------------------------------------------

@Composable
fun PeersTab(details: TorrentDetails, actions: TorrentActions) {
    val colors = StorrentTheme.colors
    TabList(Modifier.testTag("details:peers")) {
        items(details.peers, key = { it.endpoint }) { peer ->
            DetailsRow {
                Column(Modifier.weight(1f)) {
                    Text(peer.address, style = StorrentTheme.type.body, color = colors.foreground, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    val found = Format.peerSourcesText(peer.sources)
                    Text(
                        listOf(peer.client.ifBlank { "Unknown program" }, found).filter { it.isNotEmpty() }.joinToString(Format.SEPARATOR),
                        style = StorrentTheme.type.small,
                        color = colors.mutedForeground,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis,
                    )
                }
                SpeedText(
                    Format.peerSpeedText(peer.downloadSpeed, peer.uploadSpeed),
                    style = StorrentTheme.type.small.tabular(),
                    color = colors.foreground,
                    modifier = Modifier.padding(start = Spacing.sm),
                )
                RowMenu("More for ${peer.address}") { close ->
                    StorrentMenuItem("Copy address", { close(); actions.copyPeer(peer.endpoint) }, icon = StorrentIcons.Copy)
                }
            }
        }
        item(key = "note") {
            Note(Format.peerNote(details.peers.size, details.connectedPeers, Format.isRunning(details.torrent.state), details.knownPeers))
        }
        val summary = Format.peerSourcesSummary(details.peers.map { it.sources })
        if (summary.isNotEmpty()) {
            item(key = "sources") { Note(summary) }
        }
        if (details.peers.isNotEmpty()) {
            item(key = "buttons") {
                PillButton(
                    "Copy all addresses",
                    onClick = { actions.copyPeers(details.torrent, details.peers.map { it.endpoint }) },
                    style = PillStyle.Outline,
                    small = true,
                    icon = StorrentIcons.Copy,
                    modifier = Modifier.padding(top = Spacing.xs),
                )
            }
        }
    }
}

// --- Trackers --------------------------------------------------------------------------------

@Composable
fun TrackersTab(details: TorrentDetails, actions: TorrentActions) {
    val colors = StorrentTheme.colors
    TabList(Modifier.testTag("details:trackers")) {
        if (Format.canAskForPeers(details.torrent.state)) {
            item(key = "ask") {
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.End) {
                    AskForPeersButton(onClick = { actions.askForPeers(details.torrent) })
                }
            }
        }
        val defaultsNote = Format.defaultTrackersNote(details.trackers.count { it.isDefault }, details.isPrivate)
        if (defaultsNote.isNotEmpty()) {
            item(key = "defaults") { Note(defaultsNote) }
        }
        items(details.trackers, key = { it.url }) { tracker ->
            DetailsRow {
                Column(Modifier.weight(1f)) {
                    Text(tracker.url, style = StorrentTheme.type.body, color = colors.foreground, maxLines = 2, overflow = TextOverflow.Ellipsis)
                    val note = listOfNotNull("Default".takeIf { tracker.isDefault }, tracker.note.ifEmpty { null }).joinToString(Format.SEPARATOR)
                    if (note.isNotEmpty()) {
                        Text(note, style = StorrentTheme.type.small, color = colors.mutedForeground)
                    }
                }
                Spacer(Modifier.width(Spacing.sm))
                Badge(Format.trackerBadge(tracker.status), trackerTone(tracker.status))
                RowMenu("More for ${tracker.url}") { close ->
                    StorrentMenuItem("Copy address", { close(); actions.copyTracker(tracker.url) }, icon = StorrentIcons.Copy)
                    StorrentMenuItem("Remove", { close(); actions.removeTracker(details.torrent, tracker.url) }, destructive = true, icon = StorrentIcons.Trash)
                }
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
                if (details.trackers.isNotEmpty()) {
                    PillButton(
                        "Copy all",
                        onClick = { actions.copyTrackers(details.torrent, details.trackers.map { it.url }) },
                        style = PillStyle.Outline,
                        small = true,
                        icon = StorrentIcons.Copy,
                    )
                }
                PillButton("Add to all torrents", onClick = { actions.addTrackersToAll() }, style = PillStyle.Ghost, small = true)
            }
        }
    }
}

/** The ⋮ button at the end of a peer or tracker row, with its menu. `content` gets a function that closes the menu. */
@Composable
private fun RowMenu(description: String, content: @Composable ColumnScope.(close: () -> Unit) -> Unit) {
    var open by remember { mutableStateOf(false) }
    Box {
        RoundIconButton(StorrentIcons.More, description, onClick = { open = true }, modifier = Modifier.size(36.dp))
        StorrentMenu(expanded = open, onDismissRequest = { open = false }) {
            content { open = false }
        }
    }
}

/** "Ask for peers now", with a tooltip (touch and hold) that says sTorrent also asks on its own. */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
private fun AskForPeersButton(onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    TooltipBox(
        positionProvider = TooltipDefaults.rememberTooltipPositionProvider(TooltipAnchorPosition.Above),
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
