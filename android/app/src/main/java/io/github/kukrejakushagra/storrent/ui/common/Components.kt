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
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.engine.SimpleState
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

// Small building blocks that every screen uses, so the screens look the same.
// Pills are 40 dp high (32 dp for Small); touch targets stay at least 48 dp through Material's minimum size.

enum class PillStyle {
    /** Dark fill: the main action of a screen or dialog. */
    Primary,

    /** Teal fill: download, share. */
    Brand,

    /** Outline: second actions such as "Cancel". */
    Outline,

    /** Text only. */
    Ghost,

    /** Red fill: remove, delete. */
    Destructive,
}

@Composable
fun PillButton(
    text: String,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    style: PillStyle = PillStyle.Primary,
    enabled: Boolean = true,
    small: Boolean = false,
    icon: ImageVector? = null,
) {
    val colors = StorrentTheme.colors
    val height = if (small) 32.dp else 40.dp
    val padding = PaddingValues(horizontal = if (small) Spacing.md else Spacing.lg)
    val content: @Composable RowScope.() -> Unit = {
        if (icon != null) {
            Icon(icon, contentDescription = null, modifier = Modifier.size(16.dp))
            Box(Modifier.width(Spacing.sm))
        }
        Text(text, style = if (small) StorrentTheme.type.small else StorrentTheme.type.bodyMedium, maxLines = 1)
    }
    val shape = CircleShape
    when (style) {
        PillStyle.Outline -> OutlinedButton(
            onClick = onClick,
            enabled = enabled,
            modifier = modifier.heightIn(min = height),
            shape = shape,
            contentPadding = padding,
            border = BorderStroke(1.dp, colors.border),
            colors = ButtonDefaults.outlinedButtonColors(contentColor = colors.foreground),
            content = content,
        )
        PillStyle.Ghost -> TextButton(
            onClick = onClick,
            enabled = enabled,
            modifier = modifier.heightIn(min = height),
            shape = shape,
            contentPadding = padding,
            colors = ButtonDefaults.textButtonColors(contentColor = colors.foreground),
            content = content,
        )
        else -> {
            val (fill, onFill) = when (style) {
                PillStyle.Brand -> colors.brand to colors.brandForeground
                PillStyle.Destructive -> colors.destructive to colors.destructiveForeground
                else -> colors.primary to colors.primaryForeground
            }
            Button(
                onClick = onClick,
                enabled = enabled,
                modifier = modifier.heightIn(min = height),
                shape = shape,
                contentPadding = padding,
                colors = ButtonDefaults.buttonColors(
                    containerColor = fill,
                    contentColor = onFill,
                    disabledContainerColor = colors.secondary,
                    disabledContentColor = colors.mutedForeground,
                ),
                content = content,
            )
        }
    }
}

/** A 40 dp round icon button. `description` is read by screen readers. */
@Composable
fun RoundIconButton(icon: ImageVector, description: String, onClick: () -> Unit, modifier: Modifier = Modifier, enabled: Boolean = true) {
    IconButton(onClick = onClick, enabled = enabled, modifier = modifier) {
        Icon(icon, contentDescription = description, tint = StorrentTheme.colors.foreground, modifier = Modifier.size(20.dp))
    }
}

enum class ProgressTone {
    Brand,
    Success,
    Warning,
    Danger,
    Muted,
}

fun progressTone(state: SimpleState): ProgressTone = when (state) {
    SimpleState.Seeding -> ProgressTone.Success
    SimpleState.Stalled -> ProgressTone.Warning
    SimpleState.Error -> ProgressTone.Danger
    SimpleState.Paused, SimpleState.Queued -> ProgressTone.Muted
    else -> ProgressTone.Brand
}

@Composable
fun toneColor(tone: ProgressTone): Color = when (tone) {
    ProgressTone.Brand -> StorrentTheme.colors.brand
    ProgressTone.Success -> StorrentTheme.colors.success
    ProgressTone.Warning -> StorrentTheme.colors.warning
    ProgressTone.Danger -> StorrentTheme.colors.destructive
    ProgressTone.Muted -> StorrentTheme.colors.mutedForeground
}

