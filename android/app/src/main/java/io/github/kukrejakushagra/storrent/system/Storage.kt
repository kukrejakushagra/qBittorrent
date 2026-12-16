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

import android.Manifest
import android.app.Activity
import android.content.ActivityNotFoundException
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.database.Cursor
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.os.storage.StorageManager
import android.provider.DocumentsContract
import android.provider.OpenableColumns
import android.provider.Settings
import android.util.Log
import androidx.core.content.ContextCompat
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.currentCoroutineContext
import kotlinx.coroutines.ensureActive
import kotlinx.coroutines.withContext
import java.io.File
import java.io.IOException

/** What the Share screen shows in step 1 for a picked file or folder. */
data class PickedItem(
    val name: String,
    val fileCount: Int,
    val size: Long,
    val isFolder: Boolean,
)

// Where files go, and how picked items become real paths for libtorrent.
// libtorrent reads and writes real paths, not content:// addresses. Without "All files access" sTorrent can
// write only to folders it creates itself (Download/sTorrent) and its own app folder.
object Storage {
    private const val TAG = "Storage"
    private const val EXTERNAL_STORAGE_AUTHORITY = "com.android.externalstorage.documents"
    private const val DOWNLOADS_AUTHORITY = "com.android.providers.downloads.documents"
    private const val PRIMARY_VOLUME = "primary"
    private const val COPY_BUFFER_SIZE = 256 * 1024

    /** The name of the folder inside the download folder where copies of shared items go. */
    const val SHARED_FOLDER_NAME = "Shared"

    @Volatile
    private var publicDefault: File? = null

