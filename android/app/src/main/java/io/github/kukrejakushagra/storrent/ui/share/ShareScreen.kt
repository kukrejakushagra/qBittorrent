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

package io.github.kukrejakushagra.storrent.ui.share

import android.content.ClipData
import android.net.Uri
import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.selection.SelectionContainer
import androidx.compose.material3.Icon
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.produceState
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.ClipEntry
import androidx.compose.ui.platform.LocalClipboard
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.R
import io.github.kukrejakushagra.storrent.engine.ShareResult
import io.github.kukrejakushagra.storrent.ui.common.Banner
import io.github.kukrejakushagra.storrent.ui.common.BannerTone
import io.github.kukrejakushagra.storrent.ui.common.LocalToast
import io.github.kukrejakushagra.storrent.ui.common.PillButton
import io.github.kukrejakushagra.storrent.ui.common.PillStyle
import io.github.kukrejakushagra.storrent.ui.common.ProgressBar
import io.github.kukrejakushagra.storrent.ui.common.ProgressTone
import io.github.kukrejakushagra.storrent.ui.common.StorrentIcons
import io.github.kukrejakushagra.storrent.ui.settings.ScreenFrame
import io.github.kukrejakushagra.storrent.ui.settings.ScreenText
import io.github.kukrejakushagra.storrent.ui.settings.rememberResumeCount
import io.github.kukrejakushagra.storrent.ui.settings.rememberSystemAccess
import io.github.kukrejakushagra.storrent.ui.theme.Radius
import io.github.kukrejakushagra.storrent.ui.theme.Spacing
import io.github.kukrejakushagra.storrent.ui.theme.StorrentTheme
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.Job
import kotlinx.coroutines.ensureActive
import kotlinx.coroutines.launch
import kotlin.coroutines.cancellation.CancellationException

/** Where the share flow starts. */
sealed interface ShareStart {
    /** A file or folder the owner picked with the system picker. Starts at step 1. */
    data class NewItem(val uri: Uri, val isFolder: Boolean) : ShareStart

    /** A torrent in the list ("Share" in its menu). Opens step 3, "Ready to share". */
    data class Existing(val torrentId: String) : ShareStart
}

private enum class ReadyKind {
    /** The torrent was just made and sharing started. */
    Shared,

    /** The same files were shared before. */
    AlreadyShared,

    /** "Share" from a torrent's menu. */
    Existing,
}

private sealed interface ShareStep {
    /** Reading the name and size of the picked item, or the magnet link of a torrent. */
    data object Loading : ShareStep

    /** Step 1: what is shared, and the optional trackers. */
    data object Choose : ShareStep

    /** Step 2: copying (when needed), then reading the files. */
    data class Working(val copying: Boolean) : ShareStep

    /** Step 3: the magnet link. */
    data class Ready(val id: String, val magnetLink: String, val kind: ReadyKind) : ShareStep

    /** Nothing can be shared, for example because the torrent was removed. Only the error and "Close" show. */
    data object Unavailable : ShareStep
}

/** The red box: what happened, what to do next, and the raw message in the muted colour. */
private data class ShareError(val title: String, val text: String, val detail: String? = null)

