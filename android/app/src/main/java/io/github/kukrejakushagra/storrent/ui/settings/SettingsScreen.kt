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

import androidx.activity.compose.BackHandler
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.size
import androidx.compose.material3.Icon
import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.BuildConfig
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ThemeChoice
import io.github.kukrejakushagra.storrent.WhenFinished
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.SegmentedControl
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

/**
 * Settings: theme, download folder, Wi-Fi only, the Add torrent screen, default trackers, two connection limits, when downloads finish,
 * Android access, about. Each setting is one line; longer explanations are behind an (i).
 */
@Composable
fun SettingsScreen(onBack: () -> Unit, onOpenAbout: () -> Unit) {
    val store = AppGraph.settings
    val settings by store.settings.collectAsState()
    val system = rememberSystemAccess()
    val resumeCount = rememberResumeCount()
    val hasAllFilesAccess = remember(resumeCount) { system.hasAllFilesAccess() }
    // Set when the per-torrent limit was lowered to the limit for all torrents; the hint then says so.
    var loweredTo by remember { mutableStateOf<Int?>(null) }
    var connectionsInvalid by remember { mutableStateOf(false) }
    var perTorrentInvalid by remember { mutableStateOf(false) }
    var noSettingsApp by remember { mutableStateOf(false) }
    var editTrackers by remember { mutableStateOf(false) }

    if (editTrackers) {
        DefaultTrackersDialog(
            current = settings.defaultTrackers,
            onDismiss = { editTrackers = false },
            onSave = { text ->
                editTrackers = false
                store.update { it.copy(defaultTrackers = text) }
            },
        )
    }

    BackHandler(onBack = onBack)

    ScreenFrame(
        title = stringResource(R.string.settings_title),
        onBack = onBack,
        backDescription = stringResource(R.string.settings_back),
    ) {
        val themeLabels = mapOf(
            ThemeChoice.System to stringResource(R.string.settings_theme_system),
            ThemeChoice.Light to stringResource(R.string.settings_theme_light),
            ThemeChoice.Dark to stringResource(R.string.settings_theme_dark),
            ThemeChoice.Sepia to stringResource(R.string.settings_theme_sepia),
        )
        SettingRow(
            label = stringResource(R.string.settings_theme),
            tip = stringResource(R.string.settings_theme_hint),
            control = {
                // The root theme follows the settings, so the new theme shows at once.
                SegmentedControl(
                    options = ThemeChoice.entries,
                    selected = settings.theme,
                    label = { themeLabels.getValue(it) },
                    onSelect = { choice -> store.update { it.copy(theme = choice) } },
                    compact = true,
                )
            },
        )
        RowDivider()

        DownloadFolderSetting(
            settingsPath = settings.downloadDir,
            onChosen = { path -> store.update { it.copy(downloadDir = path) } },
        )
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_wifi),
            tip = stringResource(R.string.settings_wifi_hint),
            control = {
                StorrentSwitch(
                    checked = settings.wifiOnly,
                    onCheckedChange = { checked -> store.update { it.copy(wifiOnly = checked) } },
                    description = stringResource(R.string.settings_wifi),
                )
            },
        )
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_show_add),
            tip = stringResource(R.string.settings_show_add_hint),
            control = {
                StorrentSwitch(
                    checked = settings.showAddScreen,
                    onCheckedChange = { checked -> store.update { it.copy(showAddScreen = checked) } },
                    description = stringResource(R.string.settings_show_add),
                )
            },
        )
        RowDivider()

        val trackerCount = settings.defaultTrackerList.size
        SettingRow(
            label = stringResource(R.string.settings_default_trackers),
            tip = stringResource(R.string.settings_default_trackers_hint),
            hint = if (settings.useDefaultTrackers) {
                pluralStringResource(R.plurals.settings_default_trackers_on, trackerCount, trackerCount)
            } else {
                stringResource(R.string.settings_default_trackers_off)
            },
            control = {
                Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(Spacing.sm)) {
                    PillButton(
                        text = stringResource(R.string.settings_default_trackers_edit),
                        onClick = { editTrackers = true },
                        style = PillStyle.Ghost,
                        small = true,
                    )
                    StorrentSwitch(
                        checked = settings.useDefaultTrackers,
                        onCheckedChange = { checked -> store.update { it.copy(useDefaultTrackers = checked) } },
                        description = stringResource(R.string.settings_default_trackers),
                    )
                }
            },
        )
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_connections),
            tip = stringResource(R.string.settings_connections_hint),
            hint = if (connectionsInvalid) stringResource(R.string.settings_number_range) else "",
            hintIsWarning = connectionsInvalid,
            control = {
                NumberField(
                    value = settings.maxConnections,
                    description = stringResource(R.string.settings_connections),
                    onCommit = { number ->
                        connectionsInvalid = (number == null)
                        if (number != null) {
                            val perTorrent = store.settings.value.maxConnectionsPerTorrent
                            store.update { it.copy(maxConnections = number, maxConnectionsPerTorrent = minOf(it.maxConnectionsPerTorrent, number)) }
                            if (perTorrent > number) {
                                loweredTo = number
                            }
                        }
                    },
                )
            },
        )
        RowDivider()

        val lowered = loweredTo
        val perTorrentHint = when {
            perTorrentInvalid -> stringResource(R.string.settings_number_range)
            lowered != null -> stringResource(R.string.settings_per_torrent_lowered, lowered)
            else -> ""
        }
        SettingRow(
            label = stringResource(R.string.settings_per_torrent),
            tip = stringResource(R.string.settings_per_torrent_hint),
            hint = perTorrentHint,
            hintIsWarning = perTorrentInvalid,
            control = {
                NumberField(
                    value = settings.maxConnectionsPerTorrent,
                    description = stringResource(R.string.settings_per_torrent),
                    onCommit = { number ->
                        perTorrentInvalid = (number == null)
                        if (number != null) {
                            val limit = store.settings.value.maxConnections
                            store.update { it.copy(maxConnectionsPerTorrent = minOf(number, it.maxConnections)) }
                            loweredTo = if (number > limit) limit else null
                        }
                    },
                )
            },
        )
        RowDivider()

        val finishLabels = mapOf(
            WhenFinished.KeepSeeding to stringResource(R.string.settings_finish_keep),
            WhenFinished.StopApp to stringResource(R.string.settings_finish_stop),
        )
        SettingRow(
            label = stringResource(R.string.settings_finish),
            tip = stringResource(R.string.settings_finish_hint),
            control = {
                SegmentedControl(
                    options = WhenFinished.entries,
                    selected = settings.whenFinished,
                    label = { finishLabels.getValue(it) },
                    onSelect = { choice -> store.update { it.copy(whenFinished = choice) } },
                    compact = true,
                )
            },
        )
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_files_access),
            tip = stringResource(R.string.settings_files_access_hint),
            hint = stringResource(if (hasAllFilesAccess) R.string.settings_files_access_allowed else R.string.settings_files_access_not_allowed),
            control = {
                if (hasAllFilesAccess) {
                    Icon(StorrentIcons.Check, contentDescription = null, tint = StorrentTheme.colors.success, modifier = Modifier.size(20.dp))
                } else {
                    PillButton(
                        text = stringResource(R.string.settings_files_access_allow),
                        onClick = { noSettingsApp = !system.openAllFilesAccessSettings() },
                        style = PillStyle.Outline,
                        small = true,
                    )
                }
            },
        )
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_battery),
            tip = stringResource(R.string.settings_battery_hint),
            control = {
                PillButton(
                    text = stringResource(R.string.settings_battery_open),
                    onClick = { noSettingsApp = !system.openBatterySettings() },
                    style = PillStyle.Outline,
                    small = true,
                )
            },
        )
        if (noSettingsApp) {
            Banner(
                title = stringResource(R.string.settings_no_app_title),
                text = stringResource(R.string.settings_no_app_text),
                tone = BannerTone.Warning,
            )
        }
        RowDivider()

        SettingRow(
            label = stringResource(R.string.settings_about),
            hint = stringResource(R.string.settings_about_hint, BuildConfig.VERSION_NAME),
            modifier = Modifier.clickable(role = Role.Button, onClick = onOpenAbout),
            control = {
                Icon(
                    StorrentIcons.ChevronRight,
                    contentDescription = null,
                    tint = StorrentTheme.colors.mutedForeground,
                    modifier = Modifier.size(20.dp),
                )
            },
        )
    }
}

/** A switch in the sTorrent colours: the brand colour when on. */
@Composable
internal fun StorrentSwitch(checked: Boolean, onCheckedChange: (Boolean) -> Unit, description: String, modifier: Modifier = Modifier) {
    val colors = StorrentTheme.colors
    Switch(
        checked = checked,
        onCheckedChange = onCheckedChange,
        modifier = modifier.semantics { contentDescription = description },
        colors = SwitchDefaults.colors(
            checkedThumbColor = colors.brandForeground,
            checkedTrackColor = colors.brand,
            checkedBorderColor = colors.brand,
            uncheckedThumbColor = colors.mutedForeground,
            uncheckedTrackColor = colors.secondary,
            uncheckedBorderColor = colors.border,
        ),
    )
}
