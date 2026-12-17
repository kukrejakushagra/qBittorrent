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

#include "minimalfiltermodel.h"

#include <algorithm>
#include <iterator>

#include <QDate>

#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "gui/transferlistmodel.h"
#include "torrentsummary.h"

namespace
{
    // The source columns that are kept, in the order of the table. A proxy keeps the order of the source,
    // so Seeds and Peers take two source columns after Ratio (their own come before Down). The text of
    // every column comes from the summary of the torrent, never from the source column.
    const int SOURCE_COLUMNS[MinimalFilterModel::ColumnCount] =
    {
        TransferListModel::TR_NAME,
        TransferListModel::TR_SIZE,
        TransferListModel::TR_PROGRESS,
        TransferListModel::TR_STATUS,
        TransferListModel::TR_DLSPEED,
        TransferListModel::TR_UPSPEED,
        TransferListModel::TR_ETA,
        TransferListModel::TR_RATIO,
        TransferListModel::TR_POPULARITY,
        TransferListModel::TR_CATEGORY,
        TransferListModel::TR_ADD_DATE
    };
    static_assert((TransferListModel::TR_RATIO < TransferListModel::TR_POPULARITY)
            && (TransferListModel::TR_POPULARITY < TransferListModel::TR_CATEGORY)
            && (TransferListModel::TR_CATEGORY < TransferListModel::TR_ADD_DATE));

    bool isNumericColumn(const int column)
    {
        switch (column)
        {
        case MinimalFilterModel::SizeColumn:
        case MinimalFilterModel::DownColumn:
        case MinimalFilterModel::UpColumn:
        case MinimalFilterModel::TimeLeftColumn:
        case MinimalFilterModel::RatioColumn:
        case MinimalFilterModel::SeedsColumn:
        case MinimalFilterModel::PeersColumn:
            return true;
        default:
            return false;
        }
    }
}

