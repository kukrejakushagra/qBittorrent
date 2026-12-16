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

package io.github.kukrejakushagra.storrent.ui.firstrun

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.os.Build
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.requiredSize
import androidx.compose.foundation.layout.safeDrawing
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.heading
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import androidx.core.content.ContextCompat
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.settings.DownloadFolderSetting
import io.github.kukrejakushagra.storrent.ui.settings.RowDivider
import io.github.kukrejakushagra.storrent.ui.settings.SettingRow
import io.github.kukrejakushagra.storrent.ui.settings.StorrentSwitch
import io.github.kukrejakushagra.storrent.ui.theme.LogoPurple
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme

/** The permissions the first start asks for on this Android version: notifications (13 and later), storage (9 and 10). */
internal fun firstRunPermissions(sdk: Int = Build.VERSION.SDK_INT): List<String> = buildList {
    if (sdk >= Build.VERSION_CODES.TIRAMISU) {
        add(Manifest.permission.POST_NOTIFICATIONS)
    }
    if (sdk <= Build.VERSION_CODES.Q) {
        add(Manifest.permission.WRITE_EXTERNAL_STORAGE)
    }
}

private fun Context.isGranted(permission: String): Boolean =
    ContextCompat.checkSelfPermission(this, permission) == PackageManager.PERMISSION_GRANTED

/** The short first start: what sTorrent does, where downloads go, Wi-Fi only, notifications. Calls onDone at the end. */
@Composable
fun FirstRunScreen(onDone: () -> Unit) {
    val store = AppGraph.settings
    val settings by store.settings.collectAsState()
    val context = LocalContext.current
    val colors = StorrentTheme.colors
    // A "no" is fine: the app still works, so the answers are not read.
    val askPermissions = rememberLauncherForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) { onDone() }

    Column(
        Modifier
            .fillMaxSize()
            .background(colors.background)
            .windowInsetsPadding(WindowInsets.safeDrawing),
    ) {
        Column(
            Modifier
                .weight(1f)
                .fillMaxWidth()
                .verticalScroll(rememberScrollState())
                .padding(horizontal = Spacing.xl),
        ) {
            Spacer(Modifier.height(48.dp))
            Box(
                Modifier
                    .size(56.dp)
                    .clip(CircleShape)
                    // The mark keeps the teal of the launcher icon in every theme.
                    .background(LogoPurple),
                contentAlignment = Alignment.Center,
            ) {
                Image(painterResource(R.drawable.ic_launcher_foreground), contentDescription = null, modifier = Modifier.requiredSize(98.dp))
            }
            Spacer(Modifier.height(Spacing.xl))
            Text(
                stringResource(R.string.firstrun_title),
                style = StorrentTheme.type.heading,
                color = colors.foreground,
                modifier = Modifier.semantics { heading() },
            )
            Spacer(Modifier.height(Spacing.sm))
            Text(stringResource(R.string.firstrun_text), style = StorrentTheme.type.body, color = colors.mutedForeground)
            Spacer(Modifier.height(Spacing.lg))
            RowDivider()
            DownloadFolderSetting(
                settingsPath = settings.downloadDir,
                onChosen = { path -> store.update { it.copy(downloadDir = path) } },
            )
            RowDivider()
            SettingRow(
                label = stringResource(R.string.settings_wifi),
                hint = stringResource(R.string.settings_wifi_hint),
                control = {
                    StorrentSwitch(
                        checked = settings.wifiOnly,
                        onCheckedChange = { checked -> store.update { it.copy(wifiOnly = checked) } },
                        description = stringResource(R.string.settings_wifi),
                    )
                },
            )
            RowDivider()
            Spacer(Modifier.height(Spacing.lg))
            val permissions = firstRunPermissions()
            if (permissions.isNotEmpty()) {
                val reason = if (Manifest.permission.POST_NOTIFICATIONS in permissions) R.string.firstrun_notifications else R.string.firstrun_storage
                Column(verticalArrangement = Arrangement.spacedBy(2.dp)) {
                    Text(stringResource(reason), style = StorrentTheme.type.small, color = colors.mutedForeground)
                    Text(stringResource(R.string.firstrun_permission_note), style = StorrentTheme.type.small, color = colors.mutedForeground)
                }
            }
            Spacer(Modifier.height(Spacing.lg))
        }
        PillButton(
            text = stringResource(R.string.firstrun_start),
            onClick = {
                store.update { it.copy(firstRunDone = true) }
                val missing = firstRunPermissions().filterNot { context.isGranted(it) }
                if (missing.isEmpty()) {
                    onDone()
                } else {
                    askPermissions.launch(missing.toTypedArray())
                }
            },
            style = PillStyle.Brand,
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = Spacing.xl, vertical = Spacing.lg),
        )
    }
}
