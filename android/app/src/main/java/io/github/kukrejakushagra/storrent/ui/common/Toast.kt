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

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextDecoration
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import kotlinx.coroutines.delay

/**
 * One short title and an optional second line, shown at the bottom for about 2.6 seconds.
 * A toast with an action (for example "Undo") shows for about 6 seconds.
 */
data class ToastMessage(
    val title: String,
    val text: String? = null,
    val serial: Long = 0,
    val actionLabel: String? = null,
    val onAction: (() -> Unit)? = null,
)

@Stable
class ToastState {
    var current by mutableStateOf<ToastMessage?>(null)
        private set
    private var serial = 0L

    /** Shows a toast. A new toast replaces the old one. */
    fun show(title: String, text: String? = null) {
        serial += 1
        current = ToastMessage(title, text, serial)
    }

    /** Shows a toast with an action button, for example "Undo". The action also closes the toast. */
    fun showWithAction(title: String, actionLabel: String, onAction: () -> Unit) {
        serial += 1
        current = ToastMessage(title, serial = serial, actionLabel = actionLabel, onAction = onAction)
    }

    /** Runs the action of the toast and closes it. */
    fun runAction(message: ToastMessage) {
        dismiss(message)
        message.onAction?.invoke()
    }

    fun dismiss(message: ToastMessage) {
        if (current == message) {
            current = null
        }
    }
}

/** Every screen shows toasts through `LocalToast.current.show(...)`. */
val LocalToast = staticCompositionLocalOf { ToastState() }

@Composable
fun BoxScope.ToastHost(state: ToastState, modifier: Modifier = Modifier) {
    val message = state.current
    LaunchedEffect(message) {
        if (message != null) {
            delay(if (message.onAction != null) ACTION_TOAST_MILLIS else TOAST_MILLIS)
            state.dismiss(message)
        }
    }
    AnimatedVisibility(
        visible = message != null,
        enter = fadeIn(),
        exit = fadeOut(),
        modifier = modifier
            .align(Alignment.BottomCenter)
            .padding(bottom = 24.dp, start = Spacing.xl, end = Spacing.xl),
    ) {
        val shown = message ?: return@AnimatedVisibility
        Surface(
            shape = RoundedCornerShape(16.dp),
            color = StorrentTheme.colors.primary,
            shadowElevation = 6.dp,
        ) {
            Column(
                modifier = Modifier
                    .widthIn(max = 420.dp)
                    .background(StorrentTheme.colors.primary)
                    .padding(horizontal = Spacing.lg, vertical = Spacing.md),
            ) {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(
                        shown.title,
                        style = StorrentTheme.type.bodyMedium,
                        color = StorrentTheme.colors.primaryForeground,
                        modifier = Modifier.weight(1f, fill = false),
                    )
                    val label = shown.actionLabel
                    if (label != null) {
                        Text(
                            label,
                            style = StorrentTheme.type.bodyMedium.copy(fontWeight = FontWeight.SemiBold),
                            color = StorrentTheme.colors.primaryForeground,
                            textDecoration = TextDecoration.Underline,
                            modifier = Modifier
                                .padding(start = Spacing.md)
                                .clip(RoundedCornerShape(6.dp))
                                .clickable(role = Role.Button) { state.runAction(shown) }
                                .padding(horizontal = Spacing.xs, vertical = Spacing.xs),
                        )
                    }
                }
                if (!shown.text.isNullOrEmpty()) {
                    Text(shown.text, style = StorrentTheme.type.small, color = StorrentTheme.colors.primaryForeground.copy(alpha = 0.75f))
                }
            }
        }
    }
}

@Composable
fun ToastBox(state: ToastState, modifier: Modifier = Modifier, content: @Composable BoxScope.() -> Unit) {
    Box(modifier) {
        content()
        ToastHost(state)
    }
}

private const val TOAST_MILLIS = 2600L
private const val ACTION_TOAST_MILLIS = 6000L