MinimalFilterModel::MinimalFilterModel(TransferListModel *sourceModel, QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_sourceModel {sourceModel}
{
    Q_ASSERT(sourceModel);

    // These connections are made before setSourceModel(). Slots run in the order of their
    // connections, so the caches are cleared before the proxy looks at the changed rows.
    connect(sourceModel, &QAbstractItemModel::dataChanged, this
            , [this](const QModelIndex &topLeft, const QModelIndex &bottomRight)
    {
        if ((topLeft.row() == 0) && (bottomRight.row() == (m_sourceModel->rowCount() - 1)))
        {
            m_summaries.clear();
            return;
        }

        for (int row = topLeft.row(); row <= bottomRight.row(); ++row)
            m_summaries.remove(m_sourceModel->torrentHandle(m_sourceModel->index(row, 0)));
    });
    connect(sourceModel, &QAbstractItemModel::rowsInserted, this
            , [this]([[maybe_unused]] const QModelIndex &parent, const int first, const int last)
    {
        // A new torrent may get the address of one that was removed.
        for (int row = first; row <= last; ++row)
        {
            const BitTorrent::Torrent *torrent = m_sourceModel->torrentHandle(m_sourceModel->index(row, 0));
            m_summaries.remove(torrent);
            m_fileNames.remove(torrent);
            m_matches.remove(torrent);
        }
    });
    connect(sourceModel, &QAbstractItemModel::rowsAboutToBeRemoved, this
            , [this]([[maybe_unused]] const QModelIndex &parent, const int first, const int last)
    {
        for (int row = first; row <= last; ++row)
            forget(m_sourceModel->torrentHandle(m_sourceModel->index(row, 0)));
    });
    connect(sourceModel, &QAbstractItemModel::modelReset, this, [this]()
    {
        m_summaries.clear();
        m_fileNames.clear();
        m_matches.clear();
        m_openTorrent = nullptr;
        if (!m_picked.isEmpty())
        {
            m_picked.clear();
            emit pickedChanged();
        }
    });
    connect(BitTorrent::Session::instance(), &BitTorrent::Session::torrentMetadataReceived, this
            , [this](BitTorrent::Torrent *torrent)
    {
        // The file list of a magnet link is known now.
        m_fileNames.remove(torrent);
        m_matches.remove(torrent);
        m_summaries.remove(torrent);
        if (!m_searchText.isEmpty())
            setSearchText(m_searchText);
    });

    setSourceModel(sourceModel);
    setDynamicSortFilter(true);
    // lessThan() applies the real field and order; see setSorting().
    sort(0, Qt::AscendingOrder);
}

QVariant MinimalFilterModel::data(const QModelIndex &index, const int role) const
{
    if (!index.isValid())
        return {};

    const BitTorrent::Torrent *torrent = this->torrent(index);
    if (!torrent)
        return {};

    const MinimalUtils::TorrentSummary &summary = summaryOf(torrent);

    switch (role)
    {
    case Qt::DisplayRole:
        switch (index.column())
        {
        case NameColumn:
            return summary.name;
        case SizeColumn:
            return MinimalUtils::formatSize(summary.wantedSize);
        case ProgressColumn:
            return MinimalUtils::formatPercent(summary.progress);
        case StatusColumn:
            return MinimalUtils::stateWord(summary.state);
        case DownColumn:
            return (summary.downloadSpeed > 0) ? MinimalUtils::formatSpeed(summary.downloadSpeed) : QString();
        case UpColumn:
            return (summary.uploadSpeed > 0) ? MinimalUtils::formatSpeed(summary.uploadSpeed) : QString();
        case TimeLeftColumn:
            if ((summary.state == MinimalUtils::SimpleState::Downloading) && !m_offline)
                return MinimalUtils::formatTimeLeftShort(summary.etaSeconds);
            return QString();
        case RatioColumn:
            return MinimalUtils::formatRatio(summary.ratio);
        case SeedsColumn:
            return MinimalUtils::isRunning(summary.state) ? MinimalUtils::formatCount(summary.seeds, summary.totalSeeds) : QString();
        case PeersColumn:
            return MinimalUtils::isRunning(summary.state) ? MinimalUtils::formatCount(summary.peers, summary.totalPeers) : QString();
        case AddedColumn:
            return MinimalUtils::formatDateTime(summary.addedOn, QDate::currentDate());
        default:
            return {};
        }

    case Qt::ToolTipRole:
        if (index.column() == NameColumn)
            return summary.name;
        return {};

    case Qt::AccessibleTextRole:
        if (index.column() == NameColumn)
            return u"%1, %2"_s.arg(summary.name, MinimalUtils::spokenText(MinimalUtils::statusLine(summary, m_offline)));
        return {};

    case Qt::CheckStateRole:
        if (index.column() == NameColumn)
            return m_picked.contains(const_cast<BitTorrent::Torrent *>(torrent)) ? Qt::Checked : Qt::Unchecked;
        return {};

    case Qt::TextAlignmentRole:
        return QVariant::fromValue<Qt::Alignment>((isNumericColumn(index.column()) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);

    default:
        return {};
    }
}

bool MinimalFilterModel::setData(const QModelIndex &index, const QVariant &value, const int role)
{
    if (!index.isValid() || (role != Qt::CheckStateRole) || (index.column() != NameColumn))
        return false;

    setPicked(index, (value.toInt() == Qt::Checked));
    return true;
}

QVariant MinimalFilterModel::headerData(const int section, const Qt::Orientation orientation, const int role) const
{
    if (orientation != Qt::Horizontal)
        return {};

    if (role == Qt::DisplayRole)
    {
        switch (section)
        {
        case NameColumn:
            return tr("Name");
        case SizeColumn:
            return tr("Size");
        case ProgressColumn:
            return tr("Progress");
        case StatusColumn:
            return tr("Status");
        case DownColumn:
            return tr("Down");
        case UpColumn:
            return tr("Up");
        case TimeLeftColumn:
            return tr("Time left");
        case RatioColumn:
            return tr("Ratio");
        case SeedsColumn:
            return tr("Seeds");
        case PeersColumn:
            return tr("Peers");
        case AddedColumn:
            return tr("Added");
        default:
            return {};
        }
    }

    if (role == Qt::TextAlignmentRole)
        return QVariant::fromValue<Qt::Alignment>((isNumericColumn(section) ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);

    return {};
}

Qt::ItemFlags MinimalFilterModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    Qt::ItemFlags result = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == NameColumn)
        result |= Qt::ItemIsUserCheckable;
    return result;
}

QString MinimalFilterModel::searchText() const
{
    return m_searchText;
}

void MinimalFilterModel::setSearchText(const QString &text)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    m_searchText = text;
    m_matches.clear();
    endFilterChange(Direction::Rows);
#else
    m_searchText = text;
    m_matches.clear();
    invalidateRowsFilter();
#endif
    // The file-match notes of the rows that stay may have changed.
    emitAllChanged();
}

