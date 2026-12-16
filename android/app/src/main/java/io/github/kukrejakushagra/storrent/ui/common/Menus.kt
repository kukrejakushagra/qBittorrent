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

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.MenuDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.DpOffset
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

// Menus in the sTorrent look: the background colour, a thin border, 12 dp corners and a soft shadow
// (menus, dialogs and the toast are the only things with a shadow, as on the desktop).

@Composable
fun StorrentMenu(
    expanded: Boolean,
    onDismissRequest: () -> Unit,
    modifier: Modifier = Modifier,
    offset: DpOffset = DpOffset(0.dp, 0.dp),
    content: @Composable ColumnScope.() -> Unit,
) {
    val colors = StorrentTheme.colors
    DropdownMenu(
        expanded = expanded,
        onDismissRequest = onDismissRequest,
        modifier = modifier.widthIn(min = 200.dp),
        offset = offset,
        shape = RoundedCornerShape(12.dp),
        containerColor = colors.background,
        tonalElevation = 0.dp,
        shadowElevation = 8.dp,
        border = BorderStroke(1.dp, colors.border),
        content = content,
    )
}

/**
 * One menu entry. `destructive` paints it in the error colour, for "Remove". `checked` shows a tick and semibold text.
 * `checkAtStart` puts the tick where the icon goes (a blank space when not checked), so the entry lines up with
 * entries that have icons.
 */
@Composable
fun StorrentMenuItem(
    text: String,
    onClick: () -> Unit,
    enabled: Boolean = true,
    destructive: Boolean = false,
    checked: Boolean = false,
    icon: ImageVector? = null,
    checkAtStart: Boolean = false,
) {
    val colors = StorrentTheme.colors
    val ink = if (destructive) colors.destructiveText else colors.foreground
    DropdownMenuItem(
        text = {
            val style = StorrentTheme.type.body
            Text(text, style = if (checked) style.copy(fontWeight = FontWeight.SemiBold) else style)
        },
        onClick = onClick,
        enabled = enabled,
        leadingIcon = when {
            checkAtStart -> {
                {
                    if (checked) {
                        Icon(StorrentIcons.Check, contentDescription = "Selected", tint = colors.brand, modifier = Modifier.size(18.dp))
                    } else {
                        Spacer(Modifier.size(18.dp))
                    }
                }
            }
            icon != null -> {
                { Icon(icon, contentDescription = null, modifier = Modifier.size(18.dp)) }
            }
            else -> null
        },
        trailingIcon = if (checked && !checkAtStart) {
            { Icon(StorrentIcons.Check, contentDescription = "Selected", modifier = Modifier.size(18.dp)) }
        } else {
            null
        },
        colors = MenuDefaults.itemColors(
            textColor = ink,
            leadingIconColor = ink,
            trailingIconColor = colors.brand,
            disabledTextColor = colors.mutedForeground,
            disabledLeadingIconColor = colors.mutedForeground,
        ),
        contentPadding = MenuDefaults.DropdownMenuItemContentPadding,
    )
}

/** A small muted heading inside a menu, for example "Sort by". */
@Composable
fun StorrentMenuHeading(text: String) {
    Text(
        text,
        style = StorrentTheme.type.small,
        color = StorrentTheme.colors.mutedForeground,
        modifier = Modifier.padding(horizontal = Spacing.lg, vertical = Spacing.sm),
    )
}

@Composable
fun StorrentMenuDivider() {
    HorizontalDivider(modifier = Modifier.padding(vertical = Spacing.xs), color = StorrentTheme.colors.border)
}
