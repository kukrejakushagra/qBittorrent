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

import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.text.InlineTextContent
import androidx.compose.foundation.text.appendInlineContent
import androidx.compose.material3.Icon
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.Placeholder
import androidx.compose.ui.text.PlaceholderVerticalAlign
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.buildAnnotatedString
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.sp
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format

// Text with speeds, such as "64% of 5.8 GB · ↓3.2 MB/s · 16 min left". Each arrow character of Format
// becomes a small arrow icon right before the number: down in the brand colour, up in the warning colour.
// Screen readers hear "Download speed" and "Upload speed" in place of the icons.

private const val DOWN_ICON = "speedDown"
private const val UP_ICON = "speedUp"

/** The words a screen reader says for the arrows. */
const val DOWNLOAD_SPEED = "Download speed"
const val UPLOAD_SPEED = "Upload speed"

/** Replaces the arrow characters of `text` with inline icons. Text without arrows stays as it is. */
fun speedAnnotated(text: String): AnnotatedString = buildAnnotatedString {
    for (char in text) {
        when (char) {
            Format.DOWN -> appendInlineContent(DOWN_ICON, "$DOWNLOAD_SPEED ")
            Format.UP -> appendInlineContent(UP_ICON, "$UPLOAD_SPEED ")
            else -> append(char)
        }
    }
}

/** The inline icons for speedAnnotated(). 12 sp suits small text. */
@Composable
fun speedIcons(size: TextUnit = 12.sp): Map<String, InlineTextContent> {
    val colors = StorrentTheme.colors
    return remember(colors.brand, colors.warning, size) {
        mapOf(
            DOWN_ICON to speedIcon(StorrentIcons.SpeedDown, colors.brand, size),
            UP_ICON to speedIcon(StorrentIcons.SpeedUp, colors.warning, size),
        )
    }
}

private fun speedIcon(icon: ImageVector, tint: Color, size: TextUnit) =
    InlineTextContent(Placeholder(size, size, PlaceholderVerticalAlign.TextCenter)) {
        // The text around it already says "Download speed" or "Upload speed".
        Icon(icon, contentDescription = null, tint = tint, modifier = Modifier.fillMaxSize())
    }

/** Text in which "↓" and "↑" show as the coloured speed arrows. */
@Composable
fun SpeedText(
    text: String,
    style: TextStyle,
    color: Color,
    modifier: Modifier = Modifier,
    maxLines: Int = Int.MAX_VALUE,
    overflow: TextOverflow = TextOverflow.Clip,
) {
    val annotated = remember(text) { speedAnnotated(text) }
    Text(
        annotated,
        style = style,
        color = color,
        modifier = modifier,
        maxLines = maxLines,
        overflow = overflow,
        inlineContent = speedIcons(),
    )
}
