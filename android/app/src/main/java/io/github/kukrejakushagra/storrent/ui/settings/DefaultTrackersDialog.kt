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

package io.github.kukrejakushagra.storrent.ui.settings

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.res.stringResource
import io.github.kukrejakushagra.storrent.DefaultTrackers
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.TextArea
import io.github.kukrejakushagra.storrent.ui.main.StorrentDialog
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

/** Edits the default trackers: one address per line. "Use the built-in list" puts back the list of a new installation. */
@Composable
internal fun DefaultTrackersDialog(current: String, onDismiss: () -> Unit, onSave: (String) -> Unit) {
    var text by remember { mutableStateOf(current) }
    val parsed = Format.parseTrackerLines(text)
    StorrentDialog(
        title = stringResource(R.string.settings_default_trackers),
        text = stringResource(R.string.settings_default_trackers_text),
        onDismiss = onDismiss,
        buttons = {
            PillButton(stringResource(R.string.settings_default_trackers_reset), onClick = { text = DefaultTrackers.TEXT }, style = PillStyle.Ghost)
            PillButton(stringResource(R.string.settings_default_trackers_cancel), onClick = onDismiss, style = PillStyle.Outline)
            PillButton(
                stringResource(R.string.settings_default_trackers_save),
                onClick = { onSave(parsed.lines.joinToString("\n")) },
                enabled = parsed.firstInvalidLine == 0,
            )
        },
    ) {
        Column(verticalArrangement = Arrangement.spacedBy(Spacing.xs)) {
            val label = stringResource(R.string.settings_default_trackers_field)
            TextArea(value = text, onValueChange = { text = it }, label = label, minLines = 6, isError = parsed.firstInvalidLine > 0)
            if (parsed.firstInvalidLine > 0) {
                Text(Format.trackerErrorText(parsed.firstInvalidLine), style = StorrentTheme.type.small, color = StorrentTheme.colors.destructiveText)
            } else {
                Text(stringResource(R.string.settings_default_trackers_field_hint), style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
            }
        }
    }
}
