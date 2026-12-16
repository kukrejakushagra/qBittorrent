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

import io.github.kukrejakushagra.storrent.engine.NetworkBlock
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class NetworkMonitorTest {
    private val wifi = NetworkState(isConnected = true, isUnmetered = true)
    private val mobile = NetworkState(isConnected = true, isUnmetered = false)
    private val none = NetworkState(isConnected = false, isUnmetered = false)

    @Test
    fun wifiOnlyBlocksMeteredNetworks() {
        assertNull(NetworkMonitor.networkBlock(wifi, wifiOnly = true))
        assertEquals(NetworkBlock.NotOnWifi, NetworkMonitor.networkBlock(mobile, wifiOnly = true))
        assertNull(NetworkMonitor.networkBlock(mobile, wifiOnly = false))
    }

    @Test
    fun noNetworkIsOffline() {
        assertEquals(NetworkBlock.Offline, NetworkMonitor.networkBlock(none, wifiOnly = true))
        assertEquals(NetworkBlock.Offline, NetworkMonitor.networkBlock(none, wifiOnly = false))
    }
}
