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

package io.github.kukrejakushagra.storrent.ui.main

import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import io.github.kukrejakushagra.storrent.AppGraph
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.ui.AppPlatform
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.LocalPlatform
import io.github.kukrejakushagra.storrent.ui.Screen
import io.github.kukrejakushagra.storrent.ui.TrackersRequest
import io.github.kukrejakushagra.storrent.ui.share.ShareStart
import io.github.kukrejakushagra.storrent.util.Format
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.launch
import java.io.File

/** The actions of a torrent's menu and of the details, with their toasts. The list and the details share them. */
class TorrentActions(
    private val engine: Engine,
    private val platform: AppPlatform,
    private val state: AppState,
    private val scope: CoroutineScope,
) {
    private val toast = state.toast

    /** The pause or resume button of a card or of the details. */
    fun toggle(torrent: TorrentSnapshot) {
        if (Format.isRunning(torrent.state)) {
            engine.pause(listOf(torrent.id))
            toast.show(Format.pausedToastTitle(1), torrent.name)
        } else {
            engine.resume(listOf(torrent.id))
            platform.ensureServiceRunning()
            toast.show(Format.resumedToastTitle(1), torrent.name)
        }
    }

    fun pause(ids: Collection<String>) {
        engine.pause(ids)
        toast.show(Format.pausedToastTitle(ids.size))
    }

    fun resume(ids: Collection<String>) {
        engine.resume(ids)
        platform.ensureServiceRunning()
        toast.show(Format.resumedToastTitle(ids.size))
    }

    fun openFolder(torrent: TorrentSnapshot) {
        openFolder(File(torrent.savePath))
    }

    fun openFolder(dir: File) {
        if (platform.openFolder(dir)) {
            toast.show("Folder opened", Format.friendlyPath(dir.absolutePath))
        } else {
            toast.show("No app can open this folder", "Open ${Format.friendlyPath(dir.absolutePath)} in the Files app.")
        }
    }

    fun openFile(file: File) {
        if (!platform.openFile(file)) {
            toast.show("No app can open this file", file.name)
        }
    }

    fun copyMagnet(torrent: TorrentSnapshot) {
        val link = engine.magnetLink(torrent.id) ?: return noMagnet()
        platform.copyToClipboard("Magnet link", link)
        toast.show("Magnet link copied", torrent.name)
    }

    fun sendMagnet(torrent: TorrentSnapshot) {
        val link = engine.magnetLink(torrent.id) ?: return noMagnet()
        platform.shareText(link, "Send magnet link")
    }

    private fun noMagnet() {
        toast.show("No magnet link yet", "sTorrent needs the torrent details first.")
    }

    fun share(torrent: TorrentSnapshot) {
        state.navigate(Screen.Share(ShareStart.Existing(torrent.id)))
    }

    fun copyName(torrent: TorrentSnapshot) {
        platform.copyToClipboard("Name", torrent.name)
        toast.show("Name copied", torrent.name)
    }

    fun addTrackers(torrent: TorrentSnapshot) {
        state.trackersRequest = TrackersRequest(listOf(torrent.id), torrent.name, toAllTorrents = false)
    }

    fun addTrackersToAll() {
        state.trackersRequest = TrackersRequest(emptyList(), "", toAllTorrents = true)
    }

    fun copyTracker(url: String) {
        platform.copyToClipboard("Tracker address", url)
        toast.show("Tracker address copied", url)
    }

    /** Copies every tracker address, one per line, ready for "Add trackers" in this or another app. */
    fun copyTrackers(torrent: TorrentSnapshot, urls: List<String>) {
        if (urls.isEmpty()) {
            return
        }
        platform.copyToClipboard("Tracker addresses", urls.joinToString("\n"))
        toast.show(Format.trackersCopiedToastTitle(urls.size), torrent.name)
    }

    /** Removes one tracker. The toast offers "Undo", which adds it again. */
    fun removeTracker(torrent: TorrentSnapshot, url: String) {
        engine.removeTrackers(torrent.id, listOf(url))
        toast.showWithAction("Tracker removed", "Undo") { engine.addTrackers(listOf(torrent.id), listOf(url)) }
    }

    fun copyPeer(endpoint: String) {
        platform.copyToClipboard("Peer address", endpoint)
        toast.show("Peer address copied", endpoint)
    }

    /** Copies the address and port of every peer shown, one per line. */
    fun copyPeers(torrent: TorrentSnapshot, endpoints: List<String>) {
        if (endpoints.isEmpty()) {
            return
        }
        platform.copyToClipboard("Peer addresses", endpoints.joinToString("\n"))
        toast.show(Format.peersCopiedToastTitle(endpoints.size), torrent.name)
    }

    /** "Ask trackers for peers now": announces to every tracker and to DHT at once, without waiting for the next turn. */
    fun askForPeers(torrent: TorrentSnapshot) {
        scope.launch {
            val trackers = engine.reannounce(torrent.id)
            toast.show(Format.askedForPeersToastTitle(trackers), torrent.name)
        }
    }

    fun checkFilesAgain(torrent: TorrentSnapshot) {
        engine.recheck(listOf(torrent.id))
        toast.show("Checking files again", torrent.name)
    }

    fun remove(ids: List<String>) {
        state.removeIds = ids
    }
}

@Composable
fun rememberTorrentActions(state: AppState): TorrentActions {
    val platform = LocalPlatform.current
    val engine = AppGraph.engine
    val scope = rememberCoroutineScope()
    return remember(state, platform, engine, scope) { TorrentActions(engine, platform, state, scope) }
}