/** The full-screen share flow: choose, working, ready. Toasts go through LocalToast. */
@Composable
fun ShareScreen(start: ShareStart, onClose: () -> Unit) {
    val system = rememberSystemAccess()
    val engine = AppGraph.engine
    val toast = LocalToast.current
    val resources = LocalContext.current.resources
    val clipboard = LocalClipboard.current
    val scope = rememberCoroutineScope()
    val torrents by engine.torrents.collectAsState()

    var step by remember(start) { mutableStateOf<ShareStep>(ShareStep.Loading) }
    var item by remember(start) { mutableStateOf<PickedItem?>(null) }
    var error by remember(start) { mutableStateOf<ShareError?>(null) }
    var progress by remember(start) { mutableFloatStateOf(0f) }
    // The default trackers are filled in, so the people who get the link find this phone more easily.
    val defaultTrackers = remember {
        AppGraph.settings.settings.value.let { if (it.useDefaultTrackers) it.defaultTrackerList else emptyList() }
    }
    var trackers by rememberSaveable(start) { mutableStateOf(defaultTrackers.joinToString("\n")) }
    var job by remember(start) { mutableStateOf<Job?>(null) }
    // Without "All files access", or without a real path, libtorrent cannot read the picked item where it is,
    // so it is copied first. Checked again when the owner comes back from the Android settings.
    val resumeCount = rememberResumeCount()
    val hasAllFilesAccess = remember(resumeCount) { system.hasAllFilesAccess() }
    val copies = remember(start, hasAllFilesAccess) {
        if (start is ShareStart.NewItem) system.needsCopyForSharing(start.uri, start.isFolder) else !hasAllFilesAccess
    }
    val freeBytes = remember(copies) {
        if (copies) system.freeSpace(system.downloadDir(AppGraph.settings.settings.value.downloadDir)) else -1L
    }

    LaunchedEffect(start) {
        when (start) {
            is ShareStart.NewItem -> {
                val described = system.describe(start.uri, start.isFolder)
                item = described
                error = when {
                    described == null -> ShareError(
                        resources.getString(R.string.share_error_missing_title),
                        resources.getString(R.string.share_error_missing_text),
                    )
                    described.files == 0 -> ShareError(
                        resources.getString(R.string.share_error_empty_title),
                        resources.getString(R.string.share_error_empty_text),
                    )
                    else -> null
                }
                step = ShareStep.Choose
            }
            is ShareStart.Existing -> {
                val magnetLink = engine.magnetLink(start.torrentId)
                if (magnetLink == null) {
                    error = ShareError(resources.getString(R.string.share_error_gone_title), resources.getString(R.string.share_error_gone_text))
                    step = ShareStep.Unavailable
                } else {
                    step = ShareStep.Ready(start.torrentId, magnetLink, ReadyKind.Existing)
                }
            }
        }
    }

    fun close() {
        job?.cancel()
        onClose()
    }

    fun cancelWork() {
        job?.cancel()
        job = null
        progress = 0f
        step = ShareStep.Choose
    }

    fun startSharing(newItem: ShareStart.NewItem, picked: PickedItem) {
        val parsed = parseTrackerLines(trackers)
        if (parsed.firstInvalidLine > 0) {
            error = ShareError(
                resources.getString(R.string.share_tracker_error, parsed.firstInvalidLine),
                resources.getString(R.string.share_tracker_error_text),
            )
            return
        }
        error = null
        progress = 0f
        step = ShareStep.Working(copying = copies)
        job = scope.launch {
            val prepared = system.prepareForSharing(newItem.uri, newItem.isFolder) { value ->
                if (copies) {
                    progress = value
                }
            }
            ensureActive()
            val file = prepared.getOrElse { problem ->
                if (problem is CancellationException) {
                    throw problem
                }
                error = ShareError(
                    resources.getString(R.string.share_error_copy_title),
                    resources.getString(R.string.share_error_copy_text),
                    problem.message,
                )
                step = ShareStep.Choose
                return@launch
            }
            progress = 0f
            step = ShareStep.Working(copying = false)
            when (val result = engine.share(file, parsed.lines) { value -> progress = value }) {
                is ShareResult.Shared -> {
                    toast.show(resources.getString(R.string.share_toast_started), picked.name)
                    step = ShareStep.Ready(result.id, result.magnetLink, ReadyKind.Shared)
                }
                is ShareResult.AlreadyShared -> step = ShareStep.Ready(result.id, result.magnetLink, ReadyKind.AlreadyShared)
                is ShareResult.Failed -> {
                    error = ShareError(resources.getString(R.string.share_error_make_title), result.message)
                    step = ShareStep.Choose
                }
            }
        }
    }

    BackHandler(onBack = ::close)

    val current = step
    val readyName = (current as? ShareStep.Ready)?.let { ready -> torrents.firstOrNull { it.id == ready.id }?.name } ?: item?.name.orEmpty()
    val isFolder = (start as? ShareStart.NewItem)?.isFolder ?: false
    val title = when (current) {
        is ShareStep.Ready -> when (current.kind) {
            ReadyKind.Shared -> stringResource(R.string.share_ready_title)
            ReadyKind.AlreadyShared -> stringResource(R.string.share_already_title)
            ReadyKind.Existing -> stringResource(R.string.share_title_existing, readyName)
        }
        ShareStep.Unavailable -> stringResource(R.string.share_confirm)
        else -> stringResource(if (isFolder) R.string.share_title_folder else R.string.share_title_file)
    }

    val torrentBytes by produceState<ByteArray?>(null, (current as? ShareStep.Ready)?.id) {
        val id = (current as? ShareStep.Ready)?.id
        value = if (id == null) null else engine.torrentFile(id)
    }
    val saveLauncher = rememberLauncherForActivityResult(ActivityResultContracts.CreateDocument("application/x-bittorrent")) { uri ->
        val bytes = torrentBytes
        if ((uri != null) && (bytes != null)) {
            scope.launch {
                system.writeDocument(uri, bytes).fold(
                    onSuccess = {
                        error = null
                        toast.show(resources.getString(R.string.share_toast_saved))
                    },
                    onFailure = { problem ->
                        error = ShareError(
                            resources.getString(R.string.share_error_save_title),
                            resources.getString(R.string.share_error_save_text),
                            problem.message,
                        )
                    },
                )
            }
        }
    }

    ScreenFrame(
        title = title,
        onBack = ::close,
        backDescription = stringResource(R.string.share_close_description),
        backIsClose = true,
        bottomBar = {
            when (current) {
                ShareStep.Loading, ShareStep.Choose -> {
                    PillButton(stringResource(R.string.share_cancel), onClick = ::close, style = PillStyle.Outline, modifier = Modifier.weight(1f))
                    val picked = item
                    PillButton(
                        stringResource(R.string.share_confirm),
                        onClick = {
                            if ((start is ShareStart.NewItem) && (picked != null)) {
                                startSharing(start, picked)
                            }
                        },
                        style = PillStyle.Brand,
                        enabled = (current == ShareStep.Choose) && (picked != null) && (picked.files > 0),
                        icon = StorrentIcons.Upload,
                        modifier = Modifier.weight(1f),
                    )
                }
                is ShareStep.Working -> {
                    PillButton(stringResource(R.string.share_cancel), onClick = ::cancelWork, style = PillStyle.Outline, modifier = Modifier.weight(1f))
                }
                is ShareStep.Ready -> {
                    PillButton(stringResource(R.string.share_close), onClick = ::close, style = PillStyle.Outline, modifier = Modifier.weight(1f))
                    PillButton(
                        stringResource(R.string.share_copy_magnet),
                        onClick = {
                            scope.launch {
                                val label = resources.getString(R.string.share_magnet_label)
                                clipboard.setClipEntry(ClipEntry(ClipData.newPlainText(label, current.magnetLink)))
                                toast.show(resources.getString(R.string.share_toast_copied))
                            }
                        },
                        style = PillStyle.Brand,
                        icon = StorrentIcons.Copy,
                        modifier = Modifier.weight(1f),
                    )
                }
                ShareStep.Unavailable -> {
                    PillButton(stringResource(R.string.share_close), onClick = ::close, style = PillStyle.Outline, modifier = Modifier.weight(1f))
                }
            }
        },
    ) {
        val shownError = error
        if (shownError != null) {
            Banner(
                title = shownError.title,
                text = shownError.text,
                detail = shownError.detail,
                tone = BannerTone.Error,
                modifier = Modifier.padding(bottom = Spacing.md),
            )
        }
        when (current) {
            ShareStep.Loading, ShareStep.Choose -> ChooseStep(
                item = item,
                isFolder = isFolder,
                loading = current == ShareStep.Loading,
                copies = copies,
                canAllowAccess = !hasAllFilesAccess,
                onAllowAccess = { system.openAllFilesAccessSettings() },
                freeBytes = freeBytes,
                trackers = trackers,
                hasDefaultTrackers = defaultTrackers.isNotEmpty(),
                onTrackersChange = { trackers = it },
                trackersInvalid = (shownError != null) && (parseTrackerLines(trackers).firstInvalidLine > 0),
            )
            is ShareStep.Working -> WorkingStep(copying = current.copying, progress = progress)
            is ShareStep.Ready -> ReadyStep(
                magnetLink = current.magnetLink,
                description = when (current.kind) {
                    ReadyKind.Shared -> stringResource(R.string.share_ready_text, readyName)
                    ReadyKind.AlreadyShared -> stringResource(R.string.share_already_text, readyName)
                    ReadyKind.Existing -> stringResource(R.string.share_existing_text)
                },
                canSave = torrentBytes != null,
                onSend = { system.shareText(current.magnetLink, resources.getString(R.string.share_send_title)) },
                onSave = { saveLauncher.launch(torrentFileName(readyName)) },
            )
            ShareStep.Unavailable -> Unit
        }
    }
}

