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

package io.github.kukrejakushagra.storrent.ui

import androidx.activity.compose.BackHandler
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.MutableTransitionState
import androidx.compose.animation.fadeIn
import androidx.compose.animation.slideInVertically
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.EngineEvent
import io.github.kukrejakushagra.storrent.ui.add.AddSheet
import io.github.kukrejakushagra.storrent.ui.add.AddSheetState
import io.github.kukrejakushagra.storrent.ui.common.LocalToast
import io.github.kukrejakushagra.storrent.ui.common.ToastHost
import io.github.kukrejakushagra.storrent.ui.details.DetailsPane
import io.github.kukrejakushagra.storrent.ui.firstrun.FirstRunScreen
import io.github.kukrejakushagra.storrent.ui.main.AddTrackersDialog
import io.github.kukrejakushagra.storrent.ui.main.MainScreen
import io.github.kukrejakushagra.storrent.ui.main.RemoveDialog
import io.github.kukrejakushagra.storrent.ui.settings.AboutScreen
import io.github.kukrejakushagra.storrent.ui.settings.SettingsScreen
import io.github.kukrejakushagra.storrent.ui.share.ShareScreen
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.launch

// The root of the user interface: the theme, the toast, the screens and the back button.
// Navigation is a small stack of screens in AppState; no navigation library is needed.

/**
 * Wide enough for the details pane beside the list on a tablet, also upright (720 dp). Phones keep one column,
 * also sideways: a phone on its side is too short for two panes, so the details open full screen.
 */
val TWO_PANE_WIDTH = 720.dp

/** From this width the details pane gets its full width (PANE_WIDTH); below it the narrower UPRIGHT_PANE_WIDTH. */
val WIDE_PANE_FROM = 840.dp

/** Wide enough for "Share" with its word in the top bar. */
val MEDIUM_WIDTH = 600.dp

/** True on tablets (the shorter side is 600 dp or more), also in portrait. Phones stay phones in landscape. */
@Composable
fun isTablet(): Boolean = LocalConfiguration.current.smallestScreenWidthDp >= 600

/** The width of the details pane beside the list. */
val PANE_WIDTH = 400.dp

/** The width of the details pane on an upright tablet, so the list keeps enough room. */
val UPRIGHT_PANE_WIDTH = 360.dp

@Composable
fun StorrentRoot(state: AppState, platform: AppPlatform) {
    val settings by AppGraph.settings.settings.collectAsState()
    CompositionLocalProvider(LocalPlatform provides platform, LocalToast provides state.toast) {
        StorrentTheme(settings.theme) {
            BackHandler(enabled = state.canGoBack) { state.back() }
            EngineToasts(state)
            Box(
                Modifier
                    .fillMaxSize()
                    .background(StorrentTheme.colors.background),
            ) {
                Box(
                    Modifier
                        .fillMaxSize()
                        .windowInsetsPadding(WindowInsets.safeDrawing),
                ) {
                    if (settings.firstRunDone) {
                        Screens(state)
                    } else {
                        FirstRunScreen(onDone = { platform.ensureServiceRunning() })
                    }
                    ToastHost(state.toast)
                }
            }
        }
    }
}

/** Engine events that have no screen of their own become toasts. */
@Composable
private fun EngineToasts(state: AppState) {
    val engine = AppGraph.engine
    LaunchedEffect(engine) {
        engine.events.collect { event ->
            when (event) {
                is EngineEvent.TorrentFinished -> state.toast.show("Download finished", event.name)
                is EngineEvent.Problem -> state.toast.show(event.title, event.text)
            }
        }
    }
}

@Composable
private fun Screens(state: AppState) {
    val settings by AppGraph.settings.settings.collectAsState()
    val tablet = isTablet()
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val wide = tablet && (maxWidth >= TWO_PANE_WIDTH)
        val medium = maxWidth >= MEDIUM_WIDTH
        val paneWidth = if (maxWidth >= WIDE_PANE_FROM) PANE_WIDTH else UPRIGHT_PANE_WIDTH
        when (val screen = state.screen) {
            Screen.Main -> MainArea(state, wide, medium, paneWidth)
            Screen.Settings -> SettingsScreen(onBack = { state.back() }, onOpenAbout = { state.navigate(Screen.About) })
            Screen.About -> AboutScreen(onBack = { state.back() })
            is Screen.Share -> ShareScreen(screen.start, onClose = { state.back() })
        }
        state.addSheet?.let { sheet ->
            // "Show the Add torrent screen" is off: a link or a file that arrives is added at once, without the sheet.
            val rightAway = remember(sheet) { !settings.showAddScreen && (sheet.source != null) && (sheet.problem == null) }
            if (rightAway && !sheet.rightAwayFailed) {
                AddRightAway(sheet, state)
            } else {
                AddSheetOverlay(sheet, state, wide)
            }
        }
        Dialogs(state)
    }
}

