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

package io.github.kukrejakushagra.storrent.ui.common

import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.PlainTooltip
import androidx.compose.material3.Text
import androidx.compose.material3.TooltipAnchorPosition
import androidx.compose.material3.TooltipBox
import androidx.compose.material3.TooltipDefaults
import androidx.compose.material3.rememberTooltipState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import kotlinx.coroutines.launch

// The small (i) next to a label whose explanation is not shown on the screen, as in the prototype.
// A tap shows the text in a bubble; a tap anywhere else hides it. Screen readers read the text with the label.

/** The info icon for the help text `text` of the label `title`. */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun InfoTip(title: String, text: String, modifier: Modifier = Modifier) {
    val state = rememberTooltipState(isPersistent = true)
    val colors = StorrentTheme.colors
    val scope = rememberCoroutineScope()
    TooltipBox(
        positionProvider = TooltipDefaults.rememberTooltipPositionProvider(TooltipAnchorPosition.Above),
        tooltip = {
            PlainTooltip(containerColor = colors.primary, contentColor = colors.primaryForeground) {
                Text(text, style = StorrentTheme.type.small)
            }
        },
        state = state,
        modifier = modifier,
    ) {
        Box(
            Modifier
                .size(32.dp)
                .clip(CircleShape)
                .clickable(role = Role.Button, onClickLabel = "Show help") { scope.launch { state.show() } }
                .semantics { contentDescription = "About \u201c$title\u201d: $text" },
            contentAlignment = Alignment.Center,
        ) {
            Icon(StorrentIcons.Info, contentDescription = null, tint = colors.mutedForeground, modifier = Modifier.size(16.dp))
        }
    }
}
