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

package io.github.kukrejakushagra.storrent.engine

import java.io.File
import java.io.IOException

/**
 * What the engine keeps between runs, in one folder (filesDir/engine on the phone):
 * "<id>.resume" (libtorrent resume data with the info dictionary), "<id>.torrent" (the .torrent file when
 * sTorrent has it), "<id>.speed" (the speed history, see SpeedHistory.kt), "shared.txt" (ids of torrents made by Share) and "session.dat" (DHT state).
 * Plain file operations only, so it has unit tests without the native library.
 */
class ResumeStore(val dir: File) {
    private val sharedFile = File(dir, "shared.txt")
    val sessionFile = File(dir, "session.dat")

    /** The folder for metadata downloads of magnet links that are not added yet. */
    val fetchDir = File(dir, "fetch")

    fun resumeFile(id: String) = File(dir, "$id$RESUME_SUFFIX")

    fun torrentFile(id: String) = File(dir, "$id$TORRENT_SUFFIX")

    fun speedFile(id: String) = File(dir, "$id$SPEED_SUFFIX")

    /** Ids of all saved torrents. */
    fun savedIds(): List<String> = dir.listFiles().orEmpty()
        .filter { it.isFile && it.name.endsWith(RESUME_SUFFIX) }
        .map { it.name.removeSuffix(RESUME_SUFFIX) }
        .filter { isValidId(it) }
        .sorted()

    fun readResume(id: String): ByteArray? = readOrNull(resumeFile(id))

    fun writeResume(id: String, data: ByteArray) = writeAtomically(resumeFile(id), data)

    fun readTorrent(id: String): ByteArray? = readOrNull(torrentFile(id))

    fun writeTorrent(id: String, data: ByteArray) = writeAtomically(torrentFile(id), data)

    fun readSpeed(id: String): TorrentSpeedHistory? = readOrNull(speedFile(id))?.let { TorrentSpeedHistory.decode(it) }

    fun writeSpeed(id: String, data: ByteArray) = writeAtomically(speedFile(id), data)

    fun readSession(): ByteArray? = readOrNull(sessionFile)

    fun writeSession(data: ByteArray) = writeAtomically(sessionFile, data)

    fun sharedIds(): Set<String> = try {
        if (sharedFile.isFile) sharedFile.readLines().map { it.trim() }.filter { isValidId(it) }.toSet() else emptySet()
    } catch (_: IOException) {
        emptySet()
    }

    fun writeSharedIds(ids: Set<String>) {
        writeAtomically(sharedFile, ids.sorted().joinToString("") { "$it\n" }.toByteArray())
    }

    /** Removes everything kept for a torrent. */
    fun forget(id: String) {
        resumeFile(id).delete()
        torrentFile(id).delete()
        speedFile(id).delete()
        val shared = sharedIds()
        if (id in shared) {
            writeSharedIds(shared - id)
        }
    }

    private fun readOrNull(file: File): ByteArray? = try {
        if (file.isFile) file.readBytes() else null
    } catch (_: IOException) {
        null
    }

    /** Writes to a temporary file first, so a crash never leaves half a file behind. */
    fun writeAtomically(file: File, data: ByteArray): Boolean = try {
        file.parentFile?.mkdirs()
        val temporary = File(file.parentFile, "${file.name}.tmp")
        temporary.writeBytes(data)
        if (!temporary.renameTo(file)) {
            file.delete()
            temporary.renameTo(file)
        } else {
            true
        }
    } catch (_: IOException) {
        false
    }

    companion object {
        private const val RESUME_SUFFIX = ".resume"
        private const val TORRENT_SUFFIX = ".torrent"
        private const val SPEED_SUFFIX = ".speed"

        /** A v1 (40 characters) or v2 (64 characters) info-hash in lower-case hex. */
        fun isValidId(id: String): Boolean =
            ((id.length == 40) || (id.length == 64)) && id.all { (it in '0'..'9') || (it in 'a'..'f') }
    }
}
