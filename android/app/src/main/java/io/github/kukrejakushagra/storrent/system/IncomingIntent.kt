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

import android.content.Context
import android.content.Intent
import android.net.Uri
import android.provider.OpenableColumns
import androidx.core.content.IntentCompat
import io.github.kukrejakushagra.storrent.engine.TorrentSource
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import java.io.ByteArrayOutputStream
import java.io.FileNotFoundException
import java.io.IOException
import java.io.InputStream

// Turns an incoming Intent (magnet link, .torrent file, shared text) into a torrent source.
sealed interface Incoming {
    data class Source(val source: TorrentSource) : Incoming

    /** A plain sentence for the add sheet, for example "holiday.torrent is damaged or is not a torrent file." */
    data class Problem(val message: String) : Incoming
}

object IncomingIntent {
    /** .torrent files are small; anything bigger is not one. */
    const val MAX_TORRENT_FILE_BYTES = 32 * 1024 * 1024

    private val MAGNET = Regex("""magnet:\?[^\s"'<>]+""", RegexOption.IGNORE_CASE)

    /**
     * Null when the intent carries nothing for sTorrent (for example the launcher intent).
     * This reads content:// files, which are small; prefer [parseAsync] from a coroutine.
     *
     * Web addresses (http and https) of .torrent files are not downloaded: the browser downloads them,
     * and the owner opens the downloaded file. This keeps parse() quick and needs no network code.
     */
    fun parse(context: Context, intent: Intent?): Incoming? {
        if (intent == null) {
            return null
        }
        return when (intent.action) {
            Intent.ACTION_VIEW -> parseView(context, intent.data)
            Intent.ACTION_SEND -> parseSend(context, intent)
            else -> null
        }
    }

    /** [parse] on a background thread. */
    suspend fun parseAsync(context: Context, intent: Intent?): Incoming? = withContext(Dispatchers.IO) { parse(context, intent) }

    private fun parseView(context: Context, uri: Uri?): Incoming? {
        uri ?: return null
        return when (uri.scheme?.lowercase()) {
            "magnet" -> Incoming.Source(TorrentSource.Magnet(uri.toString()))
            "content", "file" -> readTorrent(context, uri)
            "http", "https" -> Incoming.Problem(WEB_ADDRESS)
            else -> null
        }
    }

    private fun parseSend(context: Context, intent: Intent): Incoming? {
        val stream = IntentCompat.getParcelableExtra(intent, Intent.EXTRA_STREAM, Uri::class.java)
        if (stream != null) {
            return readTorrent(context, stream)
        }
        val text = intent.getCharSequenceExtra(Intent.EXTRA_TEXT)?.toString() ?: return null
        extractMagnet(text)?.let { return Incoming.Source(TorrentSource.Magnet(it)) }
        return if (text.trim().startsWith("http", ignoreCase = true) && text.trim().endsWith(".torrent", ignoreCase = true)) {
            Incoming.Problem(WEB_ADDRESS)
        } else {
            Incoming.Problem("This text has no magnet link. Copy the whole link, starting with magnet:?xt=")
        }
    }

    /** The first magnet link in a text, for example in a shared message. */
    fun extractMagnet(text: String): String? = MAGNET.find(text)?.value?.trimEnd('.', ',', ';', ')', ']')

    /** A quick check that bytes look like a bencoded dictionary with an "info" key. The engine checks the rest. */
    fun looksLikeTorrent(bytes: ByteArray): Boolean {
        if (bytes.size < MIN_TORRENT_BYTES || bytes[0] != 'd'.code.toByte()) {
            return false
        }
        val key = "4:info".toByteArray()
        outer@ for (start in 0..(bytes.size - key.size)) {
            for (offset in key.indices) {
                if (bytes[start + offset] != key[offset]) {
                    continue@outer
                }
            }
            return true
        }
        return false
    }

    private fun readTorrent(context: Context, uri: Uri): Incoming {
        val name = displayName(context, uri)
        val bytes = try {
            context.contentResolver.openInputStream(uri)?.use { readLimited(it) }
        } catch (_: FileNotFoundException) {
            return Incoming.Problem("$name no longer exists. Download it again, then open it.")
        } catch (_: SecurityException) {
            return Incoming.Problem("sTorrent may not read $name. Open it again from your file manager.")
        } catch (_: IOException) {
            return Incoming.Problem("sTorrent could not read $name. Open it again from your file manager.")
        } ?: return Incoming.Problem("sTorrent could not read $name. Open it again from your file manager.")
        if (bytes.size > MAX_TORRENT_FILE_BYTES) {
            return Incoming.Problem("$name is too large to be a torrent file.")
        }
        if (!looksLikeTorrent(bytes)) {
            return Incoming.Problem("$name is damaged or is not a torrent file.")
        }
        return Incoming.Source(TorrentSource.TorrentFile(bytes, name))
    }

    /** Reads at most one byte more than the limit, so a huge file is not read to the end. */
    private fun readLimited(input: InputStream): ByteArray {
        val buffer = ByteArrayOutputStream()
        val chunk = ByteArray(64 * 1024)
        while (buffer.size() <= MAX_TORRENT_FILE_BYTES) {
            val count = input.read(chunk)
            if (count < 0) {
                break
            }
            buffer.write(chunk, 0, count)
        }
        return buffer.toByteArray()
    }

    private fun displayName(context: Context, uri: Uri): String {
        val fromProvider = if (uri.scheme == "content") {
            try {
                context.contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { cursor ->
                    if (cursor.moveToFirst() && !cursor.isNull(0)) cursor.getString(0) else null
                }
            } catch (_: RuntimeException) {
                null
            }
        } else {
            null
        }
        return fromProvider?.takeIf { it.isNotBlank() }
            ?: uri.lastPathSegment?.substringAfterLast('/')?.takeIf { it.isNotBlank() }
            ?: "This file"
    }

    private const val MIN_TORRENT_BYTES = 10
    private const val WEB_ADDRESS = "Web addresses are not supported. Download the .torrent file and open it."
}
