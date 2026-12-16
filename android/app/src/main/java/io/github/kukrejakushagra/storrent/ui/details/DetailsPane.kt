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

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.common.Badge
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.SegmentedControl
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.progressTone
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.main.rememberTorrentActions
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

// The details of one torrent (desktop section 7.8): a short fixed top part and four tabs.
// Only the list inside a tab scrolls. Phones show it as a full screen with a back button,
// wide screens as a pane on the right of the list with a close button.

enum class DetailsTab(val label: String) {
    Overview("Overview"),
    Files("Files"),
    Peers("Peers"),
    Trackers("Trackers"),
}

private sealed interface DetailsLoad {
    data object Loading : DetailsLoad

    data object Gone : DetailsLoad

    data class Loaded(val details: TorrentDetails) : DetailsLoad
}

/** `asScreen` true: a full screen with a back button (phones). False: a pane with a close button. */
@Composable
fun DetailsPane(torrentId: String, state: AppState, asScreen: Boolean, modifier: Modifier = Modifier) {
    val engine = AppGraph.engine
    val flow = remember(engine, torrentId) { engine.details(torrentId) }
    val load by produceState<DetailsLoad>(DetailsLoad.Loading, flow) {
        flow.collect { value = if (it == null) DetailsLoad.Gone else DetailsLoad.Loaded(it) }
    }
    val totals by engine.totals.collectAsState()
    val actions = rememberTorrentActions(state)

    when (val current = load) {
        DetailsLoad.Loading -> Box(modifier.fillMaxSize())
        DetailsLoad.Gone -> {
            LaunchedEffect(torrentId) { state.closeDetails() }
            Box(modifier.fillMaxSize())
        }
        is DetailsLoad.Loaded -> DetailsContent(
            details = current.details,
            offline = totals.networkBlock != null,
            state = state,
            actions = actions,
            asScreen = asScreen,
            modifier = modifier,
        )
    }
}

@Composable
private fun DetailsContent(
    details: TorrentDetails,
    offline: Boolean,
    state: AppState,
    actions: TorrentActions,
    asScreen: Boolean,
    modifier: Modifier,
) {
    val torrent = details.torrent
    val colors = StorrentTheme.colors
    Column(modifier.fillMaxSize()) {
        Column(
            Modifier.padding(
                start = if (asScreen) Spacing.xs else Spacing.xl,
                end = if (asScreen) Spacing.xl else Spacing.xs,
                top = Spacing.xs,
            ),
        ) {
            Row(verticalAlignment = Alignment.Top) {
                if (asScreen) {
                    RoundIconButton(StorrentIcons.Back, "Back", onClick = { state.closeDetails() })
                }
                Text(
                    torrent.name,
                    style = StorrentTheme.type.title,
                    color = colors.foreground,
                    modifier = Modifier
                        .weight(1f)
                        .padding(top = 12.dp, start = if (asScreen) Spacing.xs else 0.dp)
                        .semantics { heading() },
                )
                if (!asScreen) {
                    RoundIconButton(StorrentIcons.Close, "Close details", onClick = { state.closeDetails() })
                }
            }
        }
        Column(
            Modifier.padding(horizontal = Spacing.xl).padding(top = Spacing.sm),
            verticalArrangement = Arrangement.spacedBy(Spacing.md),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Badge(Format.stateWord(torrent.state), badgeTone(torrent.state))
                Text(
                    Format.detailsStatusLine(torrent, offline),
                    style = StorrentTheme.type.small.tabular(),
                    color = colors.mutedForeground,
                    modifier = Modifier.weight(1f).padding(start = Spacing.sm),
                )
            }
            val hasProblem = ProblemBanner(torrent, actions)
            FlowRow(horizontalArrangement = Arrangement.spacedBy(Spacing.sm), verticalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                PillButton("Open folder", onClick = { actions.openFolder(torrent) }, style = PillStyle.Outline, small = true, icon = StorrentIcons.Folder)
                val running = Format.isRunning(torrent.state)
                PillButton(
                    if (running) "Pause" else "Resume",
                    onClick = { actions.toggle(torrent) },
                    style = PillStyle.Outline,
                    small = true,
                    icon = if (running) StorrentIcons.Pause else StorrentIcons.Play,
                )
                if (hasProblem) {
                    PillButton("Check files again", onClick = { actions.checkFilesAgain(torrent) }, style = PillStyle.Outline, small = true, icon = StorrentIcons.Refresh)
                }
            }
            SegmentedControl(
                options = DetailsTab.entries,
                selected = state.detailsTab,
                label = { it.label },
                onSelect = { state.detailsTab = it },
                modifier = Modifier.fillMaxWidth(),
            )
        }
        Box(Modifier.weight(1f).fillMaxWidth()) {
            when (state.detailsTab) {
                DetailsTab.Overview -> OverviewTab(details)
                DetailsTab.Files -> FilesTab(details, actions)
                DetailsTab.Peers -> PeersTab(details)
                DetailsTab.Trackers -> TrackersTab(details, actions)
            }
        }
    }
}

private fun badgeTone(state: SimpleState): ProgressTone = when (state) {
    SimpleState.Downloading, SimpleState.Checking, SimpleState.FetchingMetadata -> ProgressTone.Brand
    else -> progressTone(state)
}

/** The banner shown only when there is a problem. Returns true when it shows. */
@Composable
private fun ProblemBanner(torrent: TorrentSnapshot, actions: TorrentActions): Boolean {
    when (torrent.state) {
        SimpleState.Error -> {
            val missing = torrent.errorText.startsWith("files are missing", ignoreCase = true)
            if (missing) {
                Banner(
                    title = "Files are missing",
                    text = "Reconnect the drive, then check the files again.",
                    tone = BannerTone.Error,
                )
            } else {
                Banner(
                    title = "The download stopped",
                    text = "sTorrent could not read or write the files. Check that the drive is connected and has free space, then check the files again.",
                    tone = BannerTone.Error,
                    detail = torrent.engineErrorText,
                )
            }
            return true
        }
        SimpleState.Stalled -> {
            Banner(
                title = "Waiting for seeds",
                text = "No seeds are online right now. The download continues when one appears.",
                tone = BannerTone.Warning,
            ) {
                PillButton("Add trackers", onClick = { actions.addTrackers(torrent) }, style = PillStyle.Outline, small = true)
            }
            return true
        }
        else -> return false
    }
}
