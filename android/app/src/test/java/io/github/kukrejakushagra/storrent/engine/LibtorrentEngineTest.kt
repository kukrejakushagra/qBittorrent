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

import com.sun.net.httpserver.HttpServer
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.withTimeout
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Assume.assumeTrue
import org.junit.Before
import org.junit.BeforeClass
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import org.libtorrent4j.LibTorrent
import org.libtorrent4j.TorrentBuilder
import org.libtorrent4j.TorrentInfo
import org.libtorrent4j.swig.peer_info
import java.io.File
import java.net.InetAddress
import java.net.InetSocketAddress
import java.util.concurrent.atomic.AtomicInteger

/**
 * Runs the real engine on the JVM with the desktop build of libtorrent4j (Linux x86_64).
 * The tests are skipped where that native library cannot load.
 * The session is "offline" (network block), so the tests do not depend on the internet.
 */
class LibtorrentEngineTest {
    @get:Rule
    val temporary = TemporaryFolder()

    @Before
    fun needsNativeLibrary() {
        assumeTrue("The libtorrent4j Linux library is not available here", nativeReady)
    }

    private fun folderWithFiles(name: String, withHiddenFile: Boolean = true): File {
        val folder = temporary.newFolder(name)
        File(folder, "a.txt").writeText("Hello from sTorrent.\n".repeat(2000))
        File(folder, "sub").mkdirs()
        File(folder, "sub/b.bin").writeBytes(ByteArray(300_000) { (it % 251).toByte() })
        if (withHiddenFile) {
            File(folder, ".hidden").writeText("not shared")
        }
        return folder
    }

    private fun newEngine(store: File) = LibtorrentEngine(ResumeStore(store), "1.0.0").apply {
        setNetworkBlock(NetworkBlock.Offline)
    }

    private suspend fun Engine.awaitTorrents(predicate: (List<TorrentSnapshot>) -> Boolean): List<TorrentSnapshot> =
        withTimeout(TIMEOUT_MILLIS) { torrents.first(predicate) }

    /** The source bits that EngineMapping.peerSources reads are the ones of this libtorrent. */
    @Test
    fun peerSourceBitsMatchLibtorrent() {
        val native = listOf(peer_info.tracker, peer_info.dht, peer_info.pex, peer_info.lsd, peer_info.resume_data, peer_info.incoming)
        assertEquals(EngineMapping.PEER_SOURCE_BITS.map { it.first }, native.map { it.to_int() })
    }

    @Test
    fun torrentBuilderMakesHybridTorrents() {
        val folder = folderWithFiles("Hybrid")
        val bytes = TorrentBuilder().path(folder).generate().entry().bencode()
        val info = TorrentInfo(bytes)
        assertTrue(info.hasV1())
        assertTrue(info.hasV2())
        assertEquals("Hybrid", info.name())
    }

