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

import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.selection.toggleable
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.text.input.TextFieldLineLimits
import androidx.compose.foundation.text.input.TextFieldState
import androidx.compose.foundation.text.input.setTextAndPlaceCursorAtEnd
import androidx.compose.material3.Checkbox
import androidx.compose.material3.CheckboxDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.Text
import androidx.compose.material3.TriStateCheckbox
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.snapshotFlow
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.state.ToggleableState
import androidx.compose.ui.text.input.ImeAction
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

// Text boxes and check boxes in the sTorrent look. Single-line boxes are pills; text areas have 10 dp corners.

/**
 * A TextFieldState that follows a hoisted String: typing calls `onValueChange`, and a new `value` from outside
 * (for example a cleared search) replaces the text.
 */
@Composable
private fun rememberSyncedFieldState(value: String, onValueChange: (String) -> Unit): TextFieldState {
    val fieldState = remember { TextFieldState(value) }
    val currentValue by rememberUpdatedState(value)
    val currentOnChange by rememberUpdatedState(onValueChange)
    LaunchedEffect(value) {
        if (fieldState.text.toString() != value) {
            fieldState.setTextAndPlaceCursorAtEnd(value)
        }
    }
    LaunchedEffect(fieldState) {
        snapshotFlow { fieldState.text.toString() }.collect { text ->
            if (text != currentValue) {
                currentOnChange(text)
            }
        }
    }
    return fieldState
}

/**
 * A pill-shaped single-line text box, 48 dp high. `label` is the placeholder and the accessible name.
 * With `onClear` a clear button shows while the box has text.
 */
@Composable
fun PillTextField(
    value: String,
    onValueChange: (String) -> Unit,
    label: String,
    modifier: Modifier = Modifier,
    leadingIcon: ImageVector? = null,
    onClear: (() -> Unit)? = null,
    isError: Boolean = false,
    keyboardType: KeyboardType = KeyboardType.Text,
    imeAction: ImeAction = ImeAction.Done,
    placeholder: String = label,
    minHeight: Dp = 48.dp,
) {
    val colors = StorrentTheme.colors
    BasicTextField(
        state = rememberSyncedFieldState(value, onValueChange),
        lineLimits = TextFieldLineLimits.SingleLine,
        textStyle = StorrentTheme.type.body.copy(color = colors.foreground),
        cursorBrush = SolidColor(colors.foreground),
        keyboardOptions = KeyboardOptions(keyboardType = keyboardType, imeAction = imeAction),
        modifier = modifier
            .fillMaxWidth()
            .semantics { contentDescription = label },
        decorator = { inner ->
            Row(
                Modifier
                    .heightIn(min = minHeight)
                    .border(1.dp, if (isError) colors.destructive else colors.border, CircleShape)
                    .padding(start = if (minHeight < 48.dp) Spacing.md else Spacing.lg, end = if (onClear != null && value.isNotEmpty()) Spacing.xs else Spacing.lg),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                if (leadingIcon != null) {
                    Icon(leadingIcon, contentDescription = null, tint = colors.mutedForeground, modifier = Modifier.size(18.dp))
                    Box(Modifier.size(Spacing.sm))
                }
                Box(Modifier.weight(1f), contentAlignment = Alignment.CenterStart) {
                    if (value.isEmpty()) {
                        Text(placeholder, style = StorrentTheme.type.body, color = colors.mutedForeground, maxLines = 1, overflow = TextOverflow.Ellipsis)
                    }
                    inner()
                }
                if (onClear != null && value.isNotEmpty()) {
                    IconButton(onClick = onClear) {
                        Icon(StorrentIcons.Close, contentDescription = "Clear", tint = colors.mutedForeground, modifier = Modifier.size(18.dp))
                    }
                }
            }
        },
    )
}

/** A text box for several lines, for example tracker addresses. */
@Composable
fun TextArea(
    value: String,
    onValueChange: (String) -> Unit,
    label: String,
    modifier: Modifier = Modifier,
    minLines: Int = 4,
    isError: Boolean = false,
) {
    val colors = StorrentTheme.colors
    BasicTextField(
        state = rememberSyncedFieldState(value, onValueChange),
        lineLimits = TextFieldLineLimits.MultiLine(minHeightInLines = minLines, maxHeightInLines = 8),
        textStyle = StorrentTheme.type.mono.copy(color = colors.foreground),
        cursorBrush = SolidColor(colors.foreground),
        keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Uri),
        modifier = modifier
            .fillMaxWidth()
            .semantics { contentDescription = label },
        decorator = { inner ->
            Box(
                Modifier
                    .border(1.dp, if (isError) colors.destructive else colors.border, RoundedCornerShape(Radius.row))
                    .padding(Spacing.md),
            ) {
                if (value.isEmpty()) {
                    Text(label, style = StorrentTheme.type.body, color = colors.mutedForeground)
                }
                inner()
            }
        },
    )
}

/** A check box in the sTorrent colours: the primary fill when ticked. */
@Composable
fun StorrentCheckbox(checked: Boolean, onCheckedChange: ((Boolean) -> Unit)?, modifier: Modifier = Modifier, enabled: Boolean = true) {
    val colors = StorrentTheme.colors
    Checkbox(
        checked = checked,
        onCheckedChange = onCheckedChange,
        modifier = modifier,
        enabled = enabled,
        colors = CheckboxDefaults.colors(
            checkedColor = colors.primary,
            uncheckedColor = colors.mutedForeground,
            checkmarkColor = colors.primaryForeground,
            disabledCheckedColor = colors.mutedForeground,
            disabledUncheckedColor = colors.border,
        ),
    )
}

/** A check box with a third state, "some", for a folder where only some files are ticked. */
@Composable
fun StorrentTriStateCheckbox(state: ToggleableState, onClick: (() -> Unit)?, modifier: Modifier = Modifier, enabled: Boolean = true) {
    val colors = StorrentTheme.colors
    TriStateCheckbox(
        state = state,
        onClick = onClick,
        modifier = modifier,
        enabled = enabled,
        colors = CheckboxDefaults.colors(
            checkedColor = colors.primary,
            uncheckedColor = colors.mutedForeground,
            checkmarkColor = colors.primaryForeground,
            disabledCheckedColor = colors.mutedForeground,
            disabledUncheckedColor = colors.border,
            disabledIndeterminateColor = colors.mutedForeground,
        ),
    )
}

/**
 * A check box with a label, an optional hint under it and an optional help text behind an (i) after the label.
 * The whole row toggles it.
 */
@Composable
fun CheckboxRow(
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit,
    label: String,
    modifier: Modifier = Modifier,
    hint: String? = null,
    tip: String? = null,
) {
    Row(
        modifier
            .fillMaxWidth()
            .toggleable(value = checked, role = Role.Checkbox, onValueChange = onCheckedChange),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(Spacing.xs),
    ) {
        StorrentCheckbox(checked = checked, onCheckedChange = null, modifier = Modifier.size(48.dp))
        Column(Modifier.weight(1f).padding(vertical = Spacing.xs)) {
            if (tip.isNullOrEmpty()) {
                Text(label, style = StorrentTheme.type.body, color = StorrentTheme.colors.foreground)
            } else {
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(label, style = StorrentTheme.type.body, color = StorrentTheme.colors.foreground, modifier = Modifier.weight(1f, fill = false))
                    InfoTip(label, tip)
                }
            }
            if (!hint.isNullOrEmpty()) {
                Text(hint, style = StorrentTheme.type.small, color = StorrentTheme.colors.mutedForeground)
            }
        }
    }
}
