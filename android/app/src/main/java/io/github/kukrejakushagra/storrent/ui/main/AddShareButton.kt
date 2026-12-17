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

import androidx.activity.compose.BackHandler
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.Crossfade
import androidx.compose.animation.core.animateDpAsState
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.scaleIn
import androidx.compose.animation.scaleOut
import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Icon
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.TransformOrigin
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

// The one place to add a torrent or share files: a floating button in the bottom right corner.
// A tap opens three actions above it. "Add torrent" is a large filled pill; the two share actions are
// smaller outlined pills, so the two kinds look different at a glance.

/**
 * Draws the floating button over the list. `extended` shows the label "Add or share" (used while the list is
 * empty, where the button is the only call to action). `visible` is false while torrents are selected.
 * `small` makes it smaller while the list scrolls down, so it covers less of the cards.
 */
@Composable
fun BoxScope.AddShareButton(state: AppState, extended: Boolean, visible: Boolean, small: Boolean = false) {
    val platform = LocalPlatform.current
    var open by rememberSaveable { mutableStateOf(false) }
    val isOpen = open && visible
    BackHandler(enabled = isOpen) { open = false }

    // A light scrim: a tap outside the actions closes them.
    AnimatedVisibility(visible = isOpen, enter = fadeIn(), exit = fadeOut(), modifier = Modifier.matchParentSize()) {
        Box(
            Modifier
                .fillMaxSize()
                .background(StorrentTheme.colors.background.copy(alpha = 0.78f))
                .clickable(interactionSource = remember { MutableInteractionSource() }, indication = null) { open = false }
                .testTag("fab:scrim"),
        )
    }

    if (!visible) {
        return
    }
    Column(
        Modifier
            .align(Alignment.BottomEnd)
            .padding(end = Spacing.xl, bottom = Spacing.xl),
        horizontalAlignment = Alignment.End,
        verticalArrangement = Arrangement.spacedBy(Spacing.md),
    ) {
        AnimatedVisibility(
            visible = isOpen,
            enter = fadeIn() + scaleIn(initialScale = 0.9f, transformOrigin = TransformOrigin(1f, 1f)),
            exit = fadeOut() + scaleOut(targetScale = 0.9f, transformOrigin = TransformOrigin(1f, 1f)),
        ) {
            Column(horizontalAlignment = Alignment.End, verticalArrangement = Arrangement.spacedBy(Spacing.md)) {
                ShareAction("Share a folder", StorrentIcons.Folder) {
                    open = false
                    platform.pickShareItem(isFolder = true)
                }
                ShareAction("Share a file", StorrentIcons.File) {
                    open = false
                    platform.pickShareItem(isFolder = false)
                }
                AddAction {
                    open = false
                    state.openAdd()
                }
            }
        }
        MainFab(extended = extended && !isOpen, isOpen = isOpen, small = small && !isOpen, onClick = { open = !open })
    }
}

@Composable
private fun MainFab(extended: Boolean, isOpen: Boolean, small: Boolean, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    val size by animateDpAsState(if (small) 44.dp else 56.dp, label = "fab size")
    Surface(
        onClick = onClick,
        shape = CircleShape,
        color = colors.brand,
        contentColor = colors.brandForeground,
        // Flat, without a shadow, as in the prototype.
        shadowElevation = 0.dp,
        modifier = Modifier
            .heightIn(min = size)
            .semantics { contentDescription = if (isOpen) "Close" else "Add or share" }
            .testTag("fab"),
    ) {
        Row(
            Modifier
                .height(size)
                .then(if (extended) Modifier.padding(horizontal = 20.dp) else Modifier.width(size)),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.Center,
        ) {
            Crossfade(targetState = isOpen, label = "fab icon") { showClose ->
                Icon(
                    if (showClose) StorrentIcons.Close else StorrentIcons.Add,
                    contentDescription = null,
                    modifier = Modifier.size(if (small) 20.dp else 24.dp),
                )
            }
            if (extended) {
                Spacer(Modifier.width(Spacing.sm))
                Text("Add or share", style = StorrentTheme.type.title)
            }
        }
    }
}

/** "Add torrent": the main action, filled with the brand colour and larger than the share actions. */
@Composable
private fun AddAction(onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    ActionPill(
        text = "Add torrent",
        icon = StorrentIcons.Add,
        onClick = onClick,
        fill = colors.brand,
        ink = colors.brandForeground,
        border = null,
        height = 52,
        tag = "fab:add",
    )
}

/** "Share a file" and "Share a folder": outlined, smaller, in the text colour. */
@Composable
private fun ShareAction(text: String, icon: ImageVector, onClick: () -> Unit) {
    val colors = StorrentTheme.colors
    ActionPill(
        text = text,
        icon = icon,
        onClick = onClick,
        fill = colors.background,
        ink = colors.foreground,
        border = BorderStroke(1.dp, colors.border),
        height = 44,
        tag = if (icon == StorrentIcons.Folder) "fab:shareFolder" else "fab:shareFile",
    )
}

@Composable
private fun ActionPill(
    text: String,
    icon: ImageVector,
    onClick: () -> Unit,
    fill: Color,
    ink: Color,
    border: BorderStroke?,
    height: Int,
    tag: String,
) {
    Surface(
        onClick = onClick,
        shape = CircleShape,
        color = fill,
        contentColor = ink,
        border = border,
        shadowElevation = 3.dp,
        modifier = Modifier
            .heightIn(min = 48.dp)
            .testTag(tag),
    ) {
        Row(
            Modifier
                .height(height.dp)
                .padding(horizontal = if (height > 48) 22.dp else 18.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Icon(icon, contentDescription = null, modifier = Modifier.size(if (height > 48) 20.dp else 18.dp))
            Spacer(Modifier.width(Spacing.sm))
            Text(text, style = if (height > 48) StorrentTheme.type.title else StorrentTheme.type.bodyMedium)
        }
    }
}
