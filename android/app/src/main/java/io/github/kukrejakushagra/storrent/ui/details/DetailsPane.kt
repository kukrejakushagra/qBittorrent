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
import androidx.compose.foundation.gestures.Orientation
import androidx.compose.foundation.gestures.draggable
import androidx.compose.foundation.gestures.rememberDraggableState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.pager.HorizontalPager
import androidx.compose.foundation.pager.rememberPagerState
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.snapshotFlow
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.input.nestedscroll.NestedScrollConnection
import androidx.compose.ui.input.nestedscroll.NestedScrollSource
import androidx.compose.ui.input.nestedscroll.nestedScroll
import androidx.compose.ui.layout.Layout
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Constraints
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentDetails
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.isTablet
import io.github.kukrejakushagra.storrent.ui.common.Badge
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressBar
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.SegmentedControl
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.progressTone
import io.github.kukrejakushagra.storrent.ui.main.TorrentActions
import io.github.kukrejakushagra.storrent.ui.main.rememberTorrentActions
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format
import kotlin.math.roundToInt

// The details of one torrent (desktop section 7.8): a short fixed top part and the tabs.
// Phones: Overview, Files, Peers and Trackers are tabs, and only the list inside a tab scrolls; the details are a
// full screen with a back button. Tablets: the overview (facts and a small speed graph) is above the tabs Files,
// Peers and Trackers; the details are a pane on the right of the list with a close button, or a full screen.
// On both, a flick left or right on the tab content moves to the next or the previous tab.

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
    Column(modifier.fillMaxSize()) {
        if (asScreen) {
            // Phones: the back button on the left and the two everyday actions on the right,
            // then the name at full width under them.
            Row(
                Modifier
                    .fillMaxWidth()
                    .padding(horizontal = Spacing.xs)
                    .padding(top = Spacing.xs),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                RoundIconButton(StorrentIcons.Back, "Back", onClick = { state.closeDetails() })
                Spacer(Modifier.weight(1f))
                HeaderActions(torrent, actions)
            }
            DetailsTitle(torrent.name, Modifier.padding(horizontal = Spacing.xl))
        } else {
            // Panes: the name with the actions and the close button on its right.
            Row(
                Modifier
                    .fillMaxWidth()
                    .padding(start = Spacing.xl, end = Spacing.xs, top = Spacing.xs),
                verticalAlignment = Alignment.Top,
            ) {
                DetailsTitle(torrent.name, Modifier.weight(1f).padding(top = 12.dp))
                HeaderActions(torrent, actions)
                RoundIconButton(StorrentIcons.Close, "Close details", onClick = { state.closeDetails() })
            }
        }
        // The status line and the progress bar use the full width, like the tabs under them.
        Column(
            Modifier.padding(horizontal = Spacing.xl).padding(top = Spacing.sm, bottom = Spacing.xs),
            verticalArrangement = Arrangement.spacedBy(Spacing.sm),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Badge(Format.stateWord(torrent.state), badgeTone(torrent.state))
                SpeedText(
                    Format.detailsStatusLine(torrent, offline),
                    style = StorrentTheme.type.small.tabular(),
                    color = StorrentTheme.colors.mutedForeground,
                    modifier = Modifier.weight(1f).padding(start = Spacing.sm),
                )
            }
            ProgressBar(
                progress = if (torrent.state == SimpleState.FetchingMetadata) null else torrent.progress,
                tone = progressTone(torrent.state),
                height = 4.dp,
            )
        }
        val tablet = isTablet()
        // Tablets show the overview above the tabs, so it is not a tab there.
        val tabs = if (tablet) DetailsTab.entries - DetailsTab.Overview else DetailsTab.entries
        val tab = if (state.detailsTab in tabs) state.detailsTab else DetailsTab.Files
        // The tabs are pages: a flick left or right moves to the next or the previous tab.
        val pager = key(tablet) { rememberPagerState(initialPage = tabs.indexOf(tab)) { tabs.size } }
        // A tap on a tab moves the pages there; a swipe that comes to rest picks its tab.
        LaunchedEffect(pager, tab) {
            val page = tabs.indexOf(tab)
            if (pager.targetPage != page) {
                pager.animateScrollToPage(page)
            }
        }
        LaunchedEffect(pager) {
            snapshotFlow { pager.settledPage }.collect { state.detailsTab = tabs[it] }
        }
        // The tab row follows a swipe as soon as it is clear where the pages will stop.
        val shownTab = tabs[pager.targetPage.coerceIn(tabs.indices)]
        val body: @Composable () -> Unit = {
            HorizontalPager(
                state = pager,
                modifier = Modifier.fillMaxSize().testTag("details:pages"),
                key = { tabs[it].name },
                verticalAlignment = Alignment.Top,
            ) { page ->
                when (tabs[page]) {
                    DetailsTab.Overview -> OverviewTab(details, state)
                    DetailsTab.Files -> FilesTab(
                        details,
                        actions,
                        state,
                        treeView = !asScreen || tablet,
                        isCurrent = (page == pager.settledPage),
                    )
                    DetailsTab.Peers -> PeersTab(details, actions)
                    DetailsTab.Trackers -> TrackersTab(details, actions)
                }
            }
        }
        if (tablet) {
            OverviewAboveTabs(
                overview = { OverviewTop(details, state, actions) },
                tabs = { DetailsTabRow(tabs, shownTab, state) },
                body = body,
                modifier = Modifier.weight(1f),
            )
        } else {
            Column(
                Modifier.padding(horizontal = Spacing.xl).padding(top = Spacing.sm),
                verticalArrangement = Arrangement.spacedBy(Spacing.md),
            ) {
                if (shownTab == DetailsTab.Overview) {
                    ProblemPart(torrent, actions)
                }
                DetailsTabRow(tabs, shownTab, state)
            }
            Box(Modifier.weight(1f).fillMaxWidth()) {
                body()
            }
        }
    }
}

