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

import android.content.Context
import android.database.Cursor
import android.net.Uri
import android.provider.DocumentsContract
import android.provider.OpenableColumns
import io.github.kukrejakushagra.storrent.R

/** Counting stops here, so that a huge folder does not hold up the screen. Same limit as the desktop. */
internal const val MAX_COUNTED_FILES = 100_000

/** What step 1 shows about a picked file or folder. */
internal data class PickedItem(
    val name: String,
    val isFolder: Boolean,
    /** Files that will be in the torrent. Hidden files are left out, as the torrent leaves them out too. */
    val files: Int,
    val bytes: Long,
    /** True when counting stopped at MAX_COUNTED_FILES. */
    val countIsPartial: Boolean = false,
    /** The folder that holds the item, for people ("Download/Holiday"), or null when Android does not say. */
    val parent: String? = null,
)

/** The tracker lines of the Trackers box. `firstInvalidLine` counts non-empty lines from 1; 0 means all are valid. */
internal data class TrackerLines(val lines: List<String>, val firstInvalidLine: Int)

private val TRACKER_ADDRESS = Regex("""^(?:udp|https?|wss)://\S+$""", RegexOption.IGNORE_CASE)

/** Same rule as MinimalUtils::parseTrackerLines on the desktop. */
internal fun parseTrackerLines(text: String): TrackerLines {
    val lines = text.split('\n').map { it.trim() }.filter { it.isNotEmpty() }
    val firstInvalid = lines.indexOfFirst { !TRACKER_ADDRESS.matches(it) }
    return TrackerLines(lines, if (firstInvalid < 0) 0 else firstInvalid + 1)
}

private const val EXTERNAL_STORAGE_AUTHORITY = "com.android.externalstorage.documents"

/**
 * Reads the name, the number of files and the size of a picked item through the documents provider.
 * `uri` is a document address for a file (OpenDocument) or a tree address for a folder (OpenDocumentTree).
 * Returns null when the item cannot be read, for example because it was deleted. Runs on the calling thread.
 */
internal fun describePickedItem(context: Context, uri: Uri, isFolder: Boolean): PickedItem? = runCatching {
    if (isFolder) describeTree(context, uri) else describeDocument(context, uri)
}.getOrNull()

private fun describeDocument(context: Context, uri: Uri): PickedItem? {
    val projection = arrayOf(OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE)
    return context.contentResolver.query(uri, projection, null, null, null)?.use { cursor ->
        if (!cursor.moveToFirst()) {
            return null
        }
        val name = cursor.stringOrNull(0) ?: uri.lastPathSegment.orEmpty()
        val size = cursor.longOrZero(1)
        val documentId = if (DocumentsContract.isDocumentUri(context, uri)) DocumentsContract.getDocumentId(uri) else null
        PickedItem(name = name, isFolder = false, files = 1, bytes = size, parent = parentOf(context, uri.authority, documentId))
    }
}

private fun describeTree(context: Context, treeUri: Uri): PickedItem? {
    val resolver = context.contentResolver
    val rootId = DocumentsContract.getTreeDocumentId(treeUri)
    val rootUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, rootId)
    val name = resolver.query(rootUri, arrayOf(DocumentsContract.Document.COLUMN_DISPLAY_NAME), null, null, null)?.use { cursor ->
        if (cursor.moveToFirst()) cursor.stringOrNull(0) else null
    } ?: return null

    val projection = arrayOf(
        DocumentsContract.Document.COLUMN_DOCUMENT_ID,
        DocumentsContract.Document.COLUMN_DISPLAY_NAME,
        DocumentsContract.Document.COLUMN_MIME_TYPE,
        DocumentsContract.Document.COLUMN_SIZE,
    )
    var files = 0
    var bytes = 0L
    var partial = false
    val folders = ArrayDeque<String>()
    folders.addLast(rootId)
    while (folders.isNotEmpty() && !partial) {
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, folders.removeLast())
        resolver.query(childrenUri, projection, null, null, null)?.use { cursor ->
            while (cursor.moveToNext()) {
                val childName = cursor.stringOrNull(1).orEmpty()
                if (childName.startsWith(".")) {
                    continue
                }
                val id = cursor.stringOrNull(0) ?: continue
                if (cursor.stringOrNull(2) == DocumentsContract.Document.MIME_TYPE_DIR) {
                    folders.addLast(id)
                    continue
                }
                files += 1
                bytes += cursor.longOrZero(3)
                if (files >= MAX_COUNTED_FILES) {
                    partial = true
                    break
                }
            }
        }
    }
    return PickedItem(name = name, isFolder = true, files = files, bytes = bytes, countIsPartial = partial, parent = parentOf(context, treeUri.authority, rootId))
}

/** "Download/Holiday" for "primary:Download/Holiday/beach.jpg" from the phone's own storage provider; null for other providers. */
private fun parentOf(context: Context, authority: String?, documentId: String?): String? {
    if ((authority != EXTERNAL_STORAGE_AUTHORITY) || (documentId == null) || !documentId.contains(':')) {
        return null
    }
    val volume = documentId.substringBefore(':')
    val path = documentId.substringAfter(':').trimEnd('/')
    val parent = path.substringBeforeLast('/', missingDelimiterValue = "")
    if (parent.isNotEmpty()) {
        return parent
    }
    return context.getString(if (volume == "primary") R.string.share_parent_phone else R.string.share_parent_card)
}

private fun Cursor.stringOrNull(column: Int): String? = if (isNull(column)) null else getString(column)

private fun Cursor.longOrZero(column: Int): Long = if (isNull(column)) 0L else getLong(column)