@Composable
private fun ColumnScope.ChooseStep(
    item: PickedItem?,
    isFolder: Boolean,
    loading: Boolean,
    copies: Boolean,
    canAllowAccess: Boolean,
    onAllowAccess: () -> Unit,
    freeBytes: Long,
    trackers: String,
    hasDefaultTrackers: Boolean,
    onTrackersChange: (String) -> Unit,
    trackersInvalid: Boolean,
) {
    val colors = StorrentTheme.colors
    ScreenText(stringResource(R.string.share_intro))
    Spacer(Modifier.height(Spacing.md))
    Row(
        Modifier
            .fillMaxWidth()
            .border(1.dp, colors.border, RoundedCornerShape(12.dp))
            .padding(horizontal = 14.dp, vertical = Spacing.md),
        horizontalArrangement = Arrangement.spacedBy(Spacing.md),
    ) {
        Icon(
            if (isFolder) StorrentIcons.Folder else StorrentIcons.File,
            contentDescription = null,
            tint = colors.mutedForeground,
            modifier = Modifier.size(20.dp),
        )
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(2.dp)) {
            when {
                loading -> Text(stringResource(R.string.share_counting), style = StorrentTheme.type.body, color = colors.mutedForeground)
                item != null -> {
                    Text(item.name, style = StorrentTheme.type.bodyMedium, color = colors.foreground)
                    Text(itemDetails(item), style = StorrentTheme.type.small, color = colors.mutedForeground)
                }
            }
        }
    }

    if (copies && (item != null) && (item.files > 0)) {
        Spacer(Modifier.height(Spacing.md))
        val copySize = Format.size(item.bytes)
        if ((freeBytes >= 0) && (freeBytes < item.bytes)) {
            Banner(
                title = stringResource(R.string.share_no_space_title),
                text = stringResource(R.string.share_no_space_text, copySize, Format.size(freeBytes)),
                tone = BannerTone.Warning,
            ) {
                if (canAllowAccess) {
                    PillButton(stringResource(R.string.share_copy_allow), onClick = onAllowAccess, style = PillStyle.Outline, small = true)
                }
            }
        } else {
            Banner(
                title = stringResource(R.string.share_copy_title),
                text = stringResource(if (canAllowAccess) R.string.share_copy_note else R.string.share_copy_note_no_path),
                detail = if (freeBytes >= 0) {
                    stringResource(R.string.share_copy_size, copySize, Format.size(freeBytes))
                } else {
                    stringResource(R.string.share_copy_size_only, copySize)
                },
                tone = BannerTone.Info,
            ) {
                if (canAllowAccess) {
                    PillButton(stringResource(R.string.share_copy_allow), onClick = onAllowAccess, style = PillStyle.Outline, small = true)
                }
            }
        }
    }

    Spacer(Modifier.height(Spacing.lg))
    val trackersLabel = stringResource(R.string.share_trackers_label)
    Text(trackersLabel, style = StorrentTheme.type.bodyMedium, color = colors.foreground)
    Spacer(Modifier.height(Spacing.sm))
    OutlinedTextField(
        value = trackers,
        onValueChange = onTrackersChange,
        enabled = !loading,
        isError = trackersInvalid,
        minLines = 3,
        textStyle = StorrentTheme.type.mono.copy(color = colors.foreground),
        placeholder = { Text(stringResource(R.string.share_trackers_placeholder), style = StorrentTheme.type.mono, color = colors.mutedForeground) },
        shape = RoundedCornerShape(Radius.row),
        colors = OutlinedTextFieldDefaults.colors(
            focusedBorderColor = colors.ring,
            unfocusedBorderColor = colors.border,
            errorBorderColor = colors.destructiveText,
            cursorColor = colors.foreground,
        ),
        modifier = Modifier
            .fillMaxWidth()
            .semantics { contentDescription = trackersLabel },
    )
    Spacer(Modifier.height(Spacing.xs))
    Text(stringResource(if (hasDefaultTrackers) R.string.share_trackers_hint_defaults else R.string.share_trackers_hint), style = StorrentTheme.type.small, color = colors.mutedForeground)
    Spacer(Modifier.height(Spacing.lg))
}

