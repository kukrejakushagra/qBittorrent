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

import androidx.compose.foundation.lazy.LazyListState
import androidx.compose.runtime.Stable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import io.github.kukrejakushagra.storrent.engine.TorrentSnapshot
import io.github.kukrejakushagra.storrent.util.FilterGroup
import io.github.kukrejakushagra.storrent.util.Format
import io.github.kukrejakushagra.storrent.util.SortField
import io.github.kukrejakushagra.storrent.util.SortOrder

/** One card of the list: the torrent and the optional "File match: ..." note. */
data class ListRow(val torrent: TorrentSnapshot, val fileNote: String)

/** The rows to show: the filter chip, then the search, then the sort (ties: newest first). */
fun visibleRows(
    torrents: List<TorrentSnapshot>,
    query: String,
    filter: FilterGroup,
    field: SortField,
    order: SortOrder,
): List<ListRow> = torrents
    .asSequence()
    .filter { Format.matchesFilter(it.state, filter) }
    .mapNotNull { torrent ->
        val match = Format.matchTorrent(query, torrent.name, torrent.fileNames)
        if (match.matches) ListRow(torrent, match.fileNote) else null
    }
    .sortedWith { left, right -> Format.comparator(field, order).compare(left.torrent, right.torrent) }
    .toList()

/** Search, filter chip, sort and selection of the main list. */
@Stable
class MainListState {
    /** The scroll position, kept while the details cover the list on phones. */
    val scroll = LazyListState()

    var query by mutableStateOf("")
    var filter by mutableStateOf(FilterGroup.All)
    var sortField by mutableStateOf(SortField.DateAdded)
        private set
    var sortOrder by mutableStateOf(Format.defaultOrder(SortField.DateAdded))

    /** The ids of the selected torrents. Not empty means the list is in selection mode. */
    var selection by mutableStateOf(emptySet<String>())
        private set

    val isSelecting: Boolean
        get() = selection.isNotEmpty()

    /** Choosing a field also picks its first order, as on the desktop. */
    fun sortBy(field: SortField) {
        if (field != sortField) {
            sortField = field
            sortOrder = Format.defaultOrder(field)
        }
    }

    fun toggleSelection(id: String) {
        selection = if (id in selection) selection - id else selection + id
    }

    /** "Select all": every torrent the list shows now. */
    fun selectAll(ids: Collection<String>) {
        selection = selection + ids
    }

    /** True for the first order of "Date added", newest first; the sort button shows a dot otherwise. */
    val isDefaultSort: Boolean
        get() = (sortField == SortField.DateAdded) && (sortOrder == Format.defaultOrder(SortField.DateAdded))

    fun clearSelection() {
        selection = emptySet()
    }

    /** Drops torrents that are gone from the selection. */
    fun keepOnly(ids: Set<String>) {
        if (!ids.containsAll(selection)) {
            selection = selection.intersect(ids)
        }
    }

    fun clearSearchAndFilter() {
        query = ""
        filter = FilterGroup.All
    }
}
