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
import androidx.compose.foundation.layout.Column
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
import androidx.compose.material3.TooltipBox
import androidx.compose.material3.TooltipDefaults
import androidx.compose.material3.rememberTooltipState
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.engine.TrackerStatus
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.common.Badge
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.SpeedChart
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

// The four tabs of the details: Overview, Files, Peers and Trackers.

internal val tabPadding = PaddingValues(start = Spacing.xl, end = Spacing.xl, top = Spacing.lg, bottom = Spacing.xl)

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
internal fun Note(text: String, modifier: Modifier = Modifier) {
    Text(text, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground, modifier = modifier)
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