/** Adds the source of `sheet` with all files to the download folder; the sheet shows only when that fails. */
@Composable
private fun AddRightAway(sheet: AddSheetState, state: AppState) {
    val platform = LocalPlatform.current
    LaunchedEffect(sheet) {
        val source = sheet.source ?: return@LaunchedEffect
        val dir = platform.downloadDir(AppGraph.settings.settings.value.downloadDir)
        state.addRightAway(sheet, source, dir, AppGraph.engine, platform)
    }
}

@Composable
private fun MainArea(state: AppState, wide: Boolean, medium: Boolean, paneWidth: Dp) {
    val detailsId = state.detailsId
    when {
        wide -> Row(Modifier.fillMaxSize()) {
            MainScreen(state, wide = medium, modifier = Modifier.weight(1f))
            if (detailsId != null) {
                val shape = RoundedCornerShape(Radius.pane)
                Box(
                    Modifier
                        .width(paneWidth)
                        .fillMaxHeight()
                        .padding(top = Spacing.md, end = Spacing.xl, bottom = Spacing.xl)
                        .clip(shape)
                        .border(1.dp, StorrentTheme.colors.border, shape),
                ) {
                    DetailsPane(detailsId, state, asScreen = false)
                }
            }
        }
        detailsId != null -> DetailsPane(detailsId, state, asScreen = true)
        else -> MainScreen(state, wide = medium)
    }
}

@Composable
private fun AddSheetOverlay(sheet: AddSheetState, state: AppState, wide: Boolean) {
    val visible = remember(sheet) { MutableTransitionState(false).apply { targetState = true } }
    Box(Modifier.fillMaxSize()) {
        AnimatedVisibility(visibleState = visible, enter = fadeIn()) {
            Box(
                Modifier
                    .fillMaxSize()
                    .background(Color.Black.copy(alpha = 0.4f))
                    .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null) { state.closeAdd() },
            )
        }
        AnimatedVisibility(
            visibleState = visible,
            enter = slideInVertically { it },
            modifier = Modifier.align(Alignment.BottomCenter),
        ) {
            AddSheet(
                sheet = sheet,
                state = state,
                wide = wide,
                modifier = Modifier
                    .widthIn(max = 640.dp)
                    .padding(top = Spacing.xl),
            )
        }
    }
}

@Composable
private fun Dialogs(state: AppState) {
    val engine = AppGraph.engine
    val scope = rememberCoroutineScope()
    val torrents by engine.torrents.collectAsState()

    state.removeIds?.let { ids ->
        val firstName = torrents.firstOrNull { it.id == ids.firstOrNull() }?.name.orEmpty()
        RemoveDialog(
            count = ids.size,
            firstName = firstName,
            onDismiss = { state.removeIds = null },
            onConfirm = { deleteFiles ->
                state.removeIds = null
                scope.launch {
                    engine.remove(ids, deleteFiles)
                    state.toast.show(Format.removedToastTitle(ids.size), Format.removedToastText(deleteFiles))
                    state.list.clearSelection()
                    if (state.detailsId in ids) {
                        state.closeDetails()
                    }
                }
            },
        )
    }

    state.trackersRequest?.let { request ->
        AddTrackersDialog(
            request = request,
            onDismiss = { state.trackersRequest = null },
            onConfirm = { urls, toAll ->
                state.trackersRequest = null
                engine.addTrackers(if (toAll) emptyList() else request.ids, urls)
                if (toAll) {
                    // "Add to every torrent" also means the torrents added later: they join the default trackers.
                    AppGraph.settings.update { current ->
                        val merged = (current.defaultTrackerList + urls).distinct()
                        current.copy(useDefaultTrackers = true, defaultTrackers = merged.joinToString("\n"))
                    }
                }
                state.toast.show(Format.trackersAddedToastTitle(urls.size), Format.trackersAddedToastText(toAll, request.torrentName))
            },
        )
    }
}
