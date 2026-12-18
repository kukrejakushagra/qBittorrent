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

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.asCoroutineDispatcher
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.distinctUntilChanged
import kotlinx.coroutines.flow.flow
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext
import kotlinx.coroutines.withTimeoutOrNull
import org.libtorrent4j.AlertListener
import org.libtorrent4j.AnnounceEntry
import org.libtorrent4j.MoveFlags
import org.libtorrent4j.Priority
import org.libtorrent4j.SessionManager
import org.libtorrent4j.SessionParams
import org.libtorrent4j.SettingsPack
import org.libtorrent4j.TorrentBuilder
import org.libtorrent4j.TorrentFlags
import org.libtorrent4j.TorrentHandle
import org.libtorrent4j.TorrentInfo
import org.libtorrent4j.TorrentStatus
import org.libtorrent4j.Vectors
import org.libtorrent4j.alerts.Alert
import org.libtorrent4j.alerts.AlertType
import org.libtorrent4j.alerts.FileErrorAlert
import org.libtorrent4j.alerts.FilePrioAlert
import org.libtorrent4j.alerts.MetadataReceivedAlert
import org.libtorrent4j.alerts.SaveResumeDataAlert
import org.libtorrent4j.alerts.SaveResumeDataFailedAlert
import org.libtorrent4j.alerts.StorageMovedAlert
import org.libtorrent4j.alerts.StorageMovedFailedAlert
import org.libtorrent4j.alerts.TorrentAlert
import org.libtorrent4j.alerts.TorrentFinishedAlert
import org.libtorrent4j.alerts.TrackerReplyAlert
import org.libtorrent4j.swig.add_torrent_params
import org.libtorrent4j.swig.error_code
import org.libtorrent4j.swig.info_hash_t
import org.libtorrent4j.swig.int_vector
import org.libtorrent4j.swig.libtorrent
import org.libtorrent4j.swig.peer_info
import org.libtorrent4j.swig.remove_flags_t
import org.libtorrent4j.swig.session_handle
import org.libtorrent4j.swig.settings_pack
import org.libtorrent4j.swig.string_vector
import org.libtorrent4j.swig.torrent_handle
import java.io.File
import java.io.IOException
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors

/**
 * The engine of sTorrent: one libtorrent session through libtorrent4j.
 *
 * Threads: every libtorrent call and every piece of mutable state below lives on one engine thread
 * (`engine`). The alert thread of libtorrent4j only copies what it needs out of an alert and posts it
 * to the engine thread. Blocking work (making a torrent) runs on Dispatchers.IO.
 *
 * The constructor does not touch libtorrent, so creating this object is safe where the native
 * library is missing (for example in Robolectric tests). The native library loads in start().
 *
 * @param store where torrents are kept between runs.
 * @param versionName the app version, for the user agent "sTorrent/1.0.0" and the peer id prefix "-ST1000-".
 */
