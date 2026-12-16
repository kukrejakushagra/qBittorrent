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

package io.github.kukrejakushagra.storrent.system

import android.app.Activity
import android.content.ActivityNotFoundException
import android.content.ClipData
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.provider.DocumentsContract
import android.util.Log
import android.webkit.MimeTypeMap
import androidx.core.content.FileProvider
import java.io.File

// Opens downloaded files and folders in other apps, and the Android share sheet.
object FileOpener {
    private const val TAG = "FileOpener"
    private const val EXTERNAL_STORAGE_AUTHORITY = "com.android.externalstorage.documents"

    /** The FileProvider authority from the manifest: "<applicationId>.files". */
    fun authority(context: Context): String = "${context.packageName}.files"

    /** A content:// address that other apps may read, or null when the file is outside the shared paths. */
    fun contentUri(context: Context, file: File): Uri? = try {
        FileProvider.getUriForFile(context, authority(context), file)
    } catch (e: IllegalArgumentException) {
        Log.w(TAG, "No content address for ${file.path}", e)
        null
    }

    /** The MIME type of a file name, from its extension. */
    fun mimeTypeOf(fileName: String): String {
        val extension = fileName.substringAfterLast('.', "").lowercase()
        if (extension.isEmpty()) {
            return "application/octet-stream"
        }
        if (extension == "torrent") {
            return "application/x-bittorrent"
        }
        return MimeTypeMap.getSingleton().getMimeTypeFromExtension(extension) ?: "application/octet-stream"
    }

    /** Opens a finished file with the app Android picks. Returns false when no app can open it. */
    fun openFile(context: Context, file: File): Boolean {
        if (!file.isFile) {
            return false
        }
        val uri = contentUri(context, file) ?: return false
        val intent = Intent(Intent.ACTION_VIEW)
            .setDataAndType(uri, mimeTypeOf(file.name))
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        return start(context, intent)
    }

    /** Opens a folder in the Files app, where possible. Returns false when no app can show it. */
    fun openFolder(context: Context, dir: File): Boolean {
        val target = if (dir.isFile) dir.parentFile ?: dir else dir
        val documentId = documentIdOf(target, Environment.getExternalStorageDirectory())
        val attempts = ArrayList<Intent>()
        if (documentId != null) {
            val uri = DocumentsContract.buildDocumentUri(EXTERNAL_STORAGE_AUTHORITY, documentId)
            attempts += Intent(Intent.ACTION_VIEW).setDataAndType(uri, DocumentsContract.Document.MIME_TYPE_DIR)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
            attempts += Intent(Intent.ACTION_VIEW, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        contentUri(context, target)?.let { uri ->
            attempts += Intent(Intent.ACTION_VIEW).setDataAndType(uri, "resource/folder").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        // The Files app at its start page, when it cannot open the folder itself.
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            attempts += Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_APP_FILES)
        }
        attempts += Intent(Intent.ACTION_VIEW, DocumentsContract.buildRootUri(EXTERNAL_STORAGE_AUTHORITY, "primary"))
        return attempts.any { start(context, it) }
    }

    /**
     * The document id of the external storage provider for a path on the primary volume, for example
     * "primary:Download/sTorrent" for /storage/emulated/0/Download/sTorrent. Null for other volumes.
     */
    fun documentIdOf(path: File, primaryRoot: File): String? {
        val root = primaryRoot.absolutePath.trimEnd('/')
        val full = path.absolutePath.trimEnd('/')
        return when {
            full == root -> "primary:"
            full.startsWith("$root/") -> "primary:" + full.removePrefix("$root/")
            else -> null
        }
    }

    /** Opens the Android share sheet with a text, for example a magnet link. */
    fun shareText(context: Context, text: String, title: String) {
        val send = Intent(Intent.ACTION_SEND)
            .setType("text/plain")
            .putExtra(Intent.EXTRA_TEXT, text)
        start(context, Intent.createChooser(send, title))
    }

    /** Opens the Android share sheet with a file, for example a made .torrent file. */
    fun shareFile(context: Context, file: File, mimeType: String, title: String) {
        val uri = contentUri(context, file) ?: return
        val send = Intent(Intent.ACTION_SEND)
            .setType(mimeType)
            .putExtra(Intent.EXTRA_STREAM, uri)
            .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        send.clipData = ClipData.newRawUri(file.name, uri)
        val chooser = Intent.createChooser(send, title).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        start(context, chooser)
    }

    private fun start(context: Context, intent: Intent): Boolean = try {
        if (context !is Activity) {
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        context.startActivity(intent)
        true
    } catch (_: ActivityNotFoundException) {
        false
    } catch (e: SecurityException) {
        Log.w(TAG, "No permission to open ${intent.data}", e)
        false
    }
}
