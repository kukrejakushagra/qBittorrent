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
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.paneTitle
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Dialog
import androidx.compose.ui.window.DialogProperties
import io.github.kukrejakushagra.storrent.ui.TrackersRequest
import io.github.kukrejakushagra.storrent.ui.common.CheckboxRow
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.TextArea
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

// The Remove and Add trackers dialogs (desktop sections 7.10 and 7.11).

/** A dialog in the sTorrent look: 24 dp corners, a title, a text, the content and the buttons at the end. */
@Composable
fun StorrentDialog(
    title: String,
    text: String,
    onDismiss: () -> Unit,
    buttons: @Composable () -> Unit,
    content: @Composable ColumnScope.() -> Unit = {},
) {
    Dialog(onDismissRequest = onDismiss, properties = DialogProperties(usePlatformDefaultWidth = false)) {
        Surface(
            shape = RoundedCornerShape(Radius.pane),
            color = StorrentTheme.colors.background,
            shadowElevation = 12.dp,
            border = BorderStroke(1.dp, StorrentTheme.colors.border),
            modifier = Modifier
                .padding(Spacing.xl)
                .widthIn(max = 480.dp)
                .fillMaxWidth()
                .semantics { paneTitle = title },
        ) {
            Column(Modifier.padding(Spacing.xl), verticalArrangement = Arrangement.spacedBy(Spacing.md)) {
                Text(title, style = StorrentTheme.type.title, color = StorrentTheme.colors.foreground, modifier = Modifier.semantics { heading() })
                Text(text, style = StorrentTheme.type.body, color = StorrentTheme.colors.mutedForeground)
                content()
                FlowRow(
                    modifier = Modifier.fillMaxWidth().padding(top = Spacing.xs),
                    horizontalArrangement = Arrangement.spacedBy(Spacing.sm, Alignment.End),
                    verticalArrangement = Arrangement.spacedBy(Spacing.sm),
                ) {
                    buttons()
                }
            }
        }
    }
}

/**
 * "Remove this torrent?" or "Remove 3 torrents?". "Also delete the downloaded files" is off by default.
 * `onConfirm` gets true when the files are to be deleted.
 */
@Composable
fun RemoveDialog(count: Int, firstName: String, onDismiss: () -> Unit, onConfirm: (Boolean) -> Unit) {
    var deleteFiles by remember { mutableStateOf(false) }
    StorrentDialog(
        title = Format.removeTitle(count),
        text = Format.removeDescription(count, firstName, deleteFiles),
        onDismiss = onDismiss,
        buttons = {
            PillButton("Cancel", onClick = onDismiss, style = PillStyle.Outline)
            PillButton(Format.removeConfirmText(deleteFiles), onClick = { onConfirm(deleteFiles) }, style = PillStyle.Destructive)
        },
    ) {
        CheckboxRow(
            checked = deleteFiles,
            onCheckedChange = { deleteFiles = it },
            label = "Also delete the downloaded files",
            hint = "Leave this off to keep the files on your disk.",
        )
    }
}

/** "Add trackers" for one torrent or for every torrent. `onConfirm` gets the addresses and "Add to every torrent". */
@Composable
fun AddTrackersDialog(request: TrackersRequest, onDismiss: () -> Unit, onConfirm: (List<String>, Boolean) -> Unit) {
    var text by remember { mutableStateOf("") }
    var toAll by remember { mutableStateOf(request.toAllTorrents) }
    val parsed = Format.parseTrackerLines(text)
    StorrentDialog(
        title = "Add trackers",
        text = Format.addTrackersDescription(toAll, request.torrentName),
        onDismiss = onDismiss,
        buttons = {
            PillButton("Cancel", onClick = onDismiss, style = PillStyle.Outline)
            PillButton(
                Format.trackerConfirmText(parsed.lines.size),
                onClick = { onConfirm(parsed.lines, toAll) },
                enabled = parsed.isValid,
            )
        },
    ) {
        Column(verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
            TextArea(value = text, onValueChange = { text = it }, label = "Tracker addresses", isError = parsed.firstInvalidLine > 0)
            if (parsed.firstInvalidLine > 0) {
                Text(Format.trackerErrorText(parsed.firstInvalidLine), style = StorrentTheme.type.small, color = StorrentTheme.colors.destructiveText)
            } else {
                Text(
                    "One address per line. They start with udp://, http://, https:// or wss://.",
                    style = StorrentTheme.type.small,
                    color = StorrentTheme.colors.mutedForeground,
                )
            }
        }
        if (request.ids.isNotEmpty()) {
            CheckboxRow(
                checked = toAll,
                onCheckedChange = { toAll = it },
                label = "Add to every torrent",
                hint = "Also added to each torrent you add later.",
            )
        }
    }
}
