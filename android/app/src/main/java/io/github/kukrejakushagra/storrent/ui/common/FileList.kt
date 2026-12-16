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

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.combinedClickable
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.rotate
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.state.ToggleableState
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.kukrejakushagra.storrent.engine.FilePriority
import io.github.kukrejakushagra.storrent.ui.main.tabular
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.FileKind
import io.github.kukrejakushagra.storrent.util.FileSelection
import io.github.kukrejakushagra.storrent.util.Format
import io.github.kukrejakushagra.storrent.util.Tick

// The rows of the folder view of the files, shared by the Files tab and the Add sheet:
// the folder row, the file row and the breadcrumb of the one-folder view.

/** What shows at the end of a row. */
enum class RowTrailing {
    None,

    /** "›": the one-folder view opens the folder. */
    Open,

    /** "˅" of a closed folder in the tree view. */
    Closed,

    /** "˄" of an open folder in the tree view. */
    Expanded,
}

/** How far each level of the tree is indented. The guide line of a level runs under the check box of its folder. */
private val TREE_INDENT = 28.dp
private val GUIDE_X = 24.dp
private const val SKIPPED_ALPHA = 0.45f

/**
 * One row of the folder view. `kind` null makes it a folder row.
 * `line` is the text after the badge, without the status; `status` "Done" gets a check in the success colour.
 * `progress` draws the thin bar while the row is partly downloaded.
 */
@Composable
fun FileListRow(
    name: String,
    kind: FileKind?,
    tick: Tick,
    onTick: () -> Unit,
    line: String,
    onClick: () -> Unit,
    onClickLabel: String,
    modifier: Modifier = Modifier,
    status: String? = null,
    badge: FilePriority? = FilePriority.Normal,
    progress: Float? = null,
    tone: ProgressTone = ProgressTone.Brand,
    trailing: RowTrailing = RowTrailing.None,
    depth: Int = 0,
    highlighted: Boolean = false,
    onLongClick: (() -> Unit)? = null,
    onLongClickLabel: String? = null,
    menu: @Composable () -> Unit = {},
) {
    val colors = StorrentTheme.colors
    val shape = RoundedCornerShape(12.dp)
    val skipped = tick == Tick.Off
    val guide = colors.border
    Box(
        modifier
            .fillMaxWidth()
            .drawBehind { drawGuides(depth, guide) }
            .padding(start = TREE_INDENT * depth),
    ) {
        Row(
            Modifier
                .fillMaxWidth()
                .heightIn(min = 52.dp)
                .clip(shape)
                .background(if (highlighted) colors.secondary else Color.Transparent)
                .combinedClickable(
                    onClickLabel = onClickLabel,
                    role = Role.Button,
                    onLongClick = onLongClick,
                    onLongClickLabel = onLongClickLabel,
                    onClick = onClick,
                )
                .padding(end = Spacing.sm),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            StorrentTriStateCheckbox(
                state = when (tick) {
                    Tick.On -> ToggleableState.On
                    Tick.Off -> ToggleableState.Off
                    Tick.Some -> ToggleableState.Indeterminate
                },
                onClick = onTick,
                modifier = Modifier.semantics { contentDescription = if (kind == null) "Download the folder $name" else "Download $name" },
            )
            Box(Modifier.alpha(if (skipped) SKIPPED_ALPHA else 1f)) {
                if (kind == null) FolderTile() else FileTile(kind)
            }
            Column(
                Modifier
                    .weight(1f)
                    .padding(start = Spacing.md, top = 6.dp, bottom = 6.dp),
            ) {
                Text(
                    name,
                    style = StorrentTheme.type.bodyMedium,
                    color = colors.foreground,
                    maxLines = 2,
                    overflow = TextOverflow.Ellipsis,
                    modifier = Modifier.alpha(if (skipped) SKIPPED_ALPHA else 1f),
                )
                Row(verticalAlignment = Alignment.CenterVertically) {
                    PriorityBadge(badge)
                    val small = StorrentTheme.type.small.tabular()
                    Text(
                        if (status == null) line else line + Format.SEPARATOR,
                        style = small,
                        color = colors.mutedForeground,
                        maxLines = 1,
                    )
                    if (status == "Done") {
                        Icon(StorrentIcons.Check, contentDescription = null, tint = colors.success, modifier = Modifier.size(13.dp))
                        Text(" Done", style = small, color = colors.success, maxLines = 1)
                    } else if (status != null) {
                        Text(status, style = small, color = colors.mutedForeground, maxLines = 1)
                    }
                }
                if ((progress != null) && !skipped && (progress > 0f) && (progress < FileSelection.DONE)) {
                    ProgressBar(progress = progress, tone = tone, height = 3.dp, modifier = Modifier.padding(top = 5.dp))
                }
            }
            when (trailing) {
                RowTrailing.None -> Unit
                RowTrailing.Open -> Icon(StorrentIcons.ChevronRight, contentDescription = null, tint = colors.mutedForeground, modifier = Modifier.size(18.dp))
                RowTrailing.Closed, RowTrailing.Expanded -> Icon(
                    StorrentIcons.ChevronDown,
                    contentDescription = null,
                    tint = colors.mutedForeground,
                    modifier = Modifier
                        .size(18.dp)
                        .rotate(if (trailing == RowTrailing.Expanded) 180f else 0f),
                )
            }
        }
        menu()
    }
}

