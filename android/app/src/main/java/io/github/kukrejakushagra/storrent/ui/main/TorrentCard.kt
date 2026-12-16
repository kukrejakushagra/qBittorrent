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

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.ui.common.ProgressBar
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.SpeedText
import io.github.kukrejakushagra.storrent.ui.common.StorrentCheckbox
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenu
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuDivider
import io.github.kukrejakushagra.storrent.ui.common.StorrentMenuItem
import io.github.kukrejakushagra.storrent.ui.common.progressTone
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

/** Numbers that change use tabular figures, so the text does not jump. */
fun TextStyle.tabular(): TextStyle = copy(fontFeatureSettings = "tnum")

/**
 * One torrent in the list: the name, the status line, the file-match line and the progress bar,
 * with a pause or resume button and the torrent menu on the right.
 */
@Composable
fun TorrentCard(
    row: ListRow,
    offline: Boolean,
    isOpen: Boolean,
    isSelecting: Boolean,
    isSelected: Boolean,
    actions: TorrentActions,
    onClick: () -> Unit,
    onLongClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val colors = StorrentTheme.colors
    val torrent = row.torrent
    val shape = RoundedCornerShape(Radius.card)
    val highlighted = isOpen || isSelected
    Row(
        modifier
            .fillMaxWidth()
            .testTag("torrent:${torrent.id}")
            .semantics { selected = highlighted }
            .clip(shape)
            .background(if (highlighted) colors.accent else colors.background)
            .border(1.dp, if (isSelected) colors.primary else colors.border, shape)
            .combinedClickable(
                onClickLabel = if (isSelecting) "Select" else "Open details",
                onLongClickLabel = "Select",
                onLongClick = onLongClick,
                onClick = onClick,
            )
            .padding(start = if (isSelecting) Spacing.xs else Spacing.lg, top = Spacing.md, bottom = Spacing.md, end = Spacing.xs),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        if (isSelecting) {
            StorrentCheckbox(checked = isSelected, onCheckedChange = { onClick() })
        }
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            Text(
                torrent.name,
                style = StorrentTheme.type.bodyMedium,
                color = colors.foreground,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
            SpeedText(
                Format.statusLine(torrent, offline),
                style = StorrentTheme.type.small.tabular(),
                color = if (torrent.state == SimpleState.Error) colors.destructiveText else colors.mutedForeground,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
            if (row.fileNote.isNotEmpty()) {
                Text(row.fileNote, style = StorrentTheme.type.small, color = colors.brand, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
            Spacer(Modifier.height(Spacing.sm))
            ProgressBar(
                progress = if (torrent.state == SimpleState.FetchingMetadata) null else torrent.progress,
                tone = progressTone(torrent.state),
            )
        }
        Spacer(Modifier.width(Spacing.xs))
        val running = Format.isRunning(torrent.state)
        RoundIconButton(
            icon = if (running) StorrentIcons.Pause else StorrentIcons.Play,
            description = if (running) "Pause" else "Resume",
            onClick = { actions.toggle(torrent) },
        )
        TorrentMenuButton(torrent, actions)
    }
}

/** The "More" button of a card and its menu. */
@Composable
fun TorrentMenuButton(torrent: TorrentSnapshot, actions: TorrentActions) {
    var open by remember { mutableStateOf(false) }
    Box {
        RoundIconButton(StorrentIcons.More, "Torrent menu", onClick = { open = true })
        TorrentMenu(torrent, actions, expanded = open, onDismiss = { open = false })
    }
}

@Composable
fun TorrentMenu(torrent: TorrentSnapshot, actions: TorrentActions, expanded: Boolean, onDismiss: () -> Unit) {
    fun run(action: () -> Unit): () -> Unit = {
        onDismiss()
        action()
    }
    StorrentMenu(expanded = expanded, onDismissRequest = onDismiss) {
        val running = Format.isRunning(torrent.state)
        StorrentMenuItem(if (running) "Pause" else "Resume", run { actions.toggle(torrent) }, icon = if (running) StorrentIcons.Pause else StorrentIcons.Play)
        StorrentMenuItem("Open folder", run { actions.openFolder(torrent) }, icon = StorrentIcons.Folder)
        StorrentMenuItem("Copy magnet link", run { actions.copyMagnet(torrent) }, icon = StorrentIcons.Link)
        StorrentMenuItem("Send magnet link", run { actions.sendMagnet(torrent) }, icon = StorrentIcons.Send)
        StorrentMenuItem("Share", run { actions.share(torrent) }, icon = StorrentIcons.Upload)
        StorrentMenuItem("Copy name", run { actions.copyName(torrent) }, icon = StorrentIcons.Copy)
        StorrentMenuDivider()
        StorrentMenuItem("Add trackers", run { actions.addTrackers(torrent) }, icon = StorrentIcons.Add)
        if (Format.canAskForPeers(torrent.state)) {
            StorrentMenuItem("Ask trackers for peers now", run { actions.askForPeers(torrent) }, icon = StorrentIcons.Wifi)
        }
        StorrentMenuItem("Check files again", run { actions.checkFilesAgain(torrent) }, icon = StorrentIcons.Refresh)
        StorrentMenuDivider()
        StorrentMenuItem("Remove", run { actions.remove(listOf(torrent.id)) }, destructive = true, icon = StorrentIcons.Trash)
    }
}