MinimalUtils::FilterGroup MinimalFilterModel::filterGroup() const
{
    return m_filterGroup;
}

void MinimalFilterModel::setFilterGroup(const MinimalUtils::FilterGroup group)
{
    if (group == m_filterGroup)
        return;

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    m_filterGroup = group;
    endFilterChange(Direction::Rows);
#else
    m_filterGroup = group;
    invalidateRowsFilter();
#endif
}

MinimalUtils::SortField MinimalFilterModel::sortField() const
{
    return m_sortField;
}

Qt::SortOrder MinimalFilterModel::sortingOrder() const
{
    return m_sortOrder;
}

void MinimalFilterModel::setSorting(const MinimalUtils::SortField field, const Qt::SortOrder order)
{
    if ((field == m_sortField) && (order == m_sortOrder))
        return;

    m_sortField = field;
    m_sortOrder = order;
    invalidate();
}

bool MinimalFilterModel::sortFieldOfColumn(const int column, MinimalUtils::SortField &field)
{
    switch (column)
    {
    case NameColumn:
        field = MinimalUtils::SortField::Name;
        return true;
    case SizeColumn:
        field = MinimalUtils::SortField::Size;
        return true;
    case ProgressColumn:
        field = MinimalUtils::SortField::Progress;
        return true;
    case StatusColumn:
        field = MinimalUtils::SortField::Status;
        return true;
    case DownColumn:
        field = MinimalUtils::SortField::DownloadSpeed;
        return true;
    case UpColumn:
        field = MinimalUtils::SortField::UploadSpeed;
        return true;
    case RatioColumn:
        field = MinimalUtils::SortField::Ratio;
        return true;
    case AddedColumn:
        field = MinimalUtils::SortField::DateAdded;
        return true;
    default:
        return false;
    }
}

int MinimalFilterModel::columnOfSortField(const MinimalUtils::SortField field)
{
    switch (field)
    {
    case MinimalUtils::SortField::Name:
        return NameColumn;
    case MinimalUtils::SortField::Size:
        return SizeColumn;
    case MinimalUtils::SortField::Progress:
        return ProgressColumn;
    case MinimalUtils::SortField::Status:
        return StatusColumn;
    case MinimalUtils::SortField::DownloadSpeed:
        return DownColumn;
    case MinimalUtils::SortField::UploadSpeed:
        return UpColumn;
    case MinimalUtils::SortField::Ratio:
        return RatioColumn;
    case MinimalUtils::SortField::DateAdded:
        return AddedColumn;
    default:
        return -1;
    }
}

bool MinimalFilterModel::isOffline() const
{
    return m_offline;
}

void MinimalFilterModel::setOffline(const bool offline)
{
    if (offline == m_offline)
        return;

    m_offline = offline;
    emitAllChanged();
}

BitTorrent::Torrent *MinimalFilterModel::torrent(const QModelIndex &index) const
{
    if (!index.isValid())
        return nullptr;
    return m_sourceModel->torrentHandle(mapToSource(index));
}

