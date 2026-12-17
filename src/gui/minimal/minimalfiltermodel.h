/*
 * Bittorrent Client using Qt and libtorrent.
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
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#pragma once

#include <QHash>
#include <QList>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QString>
#include <QStringList>

#include "minimalutils.h"

namespace BitTorrent
{
    class Torrent;
}

class TransferListModel;

// The torrents the minimal window shows: TransferListModel reduced to the columns
// of the table view, filtered by the search text and the status chip, and sorted with the
// rules in minimalutils.h. It also keeps the ticked rows and the row that is open in the
// details pane, so that the list view and the table view always agree.
class MinimalFilterModel final : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalFilterModel)

public:
    enum Column
    {
        NameColumn,
        SizeColumn,
        ProgressColumn,
        StatusColumn,
        DownColumn,
        UpColumn,
        TimeLeftColumn,
        RatioColumn,
        SeedsColumn,
        PeersColumn,
        AddedColumn,

        ColumnCount
    };

    explicit MinimalFilterModel(TransferListModel *sourceModel, QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    // --- Search, filter and sort ---

    QString searchText() const;
    void setSearchText(const QString &text);
    MinimalUtils::FilterGroup filterGroup() const;
    void setFilterGroup(MinimalUtils::FilterGroup group);
    MinimalUtils::SortField sortField() const;
    Qt::SortOrder sortingOrder() const;
    void setSorting(MinimalUtils::SortField field, Qt::SortOrder order);
    // The sort field of a table column. Returns false for a column that does not sort (Time left, Seeds, Peers).
    static bool sortFieldOfColumn(int column, MinimalUtils::SortField &field);
    // The table column that shows the sort field, or -1.
    static int columnOfSortField(MinimalUtils::SortField field);

    // Changes the status lines to "Waiting for a connection".
    bool isOffline() const;
    void setOffline(bool offline);

    // --- Rows ---

    BitTorrent::Torrent *torrent(const QModelIndex &index) const;
    // The row of the torrent in column 0. Invalid when the torrent is filtered out.
    QModelIndex indexOf(const BitTorrent::Torrent *torrent) const;
    MinimalUtils::TorrentSummary summary(const QModelIndex &index) const;
    QString statusLine(const QModelIndex &index) const;
    // "File match: a.flac and 2 more", or empty.
    QString fileNote(const QModelIndex &index) const;

    // All torrents of the session, also the ones that are filtered out.
    int totalCount() const;
    QList<MinimalUtils::SimpleState> allStates() const;

    // --- Ticked rows (multi-select) ---

    bool isPicked(const QModelIndex &index) const;
    void setPicked(const QModelIndex &index, bool picked);
    // Ticks or unticks every row from `from` to `to`, both included.
    void setRangePicked(int fromRow, int toRow, bool picked);
    void pickAllShown();
    void clearPicked();
    int pickedCount() const;
    // In the order of the rows shown; ticked torrents that are filtered out come last.
    QList<BitTorrent::Torrent *> pickedTorrents() const;

    // --- The row that is open in the details pane ---

    BitTorrent::Torrent *openTorrent() const;
    void setOpenTorrent(BitTorrent::Torrent *torrent);

signals:
    void pickedChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool filterAcceptsColumn(int sourceColumn, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const override;

private:
    struct FileNames
    {
        QStringList lowerCase;
        QStringList original;
    };

    const MinimalUtils::TorrentSummary &summaryOf(const BitTorrent::Torrent *torrent) const;
    const MinimalUtils::SearchMatch &matchOf(const BitTorrent::Torrent *torrent) const;
    void forget(const BitTorrent::Torrent *torrent);
    void emitRowChanged(const BitTorrent::Torrent *torrent);
    void emitAllChanged();

    TransferListModel *m_sourceModel = nullptr;
    QString m_searchText;
    MinimalUtils::FilterGroup m_filterGroup = MinimalUtils::FilterGroup::All;
    MinimalUtils::SortField m_sortField = MinimalUtils::SortField::DateAdded;
    Qt::SortOrder m_sortOrder = Qt::DescendingOrder;
    bool m_offline = false;

    QSet<BitTorrent::Torrent *> m_picked;
    BitTorrent::Torrent *m_openTorrent = nullptr;

    mutable QHash<const BitTorrent::Torrent *, MinimalUtils::TorrentSummary> m_summaries;
    mutable QHash<const BitTorrent::Torrent *, FileNames> m_fileNames;
    mutable QHash<const BitTorrent::Torrent *, MinimalUtils::SearchMatch> m_matches;
};
