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

import io.github.kukrejakushagra.storrent.engine.FakeEngine
import io.github.kukrejakushagra.storrent.ui.AppState
import io.github.kukrejakushagra.storrent.ui.Screen
import io.github.kukrejakushagra.storrent.util.FilterGroup
import io.github.kukrejakushagra.storrent.util.SortField
import io.github.kukrejakushagra.storrent.util.SortOrder
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class MainListStateTest {
    private val demo = FakeEngine.demoTorrents()

    @Test
    fun visibleRowsFilterSearchAndSort() {
        val all = visibleRows(demo, "", FilterGroup.All, SortField.DateAdded, SortOrder.Descending)
        assertEquals(demo.map { it.id }, all.map { it.torrent.id }) // the demo list is newest first

        val oldest = visibleRows(demo, "", FilterGroup.All, SortField.DateAdded, SortOrder.Ascending)
        assertEquals(demo.map { it.id }.reversed(), oldest.map { it.torrent.id })

        val downloading = visibleRows(demo, "", FilterGroup.Downloading, SortField.Name, SortOrder.Ascending)
        assertEquals(listOf(DemoIds.sintel, DemoIds.ubuntu), downloading.map { it.torrent.id })

        val byName = visibleRows(demo, "bunny", FilterGroup.All, SortField.DateAdded, SortOrder.Descending)
        // "Big Buck Bunny 4K" matches by name; the others by the file "big buck bunny.mp4"
        assertEquals("", byName.first { it.torrent.id == DemoIds.bunny }.fileNote)
        assertEquals("File match: big buck bunny.mp4 and 1 more", byName.first { it.torrent.id == DemoIds.ubuntu }.fileNote)

        assertTrue(visibleRows(demo, "nothing like this", FilterGroup.All, SortField.Size, SortOrder.Descending).isEmpty())

        // equal sizes fall back to newest first
        val same = demo.map { it.copy(wantedSize = 1) }
        assertEquals(demo.map { it.id }, visibleRows(same, "", FilterGroup.All, SortField.Size, SortOrder.Ascending).map { it.torrent.id })
    }

    @Test
    fun sortByPicksTheFirstOrder() {
        val list = MainListState()
        assertEquals(SortOrder.Descending, list.sortOrder)
        list.sortBy(SortField.Name)
        assertEquals(SortOrder.Ascending, list.sortOrder)
        list.sortOrder = SortOrder.Descending
        list.sortBy(SortField.Name)
        assertEquals(SortOrder.Descending, list.sortOrder)
        list.sortBy(SortField.Ratio)
        assertEquals(SortOrder.Descending, list.sortOrder)
    }

    @Test
    fun selection() {
        val list = MainListState()
        list.toggleSelection("a")
        list.toggleSelection("b")
        assertTrue(list.isSelecting)
        list.toggleSelection("a")
        assertEquals(setOf("b"), list.selection)
        list.keepOnly(setOf("c"))
        assertFalse(list.isSelecting)
    }

    @Test
    fun backClosesOneThingAtATime() {
        val state = AppState()
        state.list.query = "deb"
        state.list.toggleSelection("x")
        state.openDetails("x")
        state.openAdd(link = "magnet:")
        state.navigate(Screen.Settings)
        state.navigate(Screen.About)

        assertTrue(state.canGoBack)
        assertTrue(state.back())
        assertNull(state.addSheet)
        assertEquals(Screen.About, state.screen)
        assertTrue(state.back())
        assertEquals(Screen.Settings, state.screen)
        assertTrue(state.back())
        assertEquals(Screen.Main, state.screen)
        assertNotNull(state.detailsId)
        assertTrue(state.back())
        assertNull(state.detailsId)
        assertTrue(state.back())
        assertFalse(state.list.isSelecting)
        assertTrue(state.back())
        assertEquals("", state.list.query)
        assertFalse(state.canGoBack)
        assertFalse(state.back())
    }

    @Test
    fun tappingTheOpenCardClosesItsDetails() {
        val state = AppState()
        state.toggleDetails("a")
        assertEquals("a", state.detailsId)
        state.toggleDetails("b")
        assertEquals("b", state.detailsId)
        state.toggleDetails("b")
        assertNull(state.detailsId)
    }
}