QModelIndex MinimalFilterModel::indexOf(const BitTorrent::Torrent *torrent) const
{
    if (!torrent)
        return {};

    // The source model has no public search, and its rows are few enough to walk.
    const int count = rowCount();
    for (int row = 0; row < count; ++row)
    {
        const QModelIndex proxyIndex = index(row, NameColumn);
        if (this->torrent(proxyIndex) == torrent)
            return proxyIndex;
    }
    return {};
}

MinimalUtils::TorrentSummary MinimalFilterModel::summary(const QModelIndex &index) const
{
    const BitTorrent::Torrent *torrent = this->torrent(index);
    return torrent ? summaryOf(torrent) : MinimalUtils::TorrentSummary {};
}

QString MinimalFilterModel::statusLine(const QModelIndex &index) const
{
    const BitTorrent::Torrent *torrent = this->torrent(index);
    return torrent ? MinimalUtils::statusLine(summaryOf(torrent), m_offline) : QString();
}

QString MinimalFilterModel::fileNote(const QModelIndex &index) const
{
    if (m_searchText.isEmpty())
        return {};

    const BitTorrent::Torrent *torrent = this->torrent(index);
    return torrent ? matchOf(torrent).fileNote : QString();
}

int MinimalFilterModel::totalCount() const
{
    return m_sourceModel->rowCount();
}

QList<MinimalUtils::SimpleState> MinimalFilterModel::allStates() const
{
    const int count = m_sourceModel->rowCount();
    QList<MinimalUtils::SimpleState> result;
    result.reserve(count);
    for (int row = 0; row < count; ++row)
    {
        const BitTorrent::Torrent *torrent = m_sourceModel->torrentHandle(m_sourceModel->index(row, 0));
        if (torrent)
            result.append(summaryOf(torrent).state);
    }
    return result;
}

bool MinimalFilterModel::isPicked(const QModelIndex &index) const
{
    return m_picked.contains(torrent(index));
}

void MinimalFilterModel::setPicked(const QModelIndex &index, const bool picked)
{
    BitTorrent::Torrent *torrent = this->torrent(index);
    if (!torrent || (m_picked.contains(torrent) == picked))
        return;

    if (picked)
        m_picked.insert(torrent);
    else
        m_picked.remove(torrent);

    emitRowChanged(torrent);
    emit pickedChanged();
}

void MinimalFilterModel::setRangePicked(const int fromRow, const int toRow, const bool picked)
{
    const int first = std::max(0, std::min(fromRow, toRow));
    const int last = std::min((rowCount() - 1), std::max(fromRow, toRow));
    if (first > last)
        return;

    for (int row = first; row <= last; ++row)
    {
        BitTorrent::Torrent *torrent = this->torrent(index(row, NameColumn));
        if (!torrent)
            continue;

        if (picked)
            m_picked.insert(torrent);
        else
            m_picked.remove(torrent);
    }

    emit dataChanged(index(first, 0), index(last, (ColumnCount - 1)), {Qt::CheckStateRole});
    emit pickedChanged();
}

void MinimalFilterModel::pickAllShown()
{
    setRangePicked(0, (rowCount() - 1), true);
}

void MinimalFilterModel::clearPicked()
{
    if (m_picked.isEmpty())
        return;

    m_picked.clear();
    emitAllChanged();
    emit pickedChanged();
}

int MinimalFilterModel::pickedCount() const
{
    return m_picked.size();
}

QList<BitTorrent::Torrent *> MinimalFilterModel::pickedTorrents() const
{
    QList<BitTorrent::Torrent *> result;
    result.reserve(m_picked.size());

    const int count = rowCount();
    for (int row = 0; row < count; ++row)
    {
        BitTorrent::Torrent *torrent = this->torrent(index(row, NameColumn));
        if (torrent && m_picked.contains(torrent))
            result.append(torrent);
    }

    if (result.size() < m_picked.size())
    {
        const QSet<BitTorrent::Torrent *> shown {result.cbegin(), result.cend()};
        for (BitTorrent::Torrent *torrent : m_picked)
        {
            if (!shown.contains(torrent))
                result.append(torrent);
        }
    }

    return result;
}

