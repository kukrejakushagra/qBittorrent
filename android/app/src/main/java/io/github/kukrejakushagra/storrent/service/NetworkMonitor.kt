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

package io.github.kukrejakushagra.storrent.service

import android.content.Context
import android.net.ConnectivityManager
import android.net.LinkProperties
import android.net.Network
import android.net.NetworkCapabilities
import android.net.wifi.WifiManager
import android.util.Log
import io.github.kukrejakushagra.storrent.SettingsStore
import io.github.kukrejakushagra.storrent.engine.Engine
import io.github.kukrejakushagra.storrent.engine.LibtorrentEngine
import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.combine
import kotlinx.coroutines.flow.distinctUntilChanged
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.launch

/** What sTorrent needs to know about the default network. */
data class NetworkState(val isConnected: Boolean, val isUnmetered: Boolean)

/**
 * Watches the default network and "Wi-Fi only" and tells the engine when to stop all transfers.
 * Also tells the engine to open its sockets again when the network or its addresses change, because
 * libtorrent's own IP notifier does not work on Android 11 and later.
 */
class NetworkMonitor(
    context: Context,
    private val engine: Engine,
    private val settings: SettingsStore,
) {
    private val connectivity: ConnectivityManager? = context.getSystemService(ConnectivityManager::class.java)
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val state = MutableStateFlow(NetworkState(isConnected = true, isUnmetered = true))
    private var job: Job? = null
    private var registered = false

    @Volatile
    private var currentNetwork: Network? = null

    /** The addresses of the default network, to tell the engine only about real changes. */
    @Volatile
    private var currentLink: LinkFacts? = null

    /**
     * Android drops multicast packets on Wi-Fi unless an app holds this lock. libtorrent needs them to find
     * peers on the same Wi-Fi (local service discovery) and the router for port forwarding (UPnP).
     */
    private val multicastLock: WifiManager.MulticastLock? = try {
        context.applicationContext.getSystemService(WifiManager::class.java)
            ?.createMulticastLock("sTorrent:peers")
            ?.apply { setReferenceCounted(false) }
    } catch (e: RuntimeException) {
        Log.w(TAG, "No multicast lock", e)
        null
    }

    private val callback = object : ConnectivityManager.NetworkCallback() {
        override fun onAvailable(network: Network) {
            if (network != currentNetwork) {
                // Android sends onLinkPropertiesChanged next, which tells the engine.
                currentNetwork = network
                currentLink = null
            }
        }

        override fun onLinkPropertiesChanged(network: Network, linkProperties: LinkProperties) {
            val facts = linkFactsOf(linkProperties)
            if (facts != currentLink) {
                currentLink = facts
                (engine as? LibtorrentEngine)?.onNetworkChanged()
            }
        }

        override fun onCapabilitiesChanged(network: Network, capabilities: NetworkCapabilities) {
            state.value = stateOf(capabilities)
        }

        override fun onLost(network: Network) {
            if (network == currentNetwork) {
                currentNetwork = null
                state.value = NetworkState(isConnected = false, isUnmetered = false)
            }
        }
    }

    fun start() {
        if (job != null) {
            return
        }
        val manager = connectivity
        if (manager != null) {
            try {
                val active = manager.activeNetwork
                currentNetwork = active
                state.value = stateOf(active?.let { manager.getNetworkCapabilities(it) })
                active?.let { manager.getLinkProperties(it) }?.let { link ->
                    currentLink = linkFactsOf(link)
                }
                manager.registerDefaultNetworkCallback(callback)
                registered = true
            } catch (e: RuntimeException) {
                Log.w(TAG, "The network cannot be watched", e)
            }
        }
        try {
            multicastLock?.acquire()
        } catch (e: RuntimeException) {
            Log.w(TAG, "The multicast lock was not taken", e)
        }
        val wifiOnly = settings.settings.map { it.wifiOnly }.distinctUntilChanged()
        job = scope.launch {
            combine(state, wifiOnly) { network, onlyWifi -> networkBlock(network, onlyWifi) }
                .distinctUntilChanged()
                .collect { engine.setNetworkBlock(it) }
        }
    }

    fun stop() {
        job?.cancel()
        job = null
        try {
            multicastLock?.takeIf { it.isHeld }?.release()
        } catch (e: RuntimeException) {
            Log.w(TAG, "The multicast lock was not released", e)
        }
        if (registered) {
            try {
                connectivity?.unregisterNetworkCallback(callback)
            } catch (e: IllegalArgumentException) {
                Log.w(TAG, "The network callback was not registered", e)
            }
            registered = false
        }
    }

    /** The local addresses of a network. */
    data class LinkFacts(val addresses: Set<String>)

    companion object {
        private const val TAG = "NetworkMonitor"

        fun linkFactsOf(link: LinkProperties): LinkFacts =
            LinkFacts(addresses = link.linkAddresses.mapNotNull { it.address?.hostAddress }.toSet())

        fun stateOf(capabilities: NetworkCapabilities?): NetworkState {
            if (capabilities == null) {
                return NetworkState(isConnected = false, isUnmetered = false)
            }
            return NetworkState(
                isConnected = capabilities.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET),
                isUnmetered = capabilities.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_METERED),
            )
        }

        /**
         * Why transfers must stop, or null when they may run. "Wi-Fi only" stops them on mobile data and on
         * metered Wi-Fi (a phone's hotspot), so it checks "not metered" rather than "Wi-Fi".
         */
        fun networkBlock(network: NetworkState, wifiOnly: Boolean): NetworkBlock? = when {
            !network.isConnected -> NetworkBlock.Offline
            wifiOnly && !network.isUnmetered -> NetworkBlock.NotOnWifi
            else -> null
        }
    }
}