class LibtorrentEngine(
    private val store: ResumeStore,
    private val versionName: String,
) : Engine {
    private val engine = Executors.newSingleThreadExecutor { runnable ->
        Thread(runnable, "sTorrent-engine").apply { isDaemon = true }
    }.asCoroutineDispatcher()
    private val scope = CoroutineScope(SupervisorJob() + engine)
    private val lifecycle = Mutex()

    private val list = MutableStateFlow<List<TorrentSnapshot>>(emptyList())
    private val totalsState = MutableStateFlow(Totals())
    private val eventFlow = MutableSharedFlow<EngineEvent>(extraBufferCapacity = 64)
    private val started = MutableStateFlow(false)

    override val torrents: StateFlow<List<TorrentSnapshot>> = list.asStateFlow()
    override val totals: StateFlow<Totals> = totalsState.asStateFlow()
    override val events: SharedFlow<EngineEvent> = eventFlow.asSharedFlow()
    override val isStarted: StateFlow<Boolean> = started.asStateFlow()

    @Volatile
    private var networkBlock: NetworkBlock? = null

    @Volatile
    private var engineSettings = EngineSettings()

    /** Magnet links by torrent id, readable from any thread. */
    private val magnets = ConcurrentHashMap<String, String>()

    // Everything below is used on the engine thread only.
    private var session: SessionManager? = null
    private val handles = LinkedHashMap<String, TorrentHandle>()
    private val hashes = HashMap<String, Hashes>()
    private val layouts = HashMap<String, FileLayout>()
    private val previous = HashMap<String, TorrentSnapshot>()
    private val zeroSpeedSince = HashMap<String, Long>()
    private val trackerContact = HashMap<String, Long>()
    private val pendingSaves = HashMap<String, MutableList<CompletableDeferred<SavedData?>>>()
    private val firstLastPieces = HashMap<String, MutableSet<Int>>()
    private val fetches = HashMap<String, Fetch>()
    private val fetchedMetadata = LinkedHashMap<String, TorrentInfo>()
    private val speedHistory = SpeedHistory()

    /** Default trackers added to a magnet link before its details arrived; removed again if it turns out private. */
    private val defaultsAdded = HashMap<String, List<String>>()
    private var sharedIds = mutableSetOf<String>()
    private var pollJob: Job? = null
    private var lastPeriodicSave = 0L

    private class Hashes(val v1: String?, val v2: String?)

    private class FileLayout(
        val visibleIndexes: List<Int>,
        val files: List<MetaFile>,
        val lowerCaseNames: List<String>,
        val totalSize: Long,
        val isPrivate: Boolean,
    )

    private class SavedData(val resume: ByteArray, val torrent: ByteArray?)

    private class Fetch(val handle: torrent_handle, val result: CompletableDeferred<TorrentInfo?>) {
        var users = 1
    }

    private val alertListener = object : AlertListener {
        override fun types(): IntArray = intArrayOf(
            AlertType.SAVE_RESUME_DATA.swig(),
            AlertType.SAVE_RESUME_DATA_FAILED.swig(),
            AlertType.METADATA_RECEIVED.swig(),
            AlertType.TRACKER_REPLY.swig(),
            AlertType.FILE_PRIO.swig(),
            AlertType.STORAGE_MOVED.swig(),
            AlertType.STORAGE_MOVED_FAILED.swig(),
            AlertType.FILE_ERROR.swig(),
            AlertType.TORRENT_FINISHED.swig(),
        )

        override fun alert(alert: Alert<*>) {
            try {
                onAlert(alert)
            } catch (e: RuntimeException) {
                EngineLog.w(TAG, "An alert could not be handled", e)
            }
        }
    }

    // ---- Life cycle -------------------------------------------------------------------------------------

    override suspend fun start() {
        lifecycle.withLock {
            if (started.value) {
                return
            }
            withContext(engine) { startSession() }
        }
    }

    override suspend fun stop() {
        lifecycle.withLock {
            if (!started.value) {
                return
            }
            withContext(engine + NonCancellable) { stopSession() }
        }
    }

    private suspend fun ensureStarted(): Boolean {
        if (!started.value) {
            try {
                start()
            } catch (e: LinkageError) {
                EngineLog.e(TAG, "The engine could not start", e)
            }
        }
        return started.value
    }

    private fun startSession() {
        store.dir.mkdirs()
        store.fetchDir.deleteRecursively()
        val manager = SessionManager(false)
        manager.addListener(alertListener)
        manager.start(sessionParams())
        session = manager
        if (networkBlock != null) {
            manager.pause()
        }
        sharedIds = store.sharedIds().toMutableSet()
        for (id in store.savedIds()) {
            restore(manager, id)
        }
        refresh()
        lastPeriodicSave = System.currentTimeMillis()
        started.value = true
        pollJob = scope.launch {
            while (isActive) {
                delay(TICK_MILLIS)
                refresh()
                saveIfDue()
            }
        }
    }

    private suspend fun stopSession() {
        pollJob?.cancel()
        pollJob = null
        saveAll(onlyModified = false)
        val manager = session ?: return
        for (id in fetches.keys.toList()) {
            dropFetch(id)
        }
        try {
            manager.saveState()?.let { store.writeSession(it) }
        } catch (e: RuntimeException) {
            EngineLog.w(TAG, "The session state was not saved", e)
        }
        manager.removeListener(alertListener)
        session = null
        manager.stop()
        handles.clear()
        hashes.clear()
        layouts.clear()
        previous.clear()
        zeroSpeedSince.clear()
        trackerContact.clear()
        firstLastPieces.clear()
        defaultsAdded.clear()
        fetchedMetadata.clear()
        magnets.clear()
        pendingSaves.values.flatten().forEach { it.complete(null) }
        pendingSaves.clear()
        list.value = emptyList()
        totalsState.value = Totals(networkBlock = networkBlock)
        started.value = false
    }

    private fun sessionParams(): SessionParams {
        val saved = store.readSession()
        val params = saved?.let {
            try {
                SessionParams(it)
            } catch (e: RuntimeException) {
                EngineLog.w(TAG, "The saved session state is not readable", e)
                null
            }
        } ?: SessionParams()
        val pack = params.settings
        applyOwnSettings(pack)
        params.settings = pack
        return params
    }

    /** The libtorrent defaults, except the few settings that sTorrent decides. */
    private fun applyOwnSettings(pack: SettingsPack) {
        pack.setString(settings_pack.string_types.user_agent.swigValue(), "sTorrent/$versionName")
        val (major, minor, patch) = EngineMapping.versionParts(versionName)
        pack.setPeerFingerprint(libtorrent.generate_fingerprint("ST", major, minor, patch, 0).toByteArray())
        // Android 11 and later block the netlink socket that the IP notifier needs. The network monitor
        // calls reopenNetworkSockets() instead.
        pack.setBoolean(settings_pack.bool_types.enable_ip_notifier.swigValue(), false)
        pack.connectionsLimit(engineSettings.maxConnections)
        // Ask every tracker, as qBittorrent and other phone apps do. libtorrent's default stops at the first
        // tracker that answers, so the rest of the list never finds peers and looks broken.
        pack.setBoolean(settings_pack.bool_types.announce_to_all_trackers.swigValue(), true)
        pack.setBoolean(settings_pack.bool_types.announce_to_all_tiers.swigValue(), true)
        // More ways to find peers: DHT, peers on the same Wi-Fi, and port forwarding on the router (UPnP; NAT-PMP
        // needs the routing table, which Android does not show to apps).
        pack.setBoolean(settings_pack.bool_types.enable_dht.swigValue(), true)
        pack.setBoolean(settings_pack.bool_types.enable_lsd.swigValue(), true)
        pack.setBoolean(settings_pack.bool_types.enable_upnp.swigValue(), true)
        pack.setBoolean(settings_pack.bool_types.enable_natpmp.swigValue(), true)
        pack.setString(settings_pack.string_types.dht_bootstrap_nodes.swigValue(), DHT_BOOTSTRAP_NODES)
    }

    private fun perTorrentLimit(): Int {
        val settings = engineSettings
        return settings.maxConnectionsPerTorrent.coerceAtMost(settings.maxConnections).coerceAtLeast(1)
    }

    private fun restore(manager: SessionManager, fileId: String) {
        val data = store.readResume(fileId) ?: return
        val error = error_code()
        val params = libtorrent.read_resume_data_ex(Vectors.bytes2byte_vector(data), error)
        if (error.value() != 0) {
            EngineLog.w(TAG, "Resume data of $fileId is not readable: ${error.message()}")
            return
        }
        params.max_connections = perTorrentLimit()
        val handle = manager.swig().add_torrent(params, error)
        if ((error.value() != 0) || !handle.is_valid()) {
            EngineLog.w(TAG, "Torrent $fileId was not restored: ${error.message()}")
            return
        }
        val id = register(handle)
        store.readSpeed(fileId)?.let { speedHistory.put(id, it) }
    }

    private fun register(handle: torrent_handle): String {
        val hashesOfHandle = hashesOf(handle.info_hashes())
        val id = EngineMapping.torrentId(hashesOfHandle.v1, hashesOfHandle.v2)
        handles[id] = TorrentHandle(handle)
        hashes[id] = hashesOfHandle
        return id
    }

    // ---- Periodic update --------------------------------------------------------------------------------

    private fun refresh() {
        val manager = session ?: return
        val now = System.currentTimeMillis()
        val blocked = networkBlock != null
        val snapshots = ArrayList<TorrentSnapshot>(handles.size)
        var down = 0L
        var up = 0L
        for ((id, handle) in handles) {
            val snapshot = try {
                snapshotOf(id, handle, now, blocked)
            } catch (e: RuntimeException) {
                EngineLog.w(TAG, "No status for $id", e)
                null
            } ?: continue
            if (EngineMapping.justFinished(previous[id], snapshot)) {
                eventFlow.tryEmit(EngineEvent.TorrentFinished(id, snapshot.name))
                requestSave(id)
            }
            previous[id] = snapshot
            speedHistory.add(id, SpeedSample(snapshot.downloadSpeed, snapshot.uploadSpeed), now)
            snapshots += snapshot
            down += snapshot.downloadSpeed
            up += snapshot.uploadSpeed
            if (!magnets.containsKey(id)) {
                magnets[id] = handle.makeMagnetUri()
            }
        }
        list.value = snapshots
        totalsState.value = if (blocked) Totals(networkBlock = networkBlock) else Totals(down, up, null)
        if (manager.isPaused != blocked) {
            if (blocked) manager.pause() else manager.resume()
        }
    }

    private fun snapshotOf(id: String, handle: TorrentHandle, now: Long, blocked: Boolean): TorrentSnapshot {
        val native = handle.swig().status(torrent_handle.query_name.or_(torrent_handle.query_save_path))
        val status = TorrentStatus(native)
        val flags = native.flags
        val error = status.errorCode()
        val hasError = error.isError
        val downloadRate = status.downloadPayloadRate().toLong()
        val uploadRate = status.uploadPayloadRate().toLong()
        val facts = StatusFacts(
            ltState = ltStateOf(status.state()),
            isPaused = flags.and_(TorrentFlags.PAUSED).non_zero(),
            isAutoManaged = flags.and_(TorrentFlags.AUTO_MANAGED).non_zero(),
            hasError = hasError,
            isMovingStorage = native.moving_storage,
            isFinished = native.is_finished,
            downloadRate = downloadRate,
            seeds = status.numSeeds(),
        )
        val since = EngineMapping.zeroSpeedSince(zeroSpeedSince[id], facts, now, blocked)
        if (since == null) zeroSpeedSince.remove(id) else zeroSpeedSince[id] = since
        val hasMetadata = native.has_metadata
        val layout = if (hasMetadata) layoutOf(id, handle) else null
        val savePath = native.save_path.orEmpty()
        val wanted = status.totalWanted()
        val wantedDone = status.totalWantedDone()
        val totalSize = layout?.totalSize ?: 0L
        val totalDone = if (hasMetadata) status.totalDone() else 0L
        // Every file skipped: the engine calls the torrent finished; it is seeding only with all its data.
        val stateFacts = facts.copy(noFilesWanted = hasMetadata && (wanted == 0L) && (totalSize > 0), hasAllData = native.is_seeding)
        val seeds = status.numSeeds()
        return TorrentSnapshot(
            id = id,
            name = native.name.orEmpty().ifEmpty { id },
            state = EngineMapping.simpleState(stateFacts, since, now),
            progress = EngineMapping.progress(wanted, wantedDone, native.is_finished, hasMetadata, totalDone, totalSize),
            wantedSize = wanted,
            totalSize = totalSize,
            doneSize = totalDone,
            downloadSpeed = if (blocked) 0 else downloadRate,
            uploadSpeed = if (blocked) 0 else uploadRate,
            etaSeconds = if (blocked || !hasMetadata) -1 else EngineMapping.etaSeconds(wanted, wantedDone, downloadRate),
            ratio = EngineMapping.ratio(status.allTimeUpload(), status.allTimeDownload(), status.totalDone()),
            addedOn = status.addedTime(),
            savePath = savePath,
            errorText = if (hasError) EngineMapping.errorText(error.message.orEmpty(), savePath) else "",
            engineErrorText = if (hasError) error.message.orEmpty() else "",
            seeds = seeds,
            totalSeeds = maxOf(status.numComplete(), status.listSeeds(), seeds),
            peers = (status.numPeers() - seeds).coerceAtLeast(0),
            totalPeers = maxOf(status.numIncomplete(), status.listPeers() - status.listSeeds(), 0),
            isFinished = native.is_finished,
            isShared = id in sharedIds,
            fileNames = layout?.lowerCaseNames.orEmpty(),
        )
    }

    private fun ltStateOf(state: TorrentStatus.State): LtState = when (state) {
        TorrentStatus.State.CHECKING_FILES -> LtState.CheckingFiles
        TorrentStatus.State.DOWNLOADING_METADATA -> LtState.DownloadingMetadata
        TorrentStatus.State.DOWNLOADING -> LtState.Downloading
        TorrentStatus.State.FINISHED -> LtState.Finished
        TorrentStatus.State.SEEDING -> LtState.Seeding
        TorrentStatus.State.CHECKING_RESUME_DATA -> LtState.CheckingResumeData
        TorrentStatus.State.UNKNOWN -> LtState.Unknown
    }

    private fun layoutOf(id: String, handle: TorrentHandle): FileLayout? {
        layouts[id]?.let { return it }
        val info = handle.torrentFile() ?: return null
        return layoutOf(info).also { layouts[id] = it }
    }

    private fun layoutOf(info: TorrentInfo): FileLayout {
        val storage = info.files()
        val rootName = storage.name()
        val indexes = ArrayList<Int>()
        val files = ArrayList<MetaFile>()
        val names = ArrayList<String>()
        for (index in 0 until storage.numFiles()) {
            if (storage.padFileAt(index)) {
                continue
            }
            indexes += index
            files += MetaFile(EngineMapping.relativePath(storage.filePath(index), rootName), storage.fileSize(index))
            names += storage.fileName(index).lowercase()
        }
        return FileLayout(indexes, files, names, files.sumOf { it.size }, info.isPrivate)
    }

    private fun metadataOf(info: TorrentInfo): TorrentMetadata {
        val hashesOfInfo = hashesOf(info.swig().info_hashes())
        return TorrentMetadata(
            id = EngineMapping.torrentId(hashesOfInfo.v1, hashesOfInfo.v2),
            name = info.name(),
            files = layoutOf(info).files,
            isPrivate = info.isPrivate,
        )
    }

    private fun hashesOf(hashes: info_hash_t): Hashes = Hashes(
        v1 = if (hashes.has_v1()) hashes.v1.to_hex().lowercase() else null,
        v2 = if (hashes.has_v2()) hashes.v2.to_hex().lowercase() else null,
    )

    /** The id of the torrent in the list with any of these info-hashes. */
    private fun existingId(hashesOfSource: info_hash_t): String? {
        val wanted = hashesOf(hashesOfSource)
        return hashes.entries.firstOrNull { (_, known) ->
            ((wanted.v1 != null) && (wanted.v1 == known.v1)) || ((wanted.v2 != null) && (wanted.v2 == known.v2))
        }?.key
    }

    private fun nameOf(id: String): String = previous[id]?.name ?: handles[id]?.name?.ifEmpty { id } ?: id

    // ---- Resume data ------------------------------------------------------------------------------------

    private fun requestSave(id: String): CompletableDeferred<SavedData?> {
        val result = CompletableDeferred<SavedData?>()
        val handle = handles[id]
        if (handle == null || !handle.isValid) {
            result.complete(null)
            return result
        }
        pendingSaves.getOrPut(id) { mutableListOf() } += result
        handle.saveResumeData(TorrentHandle.SAVE_INFO_DICT)
        return result
    }

    private suspend fun saveAll(onlyModified: Boolean) {
        saveSpeedHistories()
        val requests = handles.entries
            .filter { (_, handle) -> !onlyModified || handle.needSaveResumeData() }
            .map { (id, _) -> requestSave(id) }
        withTimeoutOrNull(SAVE_TIMEOUT_MILLIS) {
            requests.forEach { it.await() }
        }
    }

    private fun saveIfDue() {
        val now = System.currentTimeMillis()
        if ((now - lastPeriodicSave) < PERIODIC_SAVE_MILLIS) {
            return
        }
        lastPeriodicSave = now
        saveSpeedHistories()
        for ((id, handle) in handles) {
            if (handle.needSaveResumeData()) {
                requestSave(id)
            }
        }
    }

    /** Writes the speed history of every torrent next to its resume data. */
    private fun saveSpeedHistories() {
        for (id in handles.keys) {
            speedHistory.encode(id)?.let { store.writeSpeed(id, it) }
        }
    }

    /** Saves resume data of the torrents that changed, for example when the app goes to the background. */
    fun saveChanged() {
        scope.launch { saveAll(onlyModified = true) }
    }

    /** Saves resume data of the torrents that changed and waits for it, at most a few seconds. */
    suspend fun saveChangedAndWait() {
        if (started.value) {
            withContext(engine) { saveAll(onlyModified = true) }
        }
    }

    /** Called by the network monitor when the default network or its addresses change, because the IP notifier is off. */
    fun onNetworkChanged() {
        scope.launch { session?.reopenNetworkSockets() }
    }

    private fun onResumeSaved(id: String, data: SavedData) {
        if (handles.containsKey(id)) {
            store.writeResume(id, data.resume)
            if ((data.torrent != null) && !store.torrentFile(id).exists()) {
                store.writeTorrent(id, data.torrent)
            }
        }
        pendingSaves.remove(id)?.forEach { it.complete(data) }
    }

    private fun onResumeFailed(id: String) {
        pendingSaves.remove(id)?.forEach { it.complete(null) }
    }

    // ---- Alerts (alert thread) --------------------------------------------------------------------------

    private fun idOfAlert(alert: TorrentAlert<*>): String? {
        val handle = alert.swig().handle
        if ((handle == null) || !handle.is_valid()) {
            return null
        }
        val hashesOfHandle = hashesOf(handle.info_hashes())
        return EngineMapping.torrentId(hashesOfHandle.v1, hashesOfHandle.v2)
    }

    private fun onAlert(alert: Alert<*>) {
        when (alert) {
            is SaveResumeDataAlert -> {
                val params = alert.params().swig()
                val hashesOfParams = hashesOf(params.info_hashes)
                val id = EngineMapping.torrentId(hashesOfParams.v1, hashesOfParams.v2)
                val resume = Vectors.byte_vector2bytes(libtorrent.write_resume_data_buf_ex(params))
                val torrent = torrentBytesOf(params)
                scope.launch { onResumeSaved(id, SavedData(resume, torrent)) }
            }
            is SaveResumeDataFailedAlert -> idOfAlert(alert)?.let { id -> scope.launch { onResumeFailed(id) } }
            is MetadataReceivedAlert -> idOfAlert(alert)?.let { id -> scope.launch { onMetadata(id) } }
            is TrackerReplyAlert -> {
                val id = idOfAlert(alert) ?: return
                val url = alert.trackerUrl()
                val now = System.currentTimeMillis()
                scope.launch { trackerContact["$id|$url"] = now }
            }
            is FilePrioAlert -> idOfAlert(alert)?.let { id -> scope.launch { applyFirstLastPieces(id) } }
            is StorageMovedAlert -> idOfAlert(alert)?.let { id ->
                scope.launch {
                    layouts.remove(id)
                    requestSave(id)
                }
            }
            is StorageMovedFailedAlert -> {
                val id = idOfAlert(alert) ?: return
                val message = alert.error().message.orEmpty()
                scope.launch {
                    eventFlow.tryEmit(
                        EngineEvent.Problem(
                            "The files were not moved",
                            "${nameOf(id)} stays in its folder. Check that the new folder can be written. $message".trim(),
                        ),
                    )
                }
            }
            is FileErrorAlert -> {
                val id = idOfAlert(alert) ?: return
                val message = alert.error().message.orEmpty()
                if (EngineMapping.isNoSpace(message)) {
                    scope.launch {
                        eventFlow.tryEmit(
                            EngineEvent.Problem(
                                "Not enough space",
                                "${nameOf(id)} is paused until there is room. Free some space, then resume it.",
                            ),
                        )
                    }
                }
            }
            is TorrentFinishedAlert -> idOfAlert(alert)?.let { id -> scope.launch { requestSave(id) } }
            else -> Unit
        }
    }

    private fun torrentBytesOf(params: add_torrent_params): ByteArray? {
        val info = params.ti_ptr()
        if ((info == null) || !info.is_valid()) {
            return null
        }
        return try {
            Vectors.byte_vector2bytes(libtorrent.write_torrent_file_buf_ex(params))
        } catch (e: RuntimeException) {
            EngineLog.i(TAG, "No .torrent file yet: ${e.message}")
            null
        }
    }

    // ---- Inspect and add --------------------------------------------------------------------------------

    private fun parseMagnet(uri: String): add_torrent_params? {
        val text = uri.trim()
        if (!text.startsWith("magnet:", ignoreCase = true)) {
            return null
        }
        val error = error_code()
        val params = libtorrent.parse_magnet_uri(text, error)
        if (error.value() != 0) {
            return null
        }
        val hashesOfParams = hashesOf(params.info_hashes)
        return if ((hashesOfParams.v1 == null) && (hashesOfParams.v2 == null)) null else params
    }

    /** The add parameters of a .torrent file (with its trackers, which libtorrent 2.1 keeps outside torrent_info). */
    private fun parseTorrent(bytes: ByteArray): add_torrent_params? = try {
        val error = error_code()
        val params = add_torrent_params.load_torrent_buffer(Vectors.bytes2byte_vector(bytes), error)
        val info = params.ti_ptr()
        if ((error.value() == 0) && (info != null) && info.is_valid()) params else null
    } catch (e: RuntimeException) {
        EngineLog.i(TAG, "Not a torrent file: ${e.message}")
        null
    }

    private fun infoOf(params: add_torrent_params): TorrentInfo = TorrentInfo(params.ti_ptr())

    override suspend fun inspect(source: TorrentSource, timeoutSeconds: Int): InspectResult {
        if (!ensureStarted()) {
            return InspectResult.Failed(NOT_STARTED)
        }
        return when (source) {
            is TorrentSource.TorrentFile -> withContext(engine) {
                val params = parseTorrent(source.bytes) ?: return@withContext InspectResult.Failed(damaged(source.fileName))
                val existing = existingId(params.info_hashes)
                if (existing != null) {
                    InspectResult.AlreadyAdded(existing, nameOf(existing))
                } else {
                    InspectResult.Ready(metadataOf(infoOf(params)))
                }
            }
            is TorrentSource.Magnet -> inspectMagnet(source.uri, timeoutSeconds)
        }
    }

    private suspend fun inspectMagnet(uri: String, timeoutSeconds: Int): InspectResult {
        var id = ""
        val immediate: InspectResult? = withContext(engine) {
            val params = parseMagnet(uri) ?: return@withContext InspectResult.Failed(NOT_A_FULL_MAGNET)
            id = idOfParams(params)
            val existing = existingId(params.info_hashes)
            when {
                existing != null -> InspectResult.AlreadyAdded(existing, nameOf(existing))
                fetchedMetadata[id] != null -> InspectResult.Ready(metadataOf(fetchedMetadata.getValue(id)))
                else -> null
            }
        }
        if (immediate != null) {
            return immediate
        }
        val pending = withContext(engine) { startFetch(uri) } ?: return InspectResult.Failed(NOT_A_FULL_MAGNET)
        val info = try {
            withTimeoutOrNull(timeoutSeconds * 1000L) { pending.await() }
        } finally {
            withContext(engine + NonCancellable) { releaseFetch(id) }
        }
        return withContext(engine) {
            val existing = hashes.keys.firstOrNull { it == id }
            when {
                info != null -> InspectResult.Ready(metadataOf(info))
                existing != null -> InspectResult.AlreadyAdded(existing, nameOf(existing))
                else -> InspectResult.Failed(NO_FILE_LIST)
            }
        }
    }

    private fun idOfParams(params: add_torrent_params): String {
        val hashesOfParams = hashesOf(params.info_hashes)
        return EngineMapping.torrentId(hashesOfParams.v1, hashesOfParams.v2)
    }

    /** Adds a hidden torrent that only downloads the details of a magnet link. Shared by parallel inspects. */
    private fun startFetch(uri: String): CompletableDeferred<TorrentInfo?>? {
        val manager = session ?: return null
        val params = parseMagnet(uri) ?: return null
        val id = idOfParams(params)
        fetches[id]?.let { fetch ->
            fetch.users++
            return fetch.result
        }
        store.fetchDir.mkdirs()
        params.save_path = store.fetchDir.absolutePath
        params.flags = params.flags
            .and_(TorrentFlags.AUTO_MANAGED.inv())
            .and_(TorrentFlags.PAUSED.inv())
            .or_(TorrentFlags.UPLOAD_MODE)
        val error = error_code()
        val handle = manager.swig().add_torrent(params, error)
        if ((error.value() != 0) || !handle.is_valid()) {
            return CompletableDeferred<TorrentInfo?>(null)
        }
        val fetch = Fetch(handle, CompletableDeferred())
        fetches[id] = fetch
        return fetch.result
    }

    private fun releaseFetch(id: String) {
        val fetch = fetches[id] ?: return
        fetch.users--
        if (fetch.users <= 0) {
            dropFetch(id)
        }
    }

    private fun dropFetch(id: String) {
        val fetch = fetches.remove(id) ?: return
        fetch.result.complete(null)
        try {
            session?.swig()?.remove_torrent(fetch.handle)
        } catch (e: RuntimeException) {
            EngineLog.w(TAG, "The metadata download was not removed", e)
        }
    }

    private fun onMetadata(id: String) {
        val fetch = fetches[id]
        if (fetch != null) {
            val pointer = fetch.handle.torrent_file_ptr()
            if ((pointer != null) && pointer.is_valid()) {
                val info = TorrentInfo(pointer)
                fetchedMetadata[id] = info
                while (fetchedMetadata.size > METADATA_CACHE_SIZE) {
                    fetchedMetadata.remove(fetchedMetadata.keys.first())
                }
                fetch.result.complete(info)
            }
            return
        }
        if (handles.containsKey(id)) {
            layouts.remove(id)
            magnets.remove(id)
            val added = defaultsAdded.remove(id)
            if ((added != null) && (handles[id]?.torrentFile()?.isPrivate == true)) {
                removeTrackersFrom(id, added)
            }
            requestSave(id)
        }
    }

    override suspend fun add(source: TorrentSource, saveDir: File, wantedFiles: List<Boolean>?): AddResult {
        if (!ensureStarted()) {
            return AddResult.Failed(NOT_STARTED)
        }
        return withContext(engine) { addOnEngine(source, saveDir, wantedFiles) }
    }

    private fun addOnEngine(source: TorrentSource, saveDir: File, wantedFiles: List<Boolean>?): AddResult {
        val manager = session ?: return AddResult.Failed(NOT_STARTED)
        val params: add_torrent_params
        val info: TorrentInfo?
        when (source) {
            is TorrentSource.Magnet -> {
                params = parseMagnet(source.uri) ?: return AddResult.Failed(NOT_A_FULL_MAGNET)
                val existing = existingId(params.info_hashes)
                if (existing != null) {
                    addTrackersTo(existing, Vectors.string_vector2list(params.trackers))
                    return AddResult.AlreadyAdded(existing, nameOf(existing))
                }
                val id = idOfParams(params)
                dropFetch(id)
                info = fetchedMetadata[id]
                if (info != null) {
                    params.set_ti(info.swig())
                }
            }
            is TorrentSource.TorrentFile -> {
                params = parseTorrent(source.bytes) ?: return AddResult.Failed(damaged(source.fileName))
                val existing = existingId(params.info_hashes)
                if (existing != null) {
                    addTrackersTo(existing, Vectors.string_vector2list(params.trackers))
                    return AddResult.AlreadyAdded(existing, nameOf(existing))
                }
                info = infoOf(params)
            }
        }
        if (!(saveDir.isDirectory || saveDir.mkdirs())) {
            return AddResult.Failed("sTorrent cannot save to ${saveDir.path}. Choose another folder in Settings.")
        }
        params.save_path = saveDir.absolutePath
        params.flags = params.flags.and_(TorrentFlags.PAUSED.inv()).and_(TorrentFlags.AUTO_MANAGED.inv())
        params.max_connections = perTorrentLimit()
        val addedDefaults = if (info?.isPrivate == true) emptyList() else addDefaultTrackers(params)
        if (info != null) {
            val layout = layoutOf(info)
            EngineMapping.wantedPriorities(wantedFiles, layout.visibleIndexes, info.numFiles())?.let { priorities ->
                params.set_file_priorities(Vectors.bytes2byte_vector(ByteArray(priorities.size) { priorities[it].toByte() }))
            }
        }
        val error = error_code()
        val handle = manager.swig().add_torrent(params, error)
        if ((error.value() != 0) || !handle.is_valid()) {
            return AddResult.Failed("sTorrent could not add this torrent. ${error.message()}".trim())
        }
        val id = register(handle)
        if ((info == null) && addedDefaults.isNotEmpty()) {
            defaultsAdded[id] = addedDefaults
        }
        store.writeResume(id, Vectors.byte_vector2bytes(libtorrent.write_resume_data_buf_ex(params)))
        if (source is TorrentSource.TorrentFile) {
            store.writeTorrent(id, source.bytes)
        }
        refresh()
        val name = info?.name() ?: params.name.orEmpty().ifEmpty { nameOf(id) }
        return AddResult.Added(id, name)
    }

    // ---- Actions ----------------------------------------------------------------------------------------

    private fun onEngine(block: () -> Unit) {
        scope.launch {
            if (session != null) {
                block()
                refresh()
            }
        }
    }

    override fun pause(ids: Collection<String>) {
        val chosen = ids.toList()
        onEngine { chosen.forEach { pauseOne(it) } }
    }

    override fun resume(ids: Collection<String>) {
        val chosen = ids.toList()
        onEngine { chosen.forEach { resumeOne(it) } }
    }

    override fun pauseAll() = onEngine { handles.keys.toList().forEach { pauseOne(it) } }

    override fun resumeAll() = onEngine { handles.keys.toList().forEach { resumeOne(it) } }

    private fun pauseOne(id: String) {
        val handle = handles[id] ?: return
        handle.unsetFlags(TorrentFlags.AUTO_MANAGED)
        handle.pause()
        requestSave(id)
    }

    private fun resumeOne(id: String) {
        val handle = handles[id] ?: return
        handle.swig().clear_error()
        handle.unsetFlags(TorrentFlags.AUTO_MANAGED.or_(TorrentFlags.STOP_WHEN_READY))
        handle.resume()
        requestSave(id)
    }

    override fun recheck(ids: Collection<String>) {
        val chosen = ids.toList()
        onEngine {
            for (id in chosen) {
                val handle = handles[id] ?: continue
                val status = handle.swig().status()
                val hadError = status.errc.failed()
                val wasPaused = status.flags.and_(TorrentFlags.PAUSED).non_zero()
                handle.swig().clear_error()
                handle.forceRecheck()
                if (hadError) {
                    handle.resume()
                } else if (wasPaused) {
                    // A paused torrent is checked and then paused again.
                    handle.setFlags(TorrentFlags.STOP_WHEN_READY)
                    handle.resume()
                }
            }
        }
    }

    override suspend fun reannounce(id: String): Int {
        if (!started.value) {
            return 0
        }
        return withContext(engine) {
            val handle = handles[id] ?: return@withContext 0
            val trackers = handle.trackers().size
            handle.forceReannounce()
            handle.forceDHTAnnounce()
            trackers
        }
    }

    override suspend fun remove(ids: Collection<String>, deleteFiles: Boolean) {
        if (!started.value) {
            return
        }
        withContext(engine) {
            val manager = session ?: return@withContext
            val options = if (deleteFiles) session_handle.delete_files else remove_flags_t()
            for (id in ids) {
                val handle = handles.remove(id) ?: continue
                try {
                    manager.swig().remove_torrent(handle.swig(), options)
                } catch (e: RuntimeException) {
                    EngineLog.w(TAG, "Torrent $id was not removed", e)
                }
                forgetState(id)
                store.forget(id)
                sharedIds.remove(id)
            }
            refresh()
        }
    }

    private fun forgetState(id: String) {
        hashes.remove(id)
        layouts.remove(id)
        previous.remove(id)
        zeroSpeedSince.remove(id)
        firstLastPieces.remove(id)
        magnets.remove(id)
        speedHistory.clear(id)
        trackerContact.keys.removeAll { it.startsWith("$id|") }
        defaultsAdded.remove(id)
        pendingSaves.remove(id)?.forEach { it.complete(null) }
    }

    override fun move(ids: Collection<String>, dir: File) {
        val chosen = ids.toList()
        onEngine {
            if (dir.isDirectory || dir.mkdirs()) {
                for (id in chosen) {
                    handles[id]?.moveStorage(dir.absolutePath, MoveFlags.DONT_REPLACE)
                }
            } else {
                eventFlow.tryEmit(EngineEvent.Problem("The files were not moved", "sTorrent cannot write to ${dir.path}. Choose another folder."))
            }
        }
    }

    override fun setFilePriority(id: String, fileIndex: Int, priority: FilePriority) = setFilePriorities(id, mapOf(fileIndex to priority))

    override fun setFilePriorities(id: String, priorities: Map<Int, FilePriority>) {
        if (priorities.isEmpty()) {
            return
        }
        val chosen = priorities.toMap()
        onEngine {
            val handle = handles[id] ?: return@onEngine
            val info = handle.torrentFile() ?: return@onEngine
            val count = info.numFiles()
            val valid = chosen.filterKeys { (it >= 0) && (it < count) }
            if (valid.isEmpty()) {
                return@onEngine
            }
            // All priorities in one call, so the engine plans the pieces once.
            val current = handle.filePriorities()
            val all = Array(count) { index -> current.getOrNull(index) ?: Priority.DEFAULT }
            valid.forEach { (index, priority) -> all[index] = Priority.fromSwig(EngineMapping.toLibtorrent(priority)) }
            handle.prioritizeFiles(all)
            val pending = firstLastPieces.getOrPut(id) { mutableSetOf() }
            valid.forEach { (index, priority) -> if (priority == FilePriority.First) pending += index else pending -= index }
            requestSave(id)
            if (valid.containsValue(FilePriority.First)) {
                // In case the engine sends no alert when the file priorities are set.
                scope.launch {
                    delay(FIRST_LAST_RETRY_MILLIS)
                    applyFirstLastPieces(id)
                }
            }
        }
    }

    /** "First" also downloads the first and the last piece of the file first, so players can open it early. */
    private fun applyFirstLastPieces(id: String) {
        val pending = firstLastPieces[id] ?: return
        val handle = handles[id] ?: return
        val storage = handle.torrentFile()?.files() ?: return
        for (index in pending.toList()) {
            if (handle.filePriority(index) != Priority.TOP_PRIORITY) {
                pending -= index
                continue
            }
            handle.piecePriority(storage.pieceIndexAtFile(index), Priority.TOP_PRIORITY)
            handle.piecePriority(storage.lastPieceIndexAtFile(index), Priority.TOP_PRIORITY)
        }
    }

    override fun addTrackers(ids: Collection<String>, urls: List<String>) {
        val chosen = ids.toList()
        val addresses = urls.map { it.trim() }.filter { EngineMapping.isTrackerUrl(it) }.distinct()
        if (addresses.isEmpty()) {
            return
        }
        onEngine {
            val targets = chosen.ifEmpty { handles.keys.filter { layouts[it]?.isPrivate != true } }
            targets.forEach { addTrackersTo(it, addresses) }
        }
    }

    /** Puts the default trackers after the torrent's own ones, each in a tier of its own. Returns the added ones. */
    private fun addDefaultTrackers(params: add_torrent_params): List<String> {
        val defaults = engineSettings.defaultTrackers.map { it.trim() }.filter { EngineMapping.isTrackerUrl(it) }.distinct()
        if (defaults.isEmpty()) {
            return emptyList()
        }
        val own = Vectors.string_vector2list(params.trackers)
        val added = defaults.filter { it !in own }
        if (added.isEmpty()) {
            return emptyList()
        }
        // A tier list shorter than the tracker list means tier 0 for the rest (libtorrent's rule).
        val ownTiers = params.tracker_tiers.toList()
        val tiers = own.indices.map { ownTiers.getOrElse(it) { 0 } }
        val nextTier = (tiers.maxOrNull() ?: -1) + 1
        params.trackers = string_vector().apply {
            own.forEach { add(it) }
            added.forEach { add(it) }
        }
        params.tracker_tiers = int_vector().apply {
            tiers.forEach { add(it) }
            added.indices.forEach { add(nextTier + it) }
        }
        return added
    }

    override fun removeTrackers(id: String, urls: Collection<String>) {
        val chosen = urls.toSet()
        if (chosen.isEmpty()) {
            return
        }
        onEngine { removeTrackersFrom(id, chosen) }
    }

    private fun removeTrackersFrom(id: String, urls: Collection<String>) {
        val handle = handles[id] ?: return
        val current = handle.trackers()
        val kept = current.filter { it.url() !in urls }
        if (kept.size == current.size) {
            return
        }
        handle.replaceTrackers(kept)
        trackerContact.keys.removeAll { key -> urls.any { key == "$id|$it" } }
        magnets.remove(id)
        requestSave(id)
    }

    private fun addTrackersTo(id: String, urls: List<String>) {
        val handle = handles[id] ?: return
        val known = handle.trackers().map { it.url() }.toSet()
        var added = false
        for (url in urls) {
            if (EngineMapping.isTrackerUrl(url) && (url !in known)) {
                handle.addTracker(AnnounceEntry(url))
                added = true
            }
        }
        if (added) {
            magnets.remove(id)
            requestSave(id)
        }
    }

    // ---- Details ----------------------------------------------------------------------------------------

    override fun details(id: String): Flow<TorrentDetails?> = flow {
        while (true) {
            emit(withContext(engine) { detailsOf(id) })
            delay(TICK_MILLIS)
        }
    }.distinctUntilChanged()

    private fun detailsOf(id: String): TorrentDetails? {
        val handle = handles[id] ?: return null
        val torrent = previous[id] ?: return null
        return try {
            val peers = peersOf(handle)
            val status = handle.swig().status()
            TorrentDetails(
                torrent = torrent,
                files = filesOf(id, handle, torrent.savePath),
                peers = peers.take(MAX_PEERS),
                connectedPeers = peers.size,
                knownPeers = maxOf(status.list_peers, peers.size),
                isPrivate = layouts[id]?.isPrivate == true,
                trackers = trackersOf(id, handle, torrent.state == SimpleState.Paused),
                speedHistory = speedHistory.graphsOf(id, System.currentTimeMillis()),
                magnetLink = magnets[id] ?: handle.makeMagnetUri(),
            )
        } catch (e: RuntimeException) {
            EngineLog.w(TAG, "No details for $id", e)
            null
        }
    }

    private fun filesOf(id: String, handle: TorrentHandle, savePath: String): List<FileSnapshot> {
        val layout = layoutOf(id, handle) ?: return emptyList()
        val storage = handle.torrentFile()?.files() ?: return emptyList()
        val done = handle.fileProgress(TorrentHandle.PIECE_GRANULARITY)
        val priorities = handle.filePriorities()
        return layout.visibleIndexes.mapIndexed { position, index ->
            val size = layout.files[position].size
            FileSnapshot(
                index = index,
                path = layout.files[position].path,
                absolutePath = File(savePath, storage.filePath(index)).absolutePath,
                size = size,
                progress = if (size <= 0) 1f else (done.getOrElse(index) { 0L }.toDouble() / size).toFloat().coerceIn(0f, 1f),
                priority = EngineMapping.fromLibtorrent(priorities.getOrNull(index)?.swig()?.toInt() ?: EngineMapping.PRIORITY_NORMAL),
            )
        }
    }

    private fun peersOf(handle: TorrentHandle): List<PeerSnapshot> {
        val notConnected = peer_info.connecting.to_int() or peer_info.handshake.to_int()
        return handle.peerInfo()
            .filter { (it.flags() and notConnected) == 0 }
            .sortedByDescending { it.downSpeed().toLong() + it.upSpeed() }
            .map {
                PeerSnapshot(
                    address = EngineMapping.peerAddress(it.ip()),
                    client = EngineMapping.clientName(it.client()),
                    downloadSpeed = it.downSpeed().toLong(),
                    uploadSpeed = it.upSpeed().toLong(),
                    progress = it.progress().coerceIn(0f, 1f),
                    endpoint = it.ip().removePrefix("tcp://").removePrefix("utp://"),
                    sources = EngineMapping.peerSources(it.source().toInt() and 0xFF),
                )
            }
    }

    private fun trackersOf(id: String, handle: TorrentHandle, paused: Boolean): List<TrackerSnapshot> {
        val known = hashes[id]
        val useV1 = known?.v1 != null
        val useV2 = known?.v2 != null
        val now = System.currentTimeMillis()
        val steadyNow = System.nanoTime() / 1_000_000
        val defaults = engineSettings.defaultTrackers.map { it.trim() }.toSet()
        return handle.trackers().map { entry ->
            val endpoints = entry.endpoints().flatMap { endpoint ->
                listOfNotNull(
                    if (useV1) endpoint.infohashV1() else null,
                    if (useV2) endpoint.infohashV2() else null,
                ).map { info ->
                    EndpointFacts(
                        fails = info.fails().toInt(),
                        isUpdating = info.updating(),
                        message = info.message().orEmpty(),
                        lastError = info.swig().last_error.message().orEmpty().takeIf { info.swig().last_error.failed() }.orEmpty(),
                        secondsToNext = EngineMapping.secondsUntil(info.swig().get_next_announce(), steadyNow),
                        hasReplied = info.swig().start_sent,
                        seeds = info.swig().scrape_complete,
                        peers = info.swig().scrape_incomplete,
                    )
                }
            }
            val facts = TrackerFacts(entry.url(), entry.isVerified, endpoints)
            EngineMapping.trackerRow(facts, paused, trackerContact["$id|${entry.url()}"], now)
                .copy(isDefault = entry.url() in defaults)
        }
    }

    override fun magnetLink(id: String): String? = magnets[id]

    override suspend fun torrentFile(id: String): ByteArray? {
        if (!started.value) {
            return store.readTorrent(id)
        }
        return withContext(engine) {
            store.readTorrent(id)?.let { return@withContext it }
            val handle = handles[id] ?: return@withContext null
            if (handle.torrentFile() == null) {
                return@withContext null
            }
            val saved = requestSave(id)
            withTimeoutOrNull(SAVE_TIMEOUT_MILLIS) { saved.await() }?.torrent
        }
    }

    // ---- Share ------------------------------------------------------------------------------------------

    override suspend fun share(item: File, trackers: List<String>, onProgress: (Float) -> Unit): ShareResult {
        val root = item.absoluteFile
        if (!root.exists()) {
            return ShareResult.Failed("This file or folder does not exist. It may have been moved or deleted. Choose it again.")
        }
        if (root.isDirectory && !hasVisibleFiles(root)) {
            return ShareResult.Failed("This folder has nothing to share. It has no files, or only hidden files.")
        }
        trackers.forEachIndexed { index, line ->
            if (line.isNotBlank() && !EngineMapping.isTrackerUrl(line)) {
                return ShareResult.Failed("Line ${index + 1} is not a tracker address.")
            }
        }
        if (!ensureStarted()) {
            return ShareResult.Failed(NOT_STARTED)
        }
        val addresses = trackers.map { it.trim() }.filter { it.isNotEmpty() }
        val made: Result<ByteArray> = withContext(Dispatchers.IO) { makeTorrent(root, addresses, onProgress) }
        val bytes = made.getOrElse { error ->
            return ShareResult.Failed("sTorrent could not make the torrent. ${error.message.orEmpty()}".trim())
        }
        return withContext(engine) { addShared(root, bytes) }
    }

    private fun hasVisibleFiles(dir: File): Boolean =
        dir.walkTopDown().onEnter { it == dir || !it.name.startsWith(".") }.any { it.isFile && !it.name.startsWith(".") }

    private fun makeTorrent(root: File, trackers: List<String>, onProgress: (Float) -> Unit): Result<ByteArray> = try {
        val builder = TorrentBuilder()
            .path(root)
            .creator("sTorrent $versionName")
            .listener(object : TorrentBuilder.Listener {
                override fun accept(filename: String): Boolean =
                    (File(filename).absolutePath == root.path) || !File(filename).name.startsWith(".")

                override fun progress(pieceIndex: Int, numPieces: Int) {
                    if (numPieces > 0) {
                        try {
                            onProgress(((pieceIndex + 1).toFloat() / numPieces).coerceIn(0f, 1f))
                        } catch (e: RuntimeException) {
                            EngineLog.w(TAG, "The progress callback failed", e)
                        }
                    }
                }
            })
        trackers.forEachIndexed { tier, url -> builder.addTracker(url, tier) }
        Result.success(builder.generate().entry().bencode())
    } catch (e: IOException) {
        Result.failure(e)
    } catch (e: RuntimeException) {
        Result.failure(e)
    }

    private fun addShared(root: File, bytes: ByteArray): ShareResult {
        val manager = session ?: return ShareResult.Failed(NOT_STARTED)
        val params = parseTorrent(bytes) ?: return ShareResult.Failed("sTorrent could not make the torrent.")
        val existing = existingId(params.info_hashes)
        if (existing != null) {
            markShared(existing)
            refresh()
            return ShareResult.AlreadyShared(existing, magnets[existing] ?: handles.getValue(existing).makeMagnetUri())
        }
        params.save_path = (root.parentFile ?: root).absolutePath
        params.flags = params.flags
            .and_(TorrentFlags.PAUSED.inv())
            .and_(TorrentFlags.AUTO_MANAGED.inv())
            .or_(TorrentFlags.SEED_MODE)
        params.max_connections = perTorrentLimit()
        val error = error_code()
        val handle = manager.swig().add_torrent(params, error)
        if ((error.value() != 0) || !handle.is_valid()) {
            return ShareResult.Failed("The torrent could not be added to the list. ${error.message()}".trim())
        }
        val id = register(handle)
        store.writeTorrent(id, bytes)
        store.writeResume(id, Vectors.byte_vector2bytes(libtorrent.write_resume_data_buf_ex(params)))
        markShared(id)
        refresh()
        return ShareResult.Shared(id, magnets[id] ?: handles.getValue(id).makeMagnetUri())
    }

    private fun markShared(id: String) {
        if (sharedIds.add(id)) {
            store.writeSharedIds(sharedIds)
        }
    }

    // ---- Settings and network ---------------------------------------------------------------------------

    override fun applySettings(settings: EngineSettings) {
        engineSettings = settings
        scope.launch {
            val manager = session ?: return@launch
            val pack = SettingsPack()
            pack.connectionsLimit(settings.maxConnections)
            manager.applySettings(pack)
            val limit = perTorrentLimit()
            handles.values.forEach { it.swig().set_max_connections(limit) }
        }
    }

    override fun setNetworkBlock(block: NetworkBlock?) {
        networkBlock = block
        val current = totalsState.value
        totalsState.value = if (block != null) Totals(networkBlock = block) else current.copy(networkBlock = null)
        scope.launch {
            val manager = session ?: return@launch
            if (block != null) {
                manager.pause()
            } else {
                manager.resume()
                manager.reopenNetworkSockets()
            }
            refresh()
        }
    }

    private companion object {
        const val TAG = "LibtorrentEngine"
        const val TICK_MILLIS = 1000L
        const val SAVE_TIMEOUT_MILLIS = 10_000L
        const val PERIODIC_SAVE_MILLIS = 5 * 60_000L
        const val FIRST_LAST_RETRY_MILLIS = 1500L
        const val METADATA_CACHE_SIZE = 8
        const val MAX_PEERS = 50

        /** The DHT entry points of qBittorrent and other common clients. */
        const val DHT_BOOTSTRAP_NODES =
            "dht.libtorrent.org:25401,router.bittorrent.com:6881,router.utorrent.com:6881,dht.transmissionbt.com:6881,dht.aelitis.com:6881"

        const val NOT_STARTED = "sTorrent is still loading its list. Try again in a moment."
        const val NOT_A_FULL_MAGNET = "This is not a full magnet link. It should start with magnet:?xt=urn:btih:"
        const val NO_FILE_LIST = "sTorrent could not get the file list in time. You can add the link anyway; then all files are downloaded."

        fun damaged(fileName: String) = "${fileName.ifBlank { "This file" }} is damaged or is not a torrent file."
    }
}