/** A round-ended bar, 6 dp high in rows. `progress` null draws a moving bar (for "Getting torrent details"). */
@Composable
fun ProgressBar(progress: Float?, tone: ProgressTone, modifier: Modifier = Modifier, height: Dp = 6.dp) {
    val color = toneColor(tone)
    val track = StorrentTheme.colors.secondary
    val barModifier = modifier
        .fillMaxWidth()
        .height(height)
        .clip(CircleShape)
    val gradient = StorrentTheme.colors.downloadGradient
    if (progress == null) {
        LinearProgressIndicator(modifier = barModifier, color = color, trackColor = track, strokeCap = StrokeCap.Round, gapSize = 0.dp)
    } else if ((tone == ProgressTone.Brand) && (gradient.size >= 2)) {
        // Downloading: a light-to-deep blue gradient over the filled part, as in the prototype.
        val fraction = progress.coerceIn(0f, 1f)
        Box(barModifier.background(track)) {
            if (fraction > 0f) {
                Box(
                    Modifier
                        .fillMaxHeight()
                        .fillMaxWidth(fraction)
                        .clip(CircleShape)
                        .background(Brush.horizontalGradient(gradient)),
                )
            }
        }
    } else {
        LinearProgressIndicator(
            progress = { progress.coerceIn(0f, 1f) },
            modifier = barModifier,
            color = color,
            trackColor = track,
            strokeCap = StrokeCap.Round,
            gapSize = 0.dp,
            drawStopIndicator = {},
        )
    }
}

enum class BannerTone {
    Warning,
    Error,
    Info,
}

/** A compact banner: a title, a sentence, and optional buttons under it. */
@Composable
fun Banner(
    title: String,
    text: String,
    tone: BannerTone,
    modifier: Modifier = Modifier,
    detail: String? = null,
    actions: @Composable RowScope.() -> Unit = {},
) {
    val colors = StorrentTheme.colors
    val (fill, titleColor) = when (tone) {
        BannerTone.Warning -> colors.warningSoft to colors.warning
        BannerTone.Error -> colors.destructiveSoft to colors.destructiveText
        BannerTone.Info -> colors.brandSoft to colors.foreground
    }
    Column(
        modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(Radius.row))
            .background(fill)
            .padding(Spacing.md),
        verticalArrangement = Arrangement.spacedBy(Spacing.xs),
    ) {
        Text(title, style = StorrentTheme.type.bodyMedium, color = titleColor)
        Text(text, style = StorrentTheme.type.small, color = colors.foreground)
        if (!detail.isNullOrEmpty()) {
            Text(detail, style = StorrentTheme.type.small, color = colors.mutedForeground)
        }
        Row(horizontalArrangement = Arrangement.spacedBy(Spacing.sm), content = actions)
    }
}

/** A soft rounded label, for example the state badge "Seeding". */
@Composable
fun Badge(text: String, tone: ProgressTone, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    val (fill, ink) = when (tone) {
        ProgressTone.Brand -> colors.brandSoft to colors.foreground
        ProgressTone.Success -> colors.secondary to colors.success
        ProgressTone.Warning -> colors.warningSoft to colors.warning
        ProgressTone.Danger -> colors.destructiveSoft to colors.destructiveText
        ProgressTone.Muted -> colors.secondary to colors.mutedForeground
    }
    Text(
        text,
        style = StorrentTheme.type.small,
        color = ink,
        modifier = modifier
            .clip(CircleShape)
            .background(fill)
            .padding(horizontal = Spacing.sm, vertical = 2.dp),
    )
}

/**
 * A row of choices where one is selected, for example the theme "System, Light, Dark, Sepia".
 * `compact` makes it lower and only as wide as its words, for a control beside a label.
 */
@Composable
fun <T> SegmentedControl(
    options: List<T>,
    selected: T,
    label: (T) -> String,
    onSelect: (T) -> Unit,
    modifier: Modifier = Modifier,
    compact: Boolean = false,
) {
    val colors = StorrentTheme.colors
    Row(
        modifier
            .clip(CircleShape)
            .background(colors.secondary)
            .padding(3.dp),
        horizontalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        options.forEach { option ->
            val isSelected = option == selected
            Box(
                Modifier
                    .then(if (compact) Modifier else Modifier.weight(1f))
                    .heightIn(min = if (compact) 30.dp else 36.dp)
                    .clip(CircleShape)
                    .background(if (isSelected) colors.background else Color.Transparent)
                    .then(if (isSelected) Modifier.border(1.dp, colors.border, CircleShape) else Modifier)
                    .semantics { this.selected = isSelected }
                    .clickable(role = Role.RadioButton) { onSelect(option) }
                    .then(if (compact) Modifier.padding(horizontal = 10.dp) else Modifier),
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    label(option),
                    style = StorrentTheme.type.small,
                    color = if (isSelected) colors.foreground else colors.mutedForeground,
                    textAlign = TextAlign.Center,
                    maxLines = 1,
                )
            }
        }
    }
}
