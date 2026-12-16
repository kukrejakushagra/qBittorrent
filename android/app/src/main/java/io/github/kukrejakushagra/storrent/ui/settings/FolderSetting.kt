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

import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Column
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.lifecycle.compose.LifecycleResumeEffect
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.util.Format

/** A number that grows each time the screen comes back to the front, so values read from Android are read again. */
@Composable
internal fun rememberResumeCount(): Int {
    var count by remember { mutableIntStateOf(0) }
    LifecycleResumeEffect(Unit) {
        count += 1
        onPauseOrDispose { }
    }
    return count
}

/**
 * The "Download folder" row of Settings and of the first start: the folder, its free space and "Change".
 * "Change" opens the system folder picker. Android does not let apps use every folder; then a banner says why.
 */
@Composable
internal fun DownloadFolderSetting(settingsPath: String, onChosen: (String) -> Unit, modifier: Modifier = Modifier) {
    val system = rememberSystemAccess()
    val resumeCount = rememberResumeCount()
    var refused by remember { mutableStateOf(false) }
    // The folder is made when needed and its free space read here. Both are quick, so they run at once
    // and the row never shows a value that is about to change.
    val dir = remember(settingsPath, resumeCount) { system.downloadDir(settingsPath) }
    val freeBytes = remember(dir, resumeCount) { system.freeSpace(dir) }
    val path = remember(dir) { system.displayPath(dir) }
    val hint = if (freeBytes >= 0) {
        path + Format.SEPARATOR + stringResource(R.string.settings_folder_free, Format.size(freeBytes))
    } else {
        path
    }
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocumentTree()) { uri ->
        if (uri != null) {
            val chosen = system.pathOfPickedFolder(uri)
            refused = (chosen == null)
            if (chosen != null) {
                onChosen(chosen.absolutePath)
            }
        }
    }
    val changeDescription = stringResource(R.string.settings_folder_change_description)
    Column(modifier) {
        SettingRow(
            label = stringResource(R.string.settings_folder),
            hint = hint,
            control = {
                PillButton(
                    text = stringResource(R.string.settings_folder_change),
                    onClick = { picker.launch(null) },
                    style = PillStyle.Outline,
                    small = true,
                    modifier = Modifier.semantics { contentDescription = changeDescription },
                )
            },
        )
        if (refused) {
            Banner(
                title = stringResource(R.string.settings_folder_refused_title),
                text = stringResource(R.string.settings_folder_refused_text),
                tone = BannerTone.Warning,
            )
        }
    }
}