    @Test
    fun shareAddRestoreAndRemove() = runBlocking {
        val store = temporary.newFolder("engine")
        val downloads = temporary.newFolder("downloads")
        val shared = folderWithFiles("Holiday photos")
        val engine = newEngine(store)
        engine.start()
        assertTrue(engine.isStarted.value)

        // Share: a hybrid torrent in seed mode, remembered as shared.
        val progress = mutableListOf<Float>()
        val result = engine.share(shared, listOf("udp://tracker.example.org:1337/announce", ""), onProgress = { progress += it })
        assertTrue("$result", result is ShareResult.Shared)
        result as ShareResult.Shared
        assertEquals(40, result.id.length)
        assertTrue(result.magnetLink, result.magnetLink.contains("xt=urn:btih:${result.id}", ignoreCase = true))
        assertTrue(result.magnetLink, result.magnetLink.contains("xt=urn:btmh:1220", ignoreCase = true))
        assertEquals(1f, progress.last())
        val sharedRow = engine.awaitTorrents { list -> list.any { it.id == result.id } }.single { it.id == result.id }
        assertTrue(sharedRow.isShared)
        assertEquals("Holiday photos", sharedRow.name)
        assertEquals(listOf("a.txt", "b.bin"), sharedRow.fileNames.sorted())
        assertEquals(shared.parentFile!!.absolutePath, sharedRow.savePath)

        // The same folder again is "Already shared".
        val again = engine.share(shared, emptyList()) { }
        assertTrue("$again", again is ShareResult.AlreadyShared)
        assertEquals(result.id, (again as ShareResult.AlreadyShared).id)

        // Its .torrent file is hybrid, without the hidden file, and inspect() knows it is in the list.
        val torrentBytes = engine.torrentFile(result.id)
        assertNotNull(torrentBytes)
        val info = TorrentInfo(torrentBytes!!)
        assertTrue(info.hasV1() && info.hasV2())
        val inspected = engine.inspect(TorrentSource.TorrentFile(torrentBytes, "holiday.torrent"))
        assertEquals(InspectResult.AlreadyAdded(result.id, "Holiday photos"), inspected)

        // Details: files with paths relative to the root, the tracker, the magnet link.
        val details = withTimeout(TIMEOUT_MILLIS) { engine.details(result.id).first { it != null } }!!
        assertEquals(listOf("a.txt", "sub/b.bin"), details.files.map { it.path }.sorted())
        assertTrue(details.files.all { it.progress == 1f })
        assertEquals(listOf("udp://tracker.example.org:1337/announce"), details.trackers.map { it.url })
        assertEquals(result.magnetLink, details.magnetLink)

        // "Ask trackers for peers now" asks its one tracker; an unknown torrent asks none.
        assertEquals(1, engine.reannounce(result.id))
        assertEquals(0, engine.reannounce("0".repeat(40)))

        // Errors are plain sentences.
        assertEquals(
            InspectResult.Failed("bad.torrent is damaged or is not a torrent file."),
            engine.inspect(TorrentSource.TorrentFile("not a torrent".toByteArray(), "bad.torrent")),
        )
        val badMagnet = engine.inspect(TorrentSource.Magnet("magnet:?dn=nothing"))
        assertTrue("$badMagnet", badMagnet is InspectResult.Failed)

        // Add a .torrent file with one of two files skipped.
        val other = folderWithFiles("Other", withHiddenFile = false)
        val otherBytes = TorrentBuilder().path(other).generate().entry().bencode()
        val ready = engine.inspect(TorrentSource.TorrentFile(otherBytes, "other.torrent"))
        assertTrue("$ready", ready is InspectResult.Ready)
        val metadata = (ready as InspectResult.Ready).metadata
        assertEquals(listOf("a.txt", "sub/b.bin"), metadata.files.map { it.path })
        val added = engine.add(TorrentSource.TorrentFile(otherBytes, "other.torrent"), downloads, listOf(true, false))
        assertTrue("$added", added is AddResult.Added)
        val otherId = (added as AddResult.Added).id
        assertEquals(metadata.id, otherId)
        val addedDetails = withTimeout(TIMEOUT_MILLIS) { engine.details(otherId).first { it != null } }!!
        assertEquals(listOf(FilePriority.Normal, FilePriority.Skip), addedDetails.files.map { it.priority })
        assertEquals(
            AddResult.AlreadyAdded(otherId, "Other"),
            engine.add(TorrentSource.TorrentFile(otherBytes, "other.torrent"), downloads, null),
        )

        // File priority and pause.
        val visibleIndex = addedDetails.files[1].index
        engine.setFilePriority(otherId, visibleIndex, FilePriority.High)
        withTimeout(TIMEOUT_MILLIS) {
            engine.details(otherId).first { it?.files?.get(1)?.priority == FilePriority.High }
        }
        engine.pause(listOf(otherId))
        engine.awaitTorrents { list -> list.any { it.id == otherId && it.state == SimpleState.Paused } }

        // A magnet link without network waits for its details.
        val magnet = "magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=Example"
        val magnetAdded = engine.add(TorrentSource.Magnet(magnet), downloads, null)
        assertEquals(AddResult.Added("c9e15763f722f23e98a29decdfae341b98d53056", "Example"), magnetAdded)
        val magnetRow = engine.awaitTorrents { list -> list.any { it.id == "c9e15763f722f23e98a29decdfae341b98d53056" } }
            .single { it.id == "c9e15763f722f23e98a29decdfae341b98d53056" }
        assertEquals(SimpleState.FetchingMetadata, magnetRow.state)
        assertEquals(0L, magnetRow.wantedSize)

        engine.stop()
        assertFalse(engine.isStarted.value)
        assertTrue(File(store, "${result.id}.resume").isFile)
        assertTrue(File(store, "$otherId.resume").isFile)
        assertTrue(File(store, "$otherId.torrent").isFile)

        // A new engine restores everything without checking the files again.
        val restarted = newEngine(store)
        restarted.start()
        val restored = restarted.awaitTorrents { it.size == 3 }
        assertTrue(restored.single { it.id == result.id }.isShared)
        assertFalse(restored.single { it.id == otherId }.isShared)
        val pausedAgain = restarted.awaitTorrents { list -> list.any { it.id == otherId && it.state == SimpleState.Paused } }
        assertEquals(downloads.absolutePath, pausedAgain.single { it.id == otherId }.savePath)
        val restoredDetails = withTimeout(TIMEOUT_MILLIS) { restarted.details(otherId).first { it != null } }!!
        assertEquals(listOf(FilePriority.Normal, FilePriority.High), restoredDetails.files.map { it.priority })

        // Many priorities at once, as the folder menu and "Select none" set them.
        restarted.setFilePriorities(
            otherId,
            mapOf(restoredDetails.files[0].index to FilePriority.First, restoredDetails.files[1].index to FilePriority.Skip, 999 to FilePriority.High),
        )
        withTimeout(TIMEOUT_MILLIS) {
            restarted.details(otherId).first { details -> details?.files?.map { it.priority } == listOf(FilePriority.First, FilePriority.Skip) }
        }

        restarted.remove(listOf(otherId), deleteFiles = false)
        assertTrue(restarted.torrents.value.none { it.id == otherId })
        assertFalse(File(store, "$otherId.resume").exists())
        assertTrue(other.resolve("a.txt").isFile)
        restarted.stop()
    }