@Composable
private fun itemDetails(item: PickedItem): String {
    val size = Format.size(item.bytes)
    val details = when {
        !item.isFolder -> size
        item.countIsPartial -> stringResource(R.string.share_folder_details_partial, item.files, size)
        else -> pluralStringResource(R.plurals.share_folder_details, item.files, item.files, size)
    }
    return if (item.parent.isNullOrEmpty()) details else details + Format.SEPARATOR + item.parent
}

@Composable
private fun WorkingStep(copying: Boolean, progress: Float) {
    val percent = (progress.coerceIn(0f, 1f) * 100).toInt()
    ScreenText(stringResource(if (copying) R.string.share_copying_text else R.string.share_reading_text))
    Spacer(Modifier.height(Spacing.xl))
    Text(
        stringResource(if (copying) R.string.share_copying else R.string.share_reading, percent),
        style = StorrentTheme.type.body,
        color = StorrentTheme.colors.foreground,
    )
    Spacer(Modifier.height(Spacing.sm))
    ProgressBar(progress = progress, tone = ProgressTone.Brand)
}

@Composable
private fun ReadyStep(magnetLink: String, description: String, canSave: Boolean, onSend: () -> Unit, onSave: () -> Unit) {
    val colors = StorrentTheme.colors
    val label = stringResource(R.string.share_magnet_label)
    ScreenText(description)
    Spacer(Modifier.height(Spacing.lg))
    Text(label, style = StorrentTheme.type.bodyMedium, color = colors.foreground)
    Spacer(Modifier.height(Spacing.sm))
    SelectionContainer(
        Modifier
            .fillMaxWidth()
            .border(1.dp, colors.border, RoundedCornerShape(Radius.row))
            .padding(Spacing.md)
            .semantics { contentDescription = label },
    ) {
        Text(magnetLink, style = StorrentTheme.type.mono, color = colors.foreground, maxLines = 4, overflow = TextOverflow.Ellipsis)
    }
    Spacer(Modifier.height(Spacing.sm))
    Text(stringResource(R.string.share_ready_hint), style = StorrentTheme.type.small, color = colors.mutedForeground)
    Spacer(Modifier.height(Spacing.lg))
    Row(horizontalArrangement = Arrangement.spacedBy(Spacing.sm), verticalAlignment = Alignment.CenterVertically) {
        PillButton(stringResource(R.string.share_send_link), onClick = onSend, style = PillStyle.Outline, small = true, icon = StorrentIcons.Link)
        PillButton(stringResource(R.string.share_save_torrent), onClick = onSave, style = PillStyle.Outline, small = true, enabled = canSave, icon = StorrentIcons.Download)
    }
    if (!canSave) {
        Spacer(Modifier.height(Spacing.xs))
        Text(stringResource(R.string.share_save_unavailable), style = StorrentTheme.type.small, color = colors.mutedForeground)
    }
}

/** "Holiday photos.torrent". Characters that file systems do not allow become "_". */
internal fun torrentFileName(name: String): String {
    val safe = name.replace(Regex("""[\\/:*?"<>|\x00-\x1f]"""), "_").trim().trim('.')
    return (safe.ifEmpty { "shared" }) + ".torrent"
}