BitTorrent::Torrent *MinimalFilterModel::openTorrent() const
{
    return m_openTorrent;
}

void MinimalFilterModel::setOpenTorrent(BitTorrent::Torrent *torrent)
{
    if (torrent == m_openTorrent)
        return;

    const BitTorrent::Torrent *previous = m_openTorrent;
    m_openTorrent = torrent;
    emitRowChanged(previous);
    emitRowChanged(torrent);
}

bool MinimalFilterModel::filterAcceptsRow(const int sourceRow, const QModelIndex &sourceParent) const
{
    const BitTorrent::Torrent *torrent = m_sourceModel->torrentHandle(m_sourceModel->index(sourceRow, 0, sourceParent));
    if (!torrent)
        return false;

    if (!MinimalUtils::matchesFilter(summaryOf(torrent).state, m_filterGroup))
        return false;

    if (m_searchText.isEmpty())
        return true;

    return matchOf(torrent).matches;
}

bool MinimalFilterModel::filterAcceptsColumn(const int sourceColumn, [[maybe_unused]] const QModelIndex &sourceParent) const
{
    return std::ranges::find(SOURCE_COLUMNS, sourceColumn) != std::ranges::end(SOURCE_COLUMNS);
}

bool MinimalFilterModel::lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const
{
    const BitTorrent::Torrent *left = m_sourceModel->torrentHandle(sourceLeft);
    const BitTorrent::Torrent *right = m_sourceModel->torrentHandle(sourceRight);
    if (!left || !right)
        return (left != nullptr);

    return MinimalUtils::sortsBefore(summaryOf(left), summaryOf(right), m_sortField, m_sortOrder);
}

const MinimalUtils::TorrentSummary &MinimalFilterModel::summaryOf(const BitTorrent::Torrent *torrent) const
{
    auto iter = m_summaries.find(torrent);
    if (iter == m_summaries.end())
        iter = m_summaries.insert(torrent, MinimalUtils::summarize(torrent));
    return iter.value();
}

const MinimalUtils::SearchMatch &MinimalFilterModel::matchOf(const BitTorrent::Torrent *torrent) const
{
    auto iter = m_matches.find(torrent);
    if (iter != m_matches.end())
        return iter.value();

    const QString name = summaryOf(torrent).name;
    // The file names are needed only when the torrent name does not match.
    MinimalUtils::SearchMatch match = MinimalUtils::matchTorrent(m_searchText, name, {}, {});
    if (!match.matches)
    {
        auto namesIter = m_fileNames.find(torrent);
        if (namesIter == m_fileNames.end())
        {
            const QStringList original = MinimalUtils::fileNames(torrent);
            QStringList lowerCase;
            lowerCase.reserve(original.size());
            for (const QString &fileName : original)
                lowerCase.append(fileName.toLower());
            namesIter = m_fileNames.insert(torrent, {lowerCase, original});
        }
        match = MinimalUtils::matchTorrent(m_searchText, name, namesIter->lowerCase, namesIter->original);
    }

    return m_matches.insert(torrent, match).value();
}

void MinimalFilterModel::forget(const BitTorrent::Torrent *torrent)
{
    m_summaries.remove(torrent);
    m_fileNames.remove(torrent);
    m_matches.remove(torrent);

    if (m_openTorrent == torrent)
        m_openTorrent = nullptr;

    if (m_picked.remove(const_cast<BitTorrent::Torrent *>(torrent)))
        emit pickedChanged();
}

void MinimalFilterModel::emitRowChanged(const BitTorrent::Torrent *torrent)
{
    const QModelIndex proxyIndex = indexOf(torrent);
    if (proxyIndex.isValid())
        emit dataChanged(proxyIndex, index(proxyIndex.row(), (ColumnCount - 1)));
}

void MinimalFilterModel::emitAllChanged()
{
    const int count = rowCount();
    if (count > 0)
        emit dataChanged(index(0, 0), index((count - 1), (ColumnCount - 1)));
}