    /**
     * Three small trackers on this computer: two in a magnet link (each in a tier of its own) and one as a
     * default tracker. Every one of them must be asked for peers and show as working, not only the first
     * (libtorrent stops at the first tracker that answers unless it is told to ask all of them).
     */
    @Test
    fun asksEveryTrackerAndAddsTheDefaultTrackers() = runBlocking {
        val trackers = List(3) { LocalTracker() }
        try {
            val store = temporary.newFolder("engine")
            val downloads = temporary.newFolder("downloads")
            val engine = LibtorrentEngine(ResumeStore(store), "1.0.0")
            engine.applySettings(EngineSettings(defaultTrackers = listOf(trackers[2].url, trackers[0].url)))
            engine.start()
            val hash = "0123456789abcdef0123456789abcdef01234567"
            val magnet = "magnet:?xt=urn:btih:$hash&dn=Trackers&tr=${trackers[0].url}&tr=${trackers[1].url}"
            assertEquals(AddResult.Added(hash, "Trackers"), engine.add(TorrentSource.Magnet(magnet), downloads, null))

            val working = withTimeout(TRACKER_TIMEOUT_MILLIS) {
                engine.details(hash).first { details ->
                    (details != null) && (details.trackers.size == 3) && details.trackers.all { it.status == TrackerStatus.Working }
                }
            }!!
            assertTrue(trackers.all { it.announces.get() > 0 })
            // The magnet's own trackers first, then the default one that was not in it yet.
            assertEquals(trackers.map { it.url }, working.trackers.map { it.url })
            assertEquals(listOf(true, false, true), working.trackers.map { it.isDefault })
            assertTrue(working.trackers.first().note, working.trackers.first().note.contains("2 seeds, 5 peers"))

            // Remove one tracker; adding it again brings it back.
            engine.removeTrackers(hash, listOf(trackers[1].url))
            withTimeout(TIMEOUT_MILLIS) { engine.details(hash).first { details -> details?.trackers?.map { it.url } == listOf(trackers[0].url, trackers[2].url) } }
            engine.addTrackers(listOf(hash), listOf(trackers[1].url))
            withTimeout(TIMEOUT_MILLIS) { engine.details(hash).first { it?.trackers?.size == 3 } }
            engine.stop()
        } finally {
            trackers.forEach { it.close() }
        }
    }

    /** A tracker on 127.0.0.1 that answers every announce with no peers, 2 seeds and 5 peers in the swarm. */
    private class LocalTracker : AutoCloseable {
        val announces = AtomicInteger()
        private val server = HttpServer.create(InetSocketAddress(InetAddress.getLoopbackAddress(), 0), 0).apply {
            createContext("/announce") { exchange ->
                announces.incrementAndGet()
                val body = "d8:completei2e10:incompletei5e8:intervali1800e5:peers0:e".toByteArray()
                exchange.sendResponseHeaders(200, body.size.toLong())
                exchange.responseBody.use { it.write(body) }
            }
            start()
        }
        val url = "http://127.0.0.1:${server.address.port}/announce"

        override fun close() = server.stop(0)
    }

    companion object {
        private const val TIMEOUT_MILLIS = 20_000L
        private const val TRACKER_TIMEOUT_MILLIS = 60_000L
        private var nativeReady = false

        /** Copies the Linux library out of the libtorrent4j-linux jar and points libtorrent4j at it. */
        @BeforeClass
        @JvmStatic
        fun loadNativeLibrary() {
            EngineLog.sink = { level, tag, message, error -> println("$level $tag: $message ${error ?: ""}") }
            val isLinux64 = System.getProperty("os.name").orEmpty().lowercase().contains("linux") &&
                System.getProperty("os.arch").orEmpty().let { it == "amd64" || it == "x86_64" }
            val resource = LibtorrentEngineTest::class.java.classLoader?.getResource("lib/x86_64/libtorrent4j.so")
            if (isLinux64 && (resource != null)) {
                val target = File.createTempFile("libtorrent4j", ".so").apply { deleteOnExit() }
                resource.openStream().use { input -> target.outputStream().use { input.copyTo(it) } }
                System.setProperty("libtorrent4j.jni.path", target.absolutePath)
                nativeReady = try {
                    LibTorrent.version()
                    true
                } catch (e: LinkageError) {
                    println("The native library did not load: $e")
                    false
                }
            }
        }
    }
}
