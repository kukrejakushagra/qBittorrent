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

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.text.KeyboardActions
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged
import androidx.compose.ui.platform.LocalFocusManager
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.common.RoundIconButton
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

// Parts shared by the full screens of Settings, About, Share and the first start.

/**
 * A full screen: a top bar with a back button and a title, a scrolling body with the 20 dp window padding,
 * and an optional bar of buttons at the bottom that stays above the keyboard.
 */
@Composable
internal fun ScreenFrame(
    title: String,
    onBack: () -> Unit,
    backDescription: String,
    modifier: Modifier = Modifier,
    backIsClose: Boolean = false,
    bottomBar: (@Composable RowScope.() -> Unit)? = null,
    content: @Composable ColumnScope.() -> Unit,
) {
    val colors = StorrentTheme.colors
    Column(
        modifier
            .fillMaxSize()
            .background(colors.background)
            .windowInsetsPadding(WindowInsets.safeDrawing),
    ) {
        Row(
            Modifier
                .fillMaxWidth()
                .height(56.dp)
                .padding(horizontal = Spacing.xs),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            RoundIconButton(
                icon = if (backIsClose) StorrentIcons.Close else StorrentIcons.Back,
                description = backDescription,
                onClick = onBack,
            )
            Text(
                title,
                style = StorrentTheme.type.title,
                color = colors.foreground,
                maxLines = 1,
                modifier = Modifier
                    .padding(start = Spacing.xs)
                    .weight(1f)
                    .semantics { heading() },
            )
        }
        Column(
            Modifier
                .weight(1f)
                .fillMaxWidth()
                .verticalScroll(rememberScrollState())
                .padding(horizontal = Spacing.xl, vertical = Spacing.sm),
            content = content,
        )
        if (bottomBar != null) {
            HorizontalDivider(color = colors.border)
            Row(
                Modifier
                    .fillMaxWidth()
                    .padding(horizontal = Spacing.xl, vertical = Spacing.md),
                horizontalArrangement = Arrangement.spacedBy(Spacing.sm),
                verticalAlignment = Alignment.CenterVertically,
                content = bottomBar,
            )
        }
    }
}

/** A plain paragraph in the muted colour, under a screen title. */
@Composable
internal fun ScreenText(text: String, modifier: Modifier = Modifier) {
    Text(text, style = StorrentTheme.type.body, color = StorrentTheme.colors.mutedForeground, modifier = modifier)
}

/**
 * One setting: a label and a hint on the left and a control on the right, or the control under them
 * when it needs the whole width (`wideControl`).
 */
@Composable
internal fun SettingRow(
    label: String,
    hint: String,
    modifier: Modifier = Modifier,
    hintIsWarning: Boolean = false,
    wideControl: (@Composable () -> Unit)? = null,
    control: (@Composable () -> Unit)? = null,
) {
    val colors = StorrentTheme.colors
    Column(
        modifier
            .fillMaxWidth()
            .padding(vertical = Spacing.md),
        verticalArrangement = Arrangement.spacedBy(Spacing.sm),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
                Text(label, style = StorrentTheme.type.bodyMedium, color = colors.foreground)
                if (hint.isNotEmpty()) {
                    Text(hint, style = StorrentTheme.type.small, color = if (hintIsWarning) colors.warning else colors.mutedForeground)
                }
            }
            if (control != null) {
                Box(Modifier.padding(start = Spacing.md)) {
                    control()
                }
            }
        }
        wideControl?.invoke()
    }
}

@Composable
internal fun RowDivider() {
    HorizontalDivider(color = StorrentTheme.colors.border)
}

/**
 * A number field for the connection limits. The value is applied when the owner finishes typing
 * (the Done key, leaving the field, or leaving the screen), not after each digit, as on the desktop.
 * `onCommit` gets the typed number, or null when the text is not a number from `range`.
 */
@Composable
internal fun NumberField(
    value: Int,
    onCommit: (Int?) -> Unit,
    description: String,
    modifier: Modifier = Modifier,
    range: IntRange = 1..2000,
) {
    val colors = StorrentTheme.colors
    val focusManager = LocalFocusManager.current
    var text by remember(value) { mutableStateOf(value.toString()) }
    var hadFocus by remember { mutableStateOf(false) }
    val latestText by rememberUpdatedState(text)
    val latestValue by rememberUpdatedState(value)
    val latestCommit by rememberUpdatedState(onCommit)

    fun commit() {
        if (latestText == latestValue.toString()) {
            return
        }
        val number = latestText.toIntOrNull()?.takeIf { it in range }
        if (number == null) {
            text = latestValue.toString()
        }
        latestCommit(number)
    }

    DisposableEffect(Unit) {
        onDispose { commit() }
    }

    OutlinedTextField(
        value = text,
        onValueChange = { typed -> text = typed.filter { it.isDigit() }.take(range.last.toString().length + 1) },
        singleLine = true,
        textStyle = StorrentTheme.type.body.copy(textAlign = TextAlign.End, color = colors.foreground),
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number, imeAction = ImeAction.Done),
        keyboardActions = KeyboardActions(onDone = {
            commit()
            focusManager.clearFocus()
        }),
        shape = CircleShape,
        colors = OutlinedTextFieldDefaults.colors(
            focusedBorderColor = colors.ring,
            unfocusedBorderColor = colors.border,
            cursorColor = colors.foreground,
        ),
        modifier = modifier
            .width(104.dp)
            .semantics { contentDescription = description }
            .onFocusChanged { state ->
                if (hadFocus && !state.isFocused) {
                    commit()
                }
                hadFocus = state.isFocused
            },
    )
}