/** The tabs as a segmented row. */
@Composable
private fun DetailsTabRow(tabs: List<DetailsTab>, selected: DetailsTab, state: AppState, modifier: Modifier = Modifier) {
    SegmentedControl(
        options = tabs,
        selected = selected,
        label = { it.label },
        onSelect = { state.detailsTab = it },
        modifier = modifier.fillMaxWidth(),
    )
}

/** The problem banner and "Check files again", when there is a problem. */
@Composable
private fun ProblemPart(torrent: TorrentSnapshot, actions: TorrentActions) {
    Column(verticalArrangement = Arrangement.spacedBy(Spacing.md)) {
        val hasProblem = ProblemBanner(torrent, actions)
        if (hasProblem) {
            PillButton("Check files again", onClick = { actions.checkFilesAgain(torrent) }, style = PillStyle.Outline, small = true, icon = StorrentIcons.Refresh)
        }
    }
}

/** Tablets: the problem, the facts in two columns and a small speed graph, always above the tabs. */
@Composable
private fun OverviewTop(details: TorrentDetails, state: AppState, actions: TorrentActions) {
    Column(
        Modifier.padding(horizontal = Spacing.xl, vertical = Spacing.md),
        verticalArrangement = Arrangement.spacedBy(Spacing.md),
    ) {
        ProblemPart(details.torrent, actions)
        OverviewFacts(details.torrent)
        SpeedGraphPart(details, state, compact = true)
    }
}

/**
 * The overview above the tabs. In a tall pane (at least 620 dp) the overview stays and only the tab scrolls.
 * In a short one the whole page scrolls: the overview goes up first, and the tab row stays at the top.
 */
@Composable
private fun OverviewAboveTabs(
    overview: @Composable () -> Unit,
    tabs: @Composable () -> Unit,
    body: @Composable () -> Unit,
    modifier: Modifier = Modifier,
) {
    val border = StorrentTheme.colors.border
    val tabRow: @Composable () -> Unit = {
        Column(Modifier.background(StorrentTheme.colors.background)) {
            HorizontalDivider(color = border)
            Box(Modifier.padding(horizontal = Spacing.xl, vertical = Spacing.md)) { tabs() }
            HorizontalDivider(color = border)
        }
    }
    BoxWithConstraints(modifier.fillMaxWidth()) {
        if (maxHeight >= TALL_DETAILS) {
            Column(Modifier.fillMaxSize()) {
                overview()
                tabRow()
                Box(Modifier.weight(1f).fillMaxWidth()) { body() }
            }
        } else {
            CollapsingTop(top = overview, pinned = tabRow, body = body, modifier = Modifier.fillMaxSize())
        }
    }
}