    /** The folder used when Settings has no folder: Download/sTorrent, or the app's own folder if that cannot be written. */
    fun defaultDownloadDir(context: Context): File {
        publicDefault?.let { return it }
        val publicDir = File(publicDownloadsDir(), "sTorrent")
        if (isWritable(publicDir)) {
            publicDefault = publicDir
            return publicDir
        }
        // Not cached: the owner may still allow storage access (Android 9 and 10).
        return context.getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS) ?: File(context.filesDir, "Download")
    }

    @Suppress("DEPRECATION") // The only way to get the path; libtorrent needs a path.
    private fun publicDownloadsDir(): File = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS)

    /** The folder downloads go to now: the one from Settings, else the default. Creates it when needed. */
    fun downloadDir(context: Context, settingsPath: String): File {
        if (settingsPath.isEmpty()) {
            return defaultDownloadDir(context)
        }
        val dir = File(settingsPath)
        dir.mkdirs()
        return dir
    }

    /** The download folder of the current settings. */
    fun currentDownloadDir(context: Context): File =
        downloadDir(context, if (AppGraph.isInstalled) AppGraph.settings.settings.value.downloadDir else "")

    /** Free bytes in the file system that holds `dir`, also when `dir` does not exist yet. */
    fun freeSpace(dir: File): Long {
        var existing: File? = dir.absoluteFile
        while ((existing != null) && !existing.exists()) {
            existing = existing.parentFile
        }
        return existing?.usableSpace ?: 0L
    }

    /** True when the folder exists or can be made, and a file can be written into it and deleted again. */
    fun isWritable(dir: File): Boolean {
        if (!(dir.isDirectory || dir.mkdirs())) {
            return false
        }
        val probe = File(dir, ".storrent-probe-${System.nanoTime()}")
        return try {
            probe.writeBytes(byteArrayOf(1))
            probe.delete()
        } catch (_: IOException) {
            false
        } catch (_: SecurityException) {
            false
        } finally {
            probe.delete()
        }
    }

    /** True when "All files access" is granted (Android 11 and later), or storage access on Android 9 and 10. */
    fun hasAllFilesAccess(context: Context): Boolean = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
        // isExternalStorageManager() throws when Android reports no shared storage (no volume mounted).
        runCatching { Environment.isExternalStorageManager() }.getOrDefault(false)
    } else {
        ContextCompat.checkSelfPermission(context, Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED
    }

    /**
     * True on Android 9 and 10, where "All files access" does not exist. There the screens ask for the runtime
     * permission [LEGACY_STORAGE_PERMISSION] instead (with an ActivityResultContracts.RequestPermission launcher).
     */
    val needsLegacyStoragePermission: Boolean get() = Build.VERSION.SDK_INT < Build.VERSION_CODES.R

    const val LEGACY_STORAGE_PERMISSION = Manifest.permission.WRITE_EXTERNAL_STORAGE

    /**
     * Opens the system page where the owner allows "All files access" for sTorrent (Android 11 and later).
     * Returns false on Android 9 and 10 (use [LEGACY_STORAGE_PERMISSION]) or when no page can be opened.
     */
    fun requestAllFilesAccess(context: Context): Boolean {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            return false
        }
        val forApp = Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:${context.packageName}"))
        val general = Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION)
        return startFirst(context, listOf(forApp, general))
    }

    /** Opens the battery settings, for "Run with the screen off". */
    fun openBatterySettings(context: Context): Boolean =
        startFirst(context, listOf(Intent(Settings.ACTION_IGNORE_BATTERY_OPTIMIZATION_SETTINGS), Intent(Settings.ACTION_SETTINGS)))

    private fun startFirst(context: Context, intents: List<Intent>): Boolean {
        for (intent in intents) {
            try {
                if (context !is Activity) {
                    intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                }
                context.startActivity(intent)
                return true
            } catch (_: ActivityNotFoundException) {
                continue
            } catch (_: SecurityException) {
                continue
            }
        }
        return false
    }

    /** The real path of a folder picked with the system folder picker, or null when it cannot be used. */
    fun pathOfPickedFolder(context: Context, treeUri: Uri): File? {
        val documentId = try {
            DocumentsContract.getTreeDocumentId(treeUri)
        } catch (_: IllegalArgumentException) {
            return null
        }
        val dir = fileOfDocument(context, treeUri.authority, documentId) ?: return null
        return dir.takeIf { it.isDirectory && isWritable(it) }
    }

    /** The real path of a picked document (a file or a folder), or null when it has none that sTorrent can use. */
    fun pathOfPickedItem(context: Context, uri: Uri, isFolder: Boolean): File? {
        val documentId = try {
            if (isFolder) DocumentsContract.getTreeDocumentId(uri) else DocumentsContract.getDocumentId(uri)
        } catch (_: IllegalArgumentException) {
            return null
        }
        return fileOfDocument(context, uri.authority, documentId)?.takeIf { it.exists() && it.canRead() }
    }

    private fun fileOfDocument(context: Context, authority: String?, documentId: String): File? = when (authority) {
        EXTERNAL_STORAGE_AUTHORITY -> fileOfExternalStorageDocument(documentId, Environment.getExternalStorageDirectory()) { uuid ->
            volumeDirectory(context, uuid)
        }
        DOWNLOADS_AUTHORITY -> fileOfDownloadsDocument(documentId, publicDownloadsDir())
        else -> null
    }

    /**
     * Resolves a document id of the external storage provider, for example "primary:Download/x" or
     * "1234-5678:Music", to a path. `volumeRoot` finds the folder of a removable volume by its UUID.
     */
    fun fileOfExternalStorageDocument(documentId: String, primaryRoot: File, volumeRoot: (String) -> File?): File? {
        val colon = documentId.indexOf(':')
        if (colon <= 0) {
            return null
        }
        val volume = documentId.substring(0, colon)
        val relative = documentId.substring(colon + 1).trim('/')
        val root = if (volume.equals(PRIMARY_VOLUME, ignoreCase = true)) primaryRoot else (volumeRoot(volume) ?: return null)
        if (relative.split('/').any { it == ".." }) {
            return null
        }
        return if (relative.isEmpty()) root else File(root, relative)
    }

    /** Resolves a document id of the Downloads provider: "raw:/storage/…" or "downloads" (the folder itself). */
    fun fileOfDownloadsDocument(documentId: String, downloadsRoot: File): File? = when {
        documentId.startsWith("raw:") -> File(documentId.removePrefix("raw:"))
        documentId == "downloads" -> downloadsRoot
        else -> null
    }

    private fun volumeDirectory(context: Context, uuid: String): File? {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            val manager = context.getSystemService(StorageManager::class.java) ?: return null
            return manager.storageVolumes.firstOrNull { it.uuid.equals(uuid, ignoreCase = true) }?.directory
        }
        return File("/storage/$uuid").takeIf { it.isDirectory }
    }

    /** One file of a picked folder, found through the document provider. */
    private class Entry(val documentId: String, val relativePath: String, val size: Long)

    /** Name, number of files and size of a picked file or folder, for step 1 of Share. Reads the provider: call off the main thread. */
    suspend fun describePicked(context: Context, uri: Uri, isFolder: Boolean): PickedItem? = withContext(Dispatchers.IO) {
        try {
            if (isFolder) {
                val rootId = DocumentsContract.getTreeDocumentId(uri)
                val name = queryName(context, DocumentsContract.buildDocumentUriUsingTree(uri, rootId)) ?: return@withContext null
                val entries = listTree(context, uri, rootId, "")
                PickedItem(name, entries.size, entries.sumOf { it.size }, isFolder = true)
            } else {
                val name = queryName(context, uri) ?: return@withContext null
                PickedItem(name, 1, querySize(context, uri), isFolder = false)
            }
        } catch (e: RuntimeException) {
            Log.w(TAG, "The picked item cannot be read", e)
            null
        }
    }

    /** True when sharing this item needs a copy first (no All files access, or no real path for it). */
    fun needsCopyForSharing(context: Context, uri: Uri, isFolder: Boolean): Boolean =
        !hasAllFilesAccess(context) || (pathOfPickedItem(context, uri, isFolder) == null)

    /**
     * Makes a picked file or folder readable for the torrent maker. With All files access this is the item itself;
     * otherwise the item is copied into the "Shared" folder inside the download folder. `onProgress` gets 0..1
     * (called on a background thread). The failure message is a plain sentence for the screen.
     */
    suspend fun prepareForSharing(context: Context, uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): Result<File> =
        withContext(Dispatchers.IO) {
            if (hasAllFilesAccess(context)) {
                pathOfPickedItem(context, uri, isFolder)?.let {
                    onProgress(1f)
                    return@withContext Result.success(it)
                }
            }
            try {
                Result.success(copyForSharing(context, uri, isFolder, onProgress))
            } catch (e: IOException) {
                Result.failure(e)
            } catch (e: SecurityException) {
                Result.failure(IOException("sTorrent may no longer read this item. Choose it again.", e))
            } catch (e: IllegalArgumentException) {
                Result.failure(IOException("This file or folder does not exist. It may have been moved or deleted. Choose it again.", e))
            }
        }

    private suspend fun copyForSharing(context: Context, uri: Uri, isFolder: Boolean, onProgress: (Float) -> Unit): File {
        val sharedRoot = File(currentDownloadDir(context), SHARED_FOLDER_NAME)
        if (!(sharedRoot.isDirectory || sharedRoot.mkdirs())) {
            throw IOException("sTorrent cannot write to ${sharedRoot.path}. Choose another download folder in Settings.")
        }
        val entries: List<Entry>
        val name: String
        if (isFolder) {
            val rootId = DocumentsContract.getTreeDocumentId(uri)
            name = queryName(context, DocumentsContract.buildDocumentUriUsingTree(uri, rootId)) ?: throw notFound()
            entries = listTree(context, uri, rootId, "")
        } else {
            name = queryName(context, uri) ?: throw notFound()
            entries = listOf(Entry("", name, querySize(context, uri)))
        }
        val safeName = safeFileName(name)
        val total = entries.sumOf { it.size }
        val existing = File(sharedRoot, safeName)
        // The same item copied before: share that copy again, so the owner gets "Already shared".
        if (existing.exists() && sameContent(existing, entries, isFolder)) {
            onProgress(1f)
            return existing
        }
        val free = freeSpace(sharedRoot)
        if (total > free) {
            throw IOException("Not enough space. The copy needs ${Format.size(total)} and the phone has ${Format.size(free)} free.")
        }
        val target = uniqueTarget(sharedRoot, safeName)
        var copied = 0L
        try {
            for (entry in entries) {
                val source = if (isFolder) DocumentsContract.buildDocumentUriUsingTree(uri, entry.documentId) else uri
                val destination = if (isFolder) File(target, entry.relativePath) else target
                destination.parentFile?.mkdirs()
                val input = context.contentResolver.openInputStream(source) ?: throw notFound()
                input.use { stream ->
                    destination.outputStream().use { output ->
                        val buffer = ByteArray(COPY_BUFFER_SIZE)
                        while (true) {
                            currentCoroutineContext().ensureActive()
                            val count = stream.read(buffer)
                            if (count < 0) {
                                break
                            }
                            output.write(buffer, 0, count)
                            copied += count
                            onProgress(if (total > 0) (copied.toFloat() / total).coerceIn(0f, 1f) else 0f)
                        }
                    }
                }
            }
            if (isFolder) {
                target.mkdirs()
            }
        } catch (e: Throwable) {
            target.deleteRecursively()
            throw e
        }
        onProgress(1f)
        return target
    }

    private fun notFound() = IOException("This file or folder does not exist. It may have been moved or deleted. Choose it again.")

    private fun sameContent(existing: File, entries: List<Entry>, isFolder: Boolean): Boolean {
        if (!isFolder) {
            return existing.isFile && (existing.length() == entries.single().size)
        }
        if (!existing.isDirectory) {
            return false
        }
        return entries.all { File(existing, it.relativePath).let { file -> file.isFile && (file.length() == it.size) } } &&
            (existing.walkTopDown().count { it.isFile } == entries.size)
    }

    private fun uniqueTarget(dir: File, name: String): File {
        var candidate = File(dir, name)
        var number = 2
        while (candidate.exists()) {
            val dot = name.lastIndexOf('.')
            val numbered = if (dot > 0) "${name.substring(0, dot)} ($number)${name.substring(dot)}" else "$name ($number)"
            candidate = File(dir, numbered)
            number++
        }
        return candidate
    }

    /** A name that is safe as one path part. */
    fun safeFileName(name: String): String {
        val cleaned = name.replace('/', '_').replace('\u0000', '_').trim()
        return if (cleaned.isEmpty() || (cleaned == ".") || (cleaned == "..")) "Shared item" else cleaned
    }

    private fun listTree(context: Context, treeUri: Uri, documentId: String, prefix: String): List<Entry> {
        val children = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, documentId)
        val columns = arrayOf(
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE,
            DocumentsContract.Document.COLUMN_SIZE,
        )
        val result = ArrayList<Entry>()
        context.contentResolver.query(children, columns, null, null, null)?.use { cursor ->
            while (cursor.moveToNext()) {
                val childId = cursor.getString(0) ?: continue
                val name = safeFileName(cursor.getString(1) ?: continue)
                val path = if (prefix.isEmpty()) name else "$prefix/$name"
                if (cursor.getString(2) == DocumentsContract.Document.MIME_TYPE_DIR) {
                    result += listTree(context, treeUri, childId, path)
                } else {
                    result += Entry(childId, path, if (cursor.isNull(3)) 0L else cursor.getLong(3))
                }
            }
        }
        return result
    }

    private fun queryName(context: Context, uri: Uri): String? =
        queryFirst(context, uri, OpenableColumns.DISPLAY_NAME) { it.getString(0) }?.takeIf { it.isNotBlank() }
            ?: uri.lastPathSegment?.substringAfterLast('/')?.substringAfterLast(':')?.takeIf { it.isNotBlank() }

    private fun querySize(context: Context, uri: Uri): Long =
        queryFirst(context, uri, OpenableColumns.SIZE) { if (it.isNull(0)) null else it.getLong(0) } ?: 0L

    private fun <T> queryFirst(context: Context, uri: Uri, column: String, read: (Cursor) -> T?): T? = try {
        context.contentResolver.query(uri, arrayOf(column), null, null, null)?.use { cursor ->
            if (cursor.moveToFirst()) read(cursor) else null
        }
    } catch (_: RuntimeException) {
        null
    }
}