/** The vertical lines that show which folder a row is in: one per level, under the check box of that folder. */
private fun DrawScope.drawGuides(depth: Int, color: Color) {
    val stroke = 1.5.dp.toPx()
    // A little past the row, so the lines join over the gaps between rows.
    val extra = 2.dp.toPx()
    for (level in 0 until depth) {
        val x = (TREE_INDENT * level + GUIDE_X).toPx()
        drawLine(color, Offset(x, -extra), Offset(x, size.height + extra), strokeWidth = stroke)
    }
}

/** "High", "First" (brand text on the soft brand colour) or "Mixed" (outlined, muted). Nothing for Normal. */
@Composable
private fun PriorityBadge(priority: FilePriority?) {
    val text = Format.priorityBadge(priority) ?: return
    val description = Format.priorityBadgeDescription(priority).orEmpty()
    val colors = StorrentTheme.colors
    val mixed = priority == null
    Text(
        text,
        style = StorrentTheme.type.small.copy(fontSize = 11.sp, fontWeight = FontWeight.SemiBold),
        color = if (mixed) colors.mutedForeground else colors.brand,
        maxLines = 1,
        modifier = Modifier
            .padding(end = 6.dp)
            .clip(CircleShape)
            .then(if (mixed) Modifier.border(1.dp, colors.border, CircleShape) else Modifier.background(colors.brandSoft))
            .padding(horizontal = 7.dp)
            .semantics { contentDescription = description },
    )
}

/** A rounded square with a folder, in the brand colour. */
@Composable
fun FolderTile(modifier: Modifier = Modifier) {
    Tile(StorrentIcons.Folder, StorrentTheme.colors.brandSoft, StorrentTheme.colors.brand, modifier)
}

/** A rounded square with the icon of the kind of file, in the colour of that kind. */
@Composable
fun FileTile(kind: FileKind, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    when (kind) {
        FileKind.Video -> Tile(StorrentIcons.FileVideo, colors.warningSoft, colors.warning, modifier)
        FileKind.Image -> Tile(StorrentIcons.FileImage, colors.secondary, colors.success, modifier)
        FileKind.Audio -> Tile(StorrentIcons.FileAudio, colors.brandSoft, colors.brand, modifier)
        FileKind.Document -> Tile(StorrentIcons.FileDoc, colors.destructiveSoft, colors.destructiveText, modifier)
        FileKind.Code -> Tile(StorrentIcons.FileCode, colors.secondary, colors.mutedForeground, modifier)
        FileKind.Archive -> Tile(StorrentIcons.FileArchive, colors.secondary, colors.mutedForeground, modifier)
        FileKind.Other -> Tile(StorrentIcons.File, colors.secondary, colors.mutedForeground, modifier)
    }
}

@Composable
private fun Tile(icon: ImageVector, fill: Color, ink: Color, modifier: Modifier, size: Dp = 34.dp) {
    Box(
        modifier
            .size(size)
            .clip(RoundedCornerShape(10.dp))
            .background(fill),
        contentAlignment = Alignment.Center,
    ) {
        Icon(icon, contentDescription = null, tint = ink, modifier = Modifier.size(17.dp))
    }
}

/**
 * The breadcrumb of the one-folder view: `[folder] Torrent name` at the top, and inside a folder
 * `[up] Torrent name › Folder › Sub` with every part but the last one tappable. `more` is the ⋮ at its end.
 */
@Composable
fun FolderBreadcrumb(
    rootName: String,
    path: String,
    onOpen: (String) -> Unit,
    modifier: Modifier = Modifier,
    more: (@Composable () -> Unit)? = null,
) {
    val colors = StorrentTheme.colors
    val parts = if (path.isEmpty()) emptyList() else path.split('/')
    Row(modifier.fillMaxWidth().heightIn(min = 40.dp), verticalAlignment = Alignment.CenterVertically) {
        if (parts.isEmpty()) {
            Icon(
                StorrentIcons.Folder,
                contentDescription = null,
                tint = colors.mutedForeground,
                modifier = Modifier.padding(end = Spacing.sm).size(16.dp),
            )
        } else {
            IconButton(onClick = { onOpen(parts.dropLast(1).joinToString("/")) }, modifier = Modifier.size(40.dp)) {
                Icon(StorrentIcons.Back, contentDescription = "Up one folder", tint = colors.foreground, modifier = Modifier.size(18.dp))
            }
        }
        FlowRow(Modifier.weight(1f), itemVerticalAlignment = Alignment.CenterVertically) {
            Crumb(rootName, isCurrent = parts.isEmpty(), onClick = { onOpen("") })
            parts.forEachIndexed { index, part ->
                Text("\u203a", style = StorrentTheme.type.small, color = colors.mutedForeground, modifier = Modifier.padding(horizontal = 2.dp))
                Crumb(part, isCurrent = index == parts.lastIndex, onClick = { onOpen(parts.take(index + 1).joinToString("/")) })
            }
        }
        more?.invoke()
    }
}

@Composable
private fun Crumb(text: String, isCurrent: Boolean, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    val style = StorrentTheme.type.small
    if (isCurrent) {
        Text(
            text,
            style = style.copy(fontWeight = FontWeight.Medium),
            color = colors.foreground,
            modifier = Modifier.padding(vertical = 6.dp, horizontal = 2.dp),
        )
    } else {
        Text(
            text,
            style = style,
            color = colors.brand,
            modifier = Modifier
                .clip(RoundedCornerShape(6.dp))
                .clickable(role = Role.Button, onClick = onClick)
                .padding(vertical = 6.dp, horizontal = 4.dp),
        )
    }
}