/** The height of the screen part below the title from which the overview stays put (the prototype: 620 dp screens). */
private val TALL_DETAILS = 520.dp

/**
 * `top`, then `pinned`, then `body` filling the rest. Scrolling the body up first moves `top` out of view;
 * `pinned` then stays at the top. Scrolling back down at the start of the body brings `top` back.
 */
@Composable
private fun CollapsingTop(
    top: @Composable () -> Unit,
    pinned: @Composable () -> Unit,
    body: @Composable () -> Unit,
    modifier: Modifier = Modifier,
) {
    val topHeight = remember { IntArray(1) }
    var hidden by remember { mutableFloatStateOf(0f) }
    val connection = remember {
        object : NestedScrollConnection {
            override fun onPreScroll(available: Offset, source: NestedScrollSource): Offset {
                if (available.y >= 0f) {
                    return Offset.Zero
                }
                val used = (-available.y).coerceAtMost(topHeight[0] - hidden).coerceAtLeast(0f)
                hidden += used
                return Offset(0f, -used)
            }

            override fun onPostScroll(consumed: Offset, available: Offset, source: NestedScrollSource): Offset {
                if (available.y <= 0f) {
                    return Offset.Zero
                }
                val used = available.y.coerceAtMost(hidden)
                hidden -= used
                return Offset(0f, used)
            }
        }
    }
    val drag = rememberDraggableState { delta -> hidden = (hidden - delta).coerceIn(0f, topHeight[0].toFloat()) }
    Layout(
        contents = listOf({ Box(Modifier.draggable(drag, Orientation.Vertical)) { top() } }, pinned, body),
        modifier = modifier
            .clipToBounds()
            .nestedScroll(connection),
    ) { (topParts, pinnedParts, bodyParts), constraints ->
        val loose = constraints.copy(minHeight = 0, maxHeight = Constraints.Infinity)
        val topPlaceable = topParts.first().measure(loose)
        val pinnedPlaceable = pinnedParts.first().measure(loose)
        topHeight[0] = topPlaceable.height
        val bodyHeight = (constraints.maxHeight - pinnedPlaceable.height).coerceAtLeast(0)
        val bodyPlaceable = bodyParts.first().measure(constraints.copy(minHeight = bodyHeight, maxHeight = bodyHeight))
        layout(constraints.maxWidth, constraints.maxHeight) {
            val y = -hidden.coerceIn(0f, topPlaceable.height.toFloat()).roundToInt()
            bodyPlaceable.place(0, y + topPlaceable.height + pinnedPlaceable.height)
            topPlaceable.place(0, y)
            pinnedPlaceable.place(0, y + topPlaceable.height)
        }
    }
}

/** The name of the torrent, at most two lines. */
@Composable
private fun DetailsTitle(name: String, modifier: Modifier = Modifier) {
    Text(
        name,
        style = StorrentTheme.type.title,
        color = StorrentTheme.colors.foreground,
        maxLines = 2,
        overflow = TextOverflow.Ellipsis,
        modifier = modifier.semantics { heading() },
    )
}

/** "Open folder" and "Pause" or "Resume": the two everyday actions at the top right. */
@Composable
private fun HeaderActions(torrent: TorrentSnapshot, actions: TorrentActions) {
    val running = Format.isRunning(torrent.state)
    RoundIconButton(StorrentIcons.Folder, "Open folder", onClick = { actions.openFolder(torrent) })
    RoundIconButton(
        if (running) StorrentIcons.Pause else StorrentIcons.Play,
        if (running) "Pause" else "Resume",
        onClick = { actions.toggle(torrent) },
    )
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
