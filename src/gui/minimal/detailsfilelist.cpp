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

#include "detailsfilelist.h"

#include <algorithm>
#include <utility>

#include <QAbstractListModel>
#include <QBoxLayout>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QFontMetricsF>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QToolTip>

#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/path.h"
#include "gui/utils.h"
#include "detailstext.h"
#include "minimaltheme.h"
#include "sparkline.h"
#include "speedhistory.h"
#include "torrentsummary.h"
#include "widgets/minimalmenu.h"
#include "widgets/themedlabel.h"
#include "widgets/thinprogressbar.h"

using BitTorrent::DownloadPriority;
using MinimalUtils::FilePriority;
using MinimalUtils::FileTreeRow;
using MinimalUtils::FolderSummary;
using MinimalUtils::PriorityBadge;
using MinimalUtils::TickState;

namespace
{
    const int ROW_PADDING = 8;
    const int ROW_GAP = 2;
    const int ROW_RADIUS = 10;
    const int CHECK_SIZE = 16;
    const int COLUMN_GAP = 10;
    // each level of the tree moves the rows this far to the right; a thin line under the checkbox of the
    // folder joins its content
    const int INDENT = 24;
    // the small picture of the kind of file, or of a folder
    const int TILE_SIZE = 28;
    const int TILE_RADIUS = 8;
    const int TILE_ICON_SIZE = 15;
    // the "More" button, shown while the row is hovered or has the keyboard focus
    const int MORE_SIZE = 28;
    // the chevron at the end of a folder row; it points up while the folder is open
    const int CHEVRON_BOX = 28;
    const int CHEVRON_ICON_SIZE = 16;
    const int MORE_CHEVRON_GAP = 2;
    const int NAME_LINE_HEIGHT = 20;
    const int NOTE_LINE_HEIGHT = 16;
    const int NAME_MAX_LINES = 2;
    // the "High", "First" or "Mixed" pill before the line under the name
    const int BADGE_HEIGHT = 16;
    const int BADGE_PADDING = 7;
    const int BADGE_GAP = 6;
    // the check before "Done"
    const int DONE_ICON_SIZE = 12;
    const int DONE_ICON_GAP = 3;
    // the thin bar under the line of a file or a folder that is partly downloaded
    const int BAR_GAP = 5;
    const int BAR_HEIGHT = 3;
    const int MINIMUM_HEIGHT = 72;
    // where the name starts, from the indent of the row
    const int TEXT_LEFT = ROW_PADDING + CHECK_SIZE + COLUMN_GAP + TILE_SIZE + COLUMN_GAP;

    QFont nameFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
    }

    QFont badgeFont()
    {
        QFont font = MinimalTheme::font(MinimalTheme::FontRole::SmallMedium);
        font.setPixelSize(11);
        font.setWeight(QFont::DemiBold);
        return font;
    }

    struct TileLook
    {
        MinimalTheme::Icon icon = MinimalTheme::Icon::File;
        MinimalTheme::Token background = MinimalTheme::Secondary;
        MinimalTheme::Token foreground = MinimalTheme::MutedForeground;
    };

    TileLook tileLook(const MinimalUtils::FileKind kind)
    {
        switch (kind)
        {
        case MinimalUtils::FileKind::Video:
            return {MinimalTheme::Icon::Video, MinimalTheme::WarningSoft, MinimalTheme::Warning};
        case MinimalUtils::FileKind::Image:
            return {MinimalTheme::Icon::Image, MinimalTheme::Secondary, MinimalTheme::Success};
        case MinimalUtils::FileKind::Audio:
            return {MinimalTheme::Icon::Audio, MinimalTheme::BrandSoft, MinimalTheme::Brand};
        case MinimalUtils::FileKind::Document:
            return {MinimalTheme::Icon::Document, MinimalTheme::DestructiveSoft, MinimalTheme::DestructiveText};
        case MinimalUtils::FileKind::Code:
            return {MinimalTheme::Icon::Code, MinimalTheme::Secondary, MinimalTheme::MutedForeground};
        case MinimalUtils::FileKind::Archive:
            return {MinimalTheme::Icon::Archive, MinimalTheme::Secondary, MinimalTheme::MutedForeground};
        case MinimalUtils::FileKind::Other:
            break;
        }
        return {};
    }

    ProgressTone barTone(const MinimalUtils::SimpleState state)
    {
        switch (MinimalUtils::progressTone(state))
        {
        case MinimalUtils::ProgressTone::Success:
            // the torrent is complete; a partly downloaded file in it is a file that was skipped before
            return ProgressTone::Brand;
        case MinimalUtils::ProgressTone::Warning:
            return ProgressTone::Warning;
        case MinimalUtils::ProgressTone::Danger:
            return ProgressTone::Danger;
        case MinimalUtils::ProgressTone::Muted:
            return ProgressTone::Muted;
        case MinimalUtils::ProgressTone::Brand:
            break;
        }
        return ProgressTone::Brand;
    }

    // The priorities the interface knows: skipped, normal, high and first.
    DownloadPriority simplePriority(const DownloadPriority priority)
    {
        switch (priority)
        {
        case DownloadPriority::Ignored:
        case DownloadPriority::High:
        case DownloadPriority::Maximum:
            return priority;
        default:
            return DownloadPriority::Normal;
        }
    }

    FilePriority toFilePriority(const DownloadPriority priority)
    {
        switch (priority)
        {
        case DownloadPriority::Ignored:
            return FilePriority::Skipped;
        case DownloadPriority::High:
            return FilePriority::High;
        case DownloadPriority::Maximum:
            return FilePriority::First;
        default:
            return FilePriority::Normal;
        }
    }

    // The three choices of the menus: Normal, High and First (the highest priority of the engine).
    const DownloadPriority MENU_PRIORITIES[] = {DownloadPriority::Normal, DownloadPriority::High, DownloadPriority::Maximum};

    // The priorities with the given ticks. A file that is unticked keeps its priority in `beforeSkip`;
    // a file that is ticked again gets it back.
    QList<DownloadPriority> applyTicks(QList<DownloadPriority> priorities, const QList<bool> &wanted
            , QHash<int, DownloadPriority> &beforeSkip)
    {
        const qsizetype count = std::min(priorities.size(), wanted.size());
        for (qsizetype i = 0; i < count; ++i)
        {
            const int file = static_cast<int>(i);
            const bool isSkipped = (priorities.at(i) == DownloadPriority::Ignored);
            if (wanted.at(i) && isSkipped)
            {
                priorities[i] = beforeSkip.value(file, DownloadPriority::Normal);
            }
            else if (!wanted.at(i) && !isSkipped)
            {
                beforeSkip[file] = simplePriority(priorities.at(i));
                priorities[i] = DownloadPriority::Ignored;
            }
        }
        return priorities;
    }

    QList<bool> ticksOf(const QList<DownloadPriority> &priorities)
    {
        QList<bool> wanted;
        wanted.reserve(priorities.size());
        for (const DownloadPriority priority : priorities)
            wanted.append(priority != DownloadPriority::Ignored);
        return wanted;
    }

    void paintCheckBox(QPainter *painter, const QRectF &box, const TickState state)
    {
        if (state == TickState::Off)
        {
            painter->setPen(QPen(MinimalTheme::color(MinimalTheme::Primary), 1));
            painter->setBrush(MinimalTheme::color(MinimalTheme::Background));
            painter->drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
            return;
        }

        painter->setPen(Qt::NoPen);
        painter->setBrush(MinimalTheme::color(MinimalTheme::Primary));
        painter->drawRoundedRect(box, 4, 4);
        // some files of the folder are ticked: a dash
        const MinimalTheme::Icon mark = (state == TickState::Mixed) ? MinimalTheme::Icon::Minus : MinimalTheme::Icon::Check;
        MinimalTheme::paintIcon(painter, mark, box.adjusted(2, 2, -2, -2), MinimalTheme::color(MinimalTheme::PrimaryForeground), 2);
    }
}

// The rows that the tree shows now, and what the list knows about the files and folders.
class DetailsFileModel final : public QAbstractListModel
{
public:
    explicit DetailsFileModel(DetailsFileList *view)
        : QAbstractListModel(view)
        , m_view {view}
    {
    }

    int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(rows.size());
    }

    QVariant data(const QModelIndex &index, const int role) const override
    {
        if (!index.isValid() || (index.row() >= rows.size()))
            return {};

        const int row = index.row();
        switch (role)
        {
        case Qt::DisplayRole:
            return m_view->rowName(row);
        case Qt::AccessibleTextRole:
            {
                QString text = m_view->rowName(row);
                const FileTreeRow &item = rows.at(row);
                if (item.isFolder)
                    text += u", "_s + (m_view->isFolderOpen(item.index) ? DetailsFileList::tr("open folder") : DetailsFileList::tr("closed folder"));
                const QString badge = MinimalUtils::priorityBadgeToolTip(m_view->rowBadge(row));
                if (!badge.isEmpty())
                    text += u", "_s + badge;
                bool isDone = false;
                const QString note = m_view->rowNote(row, &isDone);
                return QString(text + u", "_s + note);
            }
        case Qt::CheckStateRole:
            {
                const FileTreeRow &item = rows.at(row);
                const TickState state = item.isFolder ? folderSummaries.value(item.index).tick
                        : ((priorities.value(item.index, DownloadPriority::Normal) == DownloadPriority::Ignored) ? TickState::Off : TickState::On);
                switch (state)
                {
                case TickState::On:
                    return Qt::Checked;
                case TickState::Mixed:
                    return Qt::PartiallyChecked;
                case TickState::Off:
                    break;
                }
                return Qt::Unchecked;
            }
        default:
            return {};
        }
    }

    // New files. The rows are set by the view afterwards.
    void setFiles(const QStringList &newPaths, const QList<qint64> &newSizes)
    {
        beginResetModel();
        rows.clear();
        paths = newPaths;
        sizes = newSizes;
        tree = MinimalUtils::buildFileTree(paths);

        const QFontMetricsF metrics {nameFont()};
        fileNameWidths.clear();
        fileNameWidths.reserve(paths.size());
        kinds.clear();
        kinds.reserve(paths.size());
        for (const QString &name : asConst(tree.fileNames))
        {
            fileNameWidths.append(metrics.horizontalAdvance(name));
            kinds.append(MinimalUtils::fileKind(name));
        }
        folderNameWidths.clear();
        folderFiles.clear();
        for (int folder = 0; folder < tree.folders.size(); ++folder)
        {
            folderNameWidths.append(metrics.horizontalAdvance(tree.folders.at(folder).name));
            folderFiles.append(tree.filesIn(folder));
        }

        progress.clear();
        priorities = QList<DownloadPriority>(paths.size(), DownloadPriority::Normal);
        speeds.clear();
        sampleHistory.clear();
        folderSummaries.clear();
        folderBadges.clear();
        endResetModel();
    }

    void setRows(const QList<FileTreeRow> &newRows)
    {
        beginResetModel();
        rows = newRows;
        endResetModel();
    }

    QList<FileTreeRow> rows;
    QStringList paths;  // inside the torrent, without the folder that all files share, with "/"
    QList<qint64> sizes;
    MinimalUtils::FileTree tree;
    QList<QList<int>> folderFiles;  // all files inside each folder
    QList<qreal> fileNameWidths;
    QList<qreal> folderNameWidths;
    QList<MinimalUtils::FileKind> kinds;
    QList<qreal> progress;  // empty in the pick mode
    QList<DownloadPriority> priorities;
    QList<FilePriority> simplePriorities;
    QList<qint64> speeds;
    QList<QList<qint64>> sampleHistory;
    QList<FolderSummary> folderSummaries;
    QList<PriorityBadge> folderBadges;

private:
    DetailsFileList *m_view = nullptr;
};

class DetailsFileDelegate final : public QStyledItemDelegate
{
public:
    explicit DetailsFileDelegate(DetailsFileList *view)
        : QStyledItemDelegate(view)
        , m_view {view}
    {
    }

    QSize sizeHint([[maybe_unused]] const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        return {100, m_view->rowHeight(index.row())};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const int row = index.row();
        if (!m_view->isRowValid(row))
            return;

        const DetailsFileModel *model = m_view->m_model;
        const FileTreeRow item = m_view->treeRow(row);
        const DetailsFileList::RowParts parts = m_view->rowParts(row, option.rect);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        // the thin lines that join the content of a folder, under the checkbox of each folder above
        for (int level = 0; level < item.depth; ++level)
        {
            const qreal x = option.rect.left() + (level * INDENT) + ROW_PADDING + (CHECK_SIZE / 2.0) - 0.5;
            painter->fillRect(QRectF(x, option.rect.top(), 1, option.rect.height()), MinimalTheme::color(MinimalTheme::Border));
        }

        if (row == m_view->m_hoveredRow)
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(MinimalTheme::color(MinimalTheme::Accent, 0.6));
            painter->drawRoundedRect(parts.head, ROW_RADIUS, ROW_RADIUS);
        }

        // the checkbox: ticked means "download this file"; a folder is mixed while only some files in it are ticked
        TickState tick = TickState::On;
        if (item.isFolder)
            tick = model->folderSummaries.value(item.index).tick;
        else if (m_view->isSkipped(item.index))
            tick = TickState::Off;
        paintCheckBox(painter, parts.box, tick);

        // the kind of file, or a folder; faint when nothing of it downloads
        const TileLook look = item.isFolder ? TileLook {MinimalTheme::Icon::Folder, MinimalTheme::BrandSoft, MinimalTheme::Brand}
                : tileLook(model->kinds.value(item.index, MinimalUtils::FileKind::Other));
        const bool isFaint = (tick == TickState::Off);
        painter->setOpacity(isFaint ? 0.45 : 1);
        painter->setPen(Qt::NoPen);
        painter->setBrush(MinimalTheme::color(look.background));
        painter->drawRoundedRect(parts.tile, TILE_RADIUS, TILE_RADIUS);
        const QRectF tileIcon {(parts.tile.center().x() - (TILE_ICON_SIZE / 2.0)), (parts.tile.center().y() - (TILE_ICON_SIZE / 2.0)), TILE_ICON_SIZE, TILE_ICON_SIZE};
        MinimalTheme::paintIcon(painter, look.icon, tileIcon, MinimalTheme::color(look.foreground), 1.4);
        painter->setOpacity(1);

        DetailsText::paintWrapped(painter, parts.name, m_view->rowName(row), nameFont()
                , MinimalTheme::color(isFaint ? MinimalTheme::MutedForeground : MinimalTheme::Foreground), NAME_MAX_LINES);

        // the priority badge, then the line under the name
        const PriorityBadge badge = m_view->rowBadge(row);
        if (!parts.badge.isEmpty())
        {
            const bool isMixed = (badge == PriorityBadge::Mixed);
            const qreal radius = parts.badge.height() / 2;
            if (isMixed)
            {
                painter->setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(parts.badge.adjusted(0.5, 0.5, -0.5, -0.5), (radius - 0.5), (radius - 0.5));
            }
            else
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(MinimalTheme::color(MinimalTheme::BrandSoft));
                painter->drawRoundedRect(parts.badge, radius, radius);
            }
            painter->setFont(badgeFont());
            painter->setPen(MinimalTheme::color(isMixed ? MinimalTheme::MutedForeground : MinimalTheme::Brand));
            painter->drawText(parts.badge, Qt::AlignCenter, MinimalUtils::priorityBadgeText(badge));
        }

        const QFont noteFont = MinimalTheme::font(MinimalTheme::FontRole::Small, true);
        const QFontMetricsF noteMetrics {noteFont};
        bool isDone = false;
        const QString note = m_view->rowNote(row, &isDone);
        painter->setFont(noteFont);
        painter->setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
        if (isDone)
        {
            // "412 MB · ✓ Done", the end in green
            const QString done = DetailsFileList::tr("Done");
            const QString lead = note.chopped(done.size());
            const qreal doneWidth = DONE_ICON_SIZE + DONE_ICON_GAP + noteMetrics.horizontalAdvance(done);
            const QString shownLead = noteMetrics.elidedText(lead, Qt::ElideRight, std::max<qreal>(0, (parts.note.width() - doneWidth)));
            const qreal leadWidth = noteMetrics.horizontalAdvance(shownLead);
            painter->drawText(parts.note, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine), shownLead);
            const QColor success = MinimalTheme::color(MinimalTheme::Success);
            const QRectF icon {(parts.note.left() + leadWidth), (parts.note.center().y() - (DONE_ICON_SIZE / 2.0)), DONE_ICON_SIZE, DONE_ICON_SIZE};
            MinimalTheme::paintIcon(painter, MinimalTheme::Icon::Check, icon, success, 2);
            painter->setPen(success);
            painter->drawText(parts.note.adjusted((leadWidth + DONE_ICON_SIZE + DONE_ICON_GAP), 0, 0, 0)
                    , (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine), done);
        }
        else
        {
            painter->drawText(parts.note, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine)
                    , noteMetrics.elidedText(note, Qt::ElideRight, parts.note.width()));
        }

        if (!parts.bar.isEmpty())
        {
            const qreal progress = item.isFolder ? model->folderSummaries.value(item.index).progress : model->progress.value(item.index);
            paintThinProgressBar(painter, parts.bar, (std::clamp<qreal>(progress, 0, 1) * 100), m_view->m_barTone);
        }

        // "More": only while the row is hovered or has the keyboard focus. A right click opens the same menu.
        const bool hasKeyboardFocus = m_view->m_focusVisible && m_view->hasFocus() && (m_view->currentIndex() == index);
        if (!parts.more.isEmpty() && ((row == m_view->m_hoveredRow) || hasKeyboardFocus))
        {
            if ((row == m_view->m_hoveredRow) && m_view->m_moreHovered)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(MinimalTheme::color(MinimalTheme::Accent));
                painter->drawEllipse(parts.more);
            }
            MinimalTheme::paintIcon(painter, MinimalTheme::Icon::More, parts.more.adjusted(6, 6, -6, -6), MinimalTheme::color(MinimalTheme::Foreground));
        }

        if (!parts.chevron.isEmpty())
        {
            const QRectF icon {(parts.chevron.center().x() - (CHEVRON_ICON_SIZE / 2.0)), (parts.chevron.center().y() - (CHEVRON_ICON_SIZE / 2.0))
                , CHEVRON_ICON_SIZE, CHEVRON_ICON_SIZE};
            MinimalTheme::paintIcon(painter, (m_view->isFolderOpen(item.index) ? MinimalTheme::Icon::ChevronUp : MinimalTheme::Icon::ChevronDown)
                    , icon, MinimalTheme::color(MinimalTheme::MutedForeground));
        }

        if (hasKeyboardFocus)
            MinimalTheme::paintFocusRing(painter, parts.head, ROW_RADIUS);

        painter->restore();
    }

private:
    DetailsFileList *m_view = nullptr;
};

DetailsFileList::DetailsFileList(SpeedHistory *speedHistory, QWidget *parent)
    : QListView(parent)
    , m_speedHistory {speedHistory}
    , m_model {new DetailsFileModel(this)}
{
    setModel(m_model);
    setItemDelegate(new DetailsFileDelegate(this));
    setFrameShape(QFrame::NoFrame);
    setSelectionMode(QAbstractItemView::NoSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setResizeMode(QListView::Adjust);
    setUniformItemSizes(false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(tr("Files"));
    verticalScrollBar()->setSingleStep(24);
    viewport()->setAutoFillBackground(false);
    viewport()->setMouseTracking(true);

    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, viewport(), qOverload<>(&QWidget::update));
}

DetailsFileList::~DetailsFileList() = default;

void DetailsFileList::setTorrent(BitTorrent::Torrent *torrent)
{
    if ((torrent == m_torrent) && !m_pickMode)
        return;

    m_torrent = torrent;
    reloadFiles();
}

void DetailsFileList::reloadFiles()
{
    m_pickMode = false;
    QStringList paths;
    QList<qint64> sizes;
    if (m_torrent && m_torrent->hasMetadata())
    {
        PathList filePaths = m_torrent->filePaths();
        // The tree does not show the folder that all files share.
        Path::stripRootFolder(filePaths);
        paths.reserve(filePaths.size());
        sizes.reserve(filePaths.size());
        for (qsizetype i = 0; i < filePaths.size(); ++i)
        {
            paths.append(filePaths.at(i).data());
            sizes.append(m_torrent->fileSize(static_cast<int>(i)));
        }
    }

    m_hoveredRow = -1;
    m_pressedRow = -1;
    m_model->setFiles(paths, sizes);
    if (m_torrent && m_torrent->hasMetadata())
    {
        m_model->priorities = m_torrent->filePriorities();
        m_model->progress = m_torrent->filesProgress();
    }
    updateSummaries();
    rebuildRows();
    verticalScrollBar()->setValue(0);
    refresh();
    emit selectionChanged();
}

void DetailsFileList::refresh()
{
    if (!m_torrent || !m_torrent->hasMetadata() || m_pickMode)
        return;

    QList<bool> barsBefore;
    barsBefore.reserve(m_model->rows.size());
    for (int row = 0; row < m_model->rows.size(); ++row)
        barsBefore.append(hasBar(row));

    const QList<DownloadPriority> prioritiesBefore = m_model->priorities;
    m_model->progress = m_torrent->filesProgress();
    m_model->priorities = m_torrent->filePriorities();
    const bool isWatched = m_speedHistory && (m_speedHistory->watchedTorrent() == m_torrent->id());
    m_model->speeds = isWatched ? m_speedHistory->fileSpeeds() : QList<qint64>();
    const MinimalUtils::SimpleState state = MinimalUtils::simpleState(m_torrent->state());
    m_showSpeed = (state == MinimalUtils::SimpleState::Downloading);
    m_barTone = barTone(state);
    updateSummaries();
    updateMenuGraph();

    // A row with a bar is taller. Lay the rows out again only when a bar comes or goes.
    bool barsChanged = false;
    for (int row = 0; row < barsBefore.size(); ++row)
    {
        if (barsBefore.at(row) != hasBar(row))
        {
            barsChanged = true;
            break;
        }
    }
    if (barsChanged)
        relayout();
    else
        viewport()->update();

    if (ticksOf(prioritiesBefore) != ticksOf(m_model->priorities))
        emit selectionChanged();
}

void DetailsFileList::setSampleFiles(const QList<SampleFile> &files, const bool showSpeed)
{
    m_torrent = nullptr;
    m_pickMode = false;
    m_sampleMemory = {};

    QStringList paths;
    QList<qint64> sizes;
    for (const SampleFile &file : files)
    {
        paths.append(file.name);
        sizes.append(file.size);
    }

    m_hoveredRow = -1;
    m_model->setFiles(paths, sizes);
    m_model->priorities.clear();
    for (const SampleFile &file : files)
    {
        m_model->progress.append(file.progress);
        m_model->priorities.append(file.priority);
        m_model->speeds.append(file.history.isEmpty() ? 0 : file.history.constLast());
        m_model->sampleHistory.append(file.history);
    }
    m_showSpeed = showSpeed;
    updateSummaries();
    rebuildRows();
    emit selectionChanged();
}

void DetailsFileList::setPickFiles(const QStringList &paths, const QList<qint64> &sizes)
{
    m_torrent = nullptr;
    m_pickMode = true;
    m_sampleMemory = {};
    m_showSpeed = false;
    m_hoveredRow = -1;
    m_model->setFiles(paths, sizes);
    updateSummaries();
    rebuildRows();
    verticalScrollBar()->setValue(0);
    emit selectionChanged();
}

QList<bool> DetailsFileList::wantedFiles() const
{
    return ticksOf(m_model->priorities);
}

int DetailsFileList::fileCount() const
{
    return static_cast<int>(m_model->paths.size());
}

int DetailsFileList::folderCount() const
{
    return m_model->tree.folderCount();
}

int DetailsFileList::tickedCount() const
{
    return folderSummary(0).tickedCount;
}

qint64 DetailsFileList::tickedSize() const
{
    return folderSummary(0).tickedSize;
}

int DetailsFileList::restorableCount() const
{
    return MinimalUtils::restorableCount(memory().savedPick, wantedFiles());
}

void DetailsFileList::selectAllOrNone()
{
    const QList<bool> before = wantedFiles();
    const MinimalUtils::SelectAllResult result = MinimalUtils::selectAllOrNone(before);
    if (result.rememberBefore)
        memory().savedPick = before;
    setWanted(result.wanted);
    if (!result.toast.isEmpty() && !m_pickMode)
        requestUndoToast(result.toast, before);
}

void DetailsFileList::restoreSelection()
{
    const int count = restorableCount();
    if (count <= 0)
        return;

    const QList<bool> before = wantedFiles();
    setWanted(memory().savedPick);
    requestUndoToast(MinimalUtils::restoredToastTitle(count), before);
}

void DetailsFileList::setFolderOpen(const QString &path, const bool open)
{
    memory().openState.insert(path, open);
    rebuildRows();
}

void DetailsFileList::setPreferredMaximumHeight(const int height)
{
    m_preferredMaximumHeight = height;
    updateGeometry();
}

QSize DetailsFileList::sizeHint() const
{
    return {320, std::clamp(m_contentHeight, MINIMUM_HEIGHT, std::max(m_preferredMaximumHeight, MINIMUM_HEIGHT))};
}

QSize DetailsFileList::minimumSizeHint() const
{
    return {200, std::min(std::max(m_contentHeight, 1), MINIMUM_HEIGHT)};
}

void DetailsFileList::updateGeometries()
{
    QListView::updateGeometries();

    const int contentHeight = contentsSize().height();
    if (contentHeight != m_contentHeight)
    {
        m_contentHeight = contentHeight;
        setMaximumHeight(std::max(contentHeight, 1));
        updateGeometry();
        emit contentHeightChanged();
    }
}

void DetailsFileList::mousePressEvent(QMouseEvent *event)
{
    m_pressedRow = (event->button() == Qt::LeftButton) ? headRowAt(event->position().toPoint()) : -1;
    QListView::mousePressEvent(event);
}

void DetailsFileList::mouseReleaseEvent(QMouseEvent *event)
{
    const int pressedRow = m_pressedRow;
    m_pressedRow = -1;
    QListView::mouseReleaseEvent(event);

    if ((event->button() != Qt::LeftButton) || (pressedRow < 0))
        return;

    const QPoint pos = event->position().toPoint();
    if (headRowAt(pos) != pressedRow)
        return;

    if (isOnBox(pressedRow, pos))
    {
        toggleRow(pressedRow);
    }
    else if (isOnMore(pressedRow, pos))
    {
        // the menu opens under the button and ends at its right edge
        const QRectF more = rowParts(pressedRow).more;
        showMenu(pressedRow, viewport()->mapToGlobal(QPoint(qRound(more.right()), qRound(more.bottom() + 4))), true);
    }
    else
    {
        activateRow(pressedRow, event->globalPosition().toPoint());
    }
}

void DetailsFileList::mouseDoubleClickEvent(QMouseEvent *event)
{
    // The first click of a double click already did the work. The second one must not undo it.
    m_pressedRow = -1;
    event->accept();
}

void DetailsFileList::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint pos = event->position().toPoint();
    const int row = headRowAt(pos);
    setHoveredRow(row);
    const bool moreHovered = (row >= 0) && isOnMore(row, pos);
    if (moreHovered != m_moreHovered)
    {
        m_moreHovered = moreHovered;
        viewport()->update();
    }
    QListView::mouseMoveEvent(event);
}

void DetailsFileList::leaveEvent(QEvent *event)
{
    setHoveredRow(-1);
    QListView::leaveEvent(event);
}

void DetailsFileList::keyPressEvent(QKeyEvent *event)
{
    const int row = currentIndex().isValid() ? currentIndex().row() : -1;
    const bool isFolder = isRowValid(row) && treeRow(row).isFolder;
    switch (event->key())
    {
    case Qt::Key_Space:
        if (row >= 0)
            toggleRow(row);
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (row >= 0)
            activateRow(row, viewport()->mapToGlobal(visualRect(currentIndex()).center()));
        return;
    case Qt::Key_Right:
        if (isFolder && !isFolderOpen(treeRow(row).index))
        {
            toggleFolderOpen(treeRow(row).index);
            return;
        }
        break;
    case Qt::Key_Left:
        if (isFolder && isFolderOpen(treeRow(row).index))
        {
            toggleFolderOpen(treeRow(row).index);
            return;
        }
        if (isRowValid(row) && (treeRow(row).depth > 0))
        {
            // to the folder that holds this row
            const int depth = treeRow(row).depth;
            for (int above = row - 1; above >= 0; --above)
            {
                if (treeRow(above).isFolder && (treeRow(above).depth == (depth - 1)))
                {
                    m_focusVisible = true;
                    setCurrentIndex(m_model->index(above));
                    viewport()->update();
                    return;
                }
            }
        }
        return;
    default:
        break;
    }

    m_focusVisible = true;
    QListView::keyPressEvent(event);
    viewport()->update();
}

void DetailsFileList::contextMenuEvent(QContextMenuEvent *event)
{
    if (event->reason() == QContextMenuEvent::Keyboard)
    {
        const QModelIndex index = currentIndex();
        if (index.isValid())
            showMenu(index.row(), viewport()->mapToGlobal(visualRect(index).center()));
        return;
    }

    const int row = headRowAt(viewport()->mapFrom(this, event->pos()));
    if (row >= 0)
        showMenu(row, event->globalPos());
}

void DetailsFileList::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QListView::focusInEvent(event);
    // The keyboard needs a row to start from: the first one that is in view. A mouse click picks its own row.
    if (m_focusVisible && !currentIndex().isValid() && !m_model->rows.isEmpty())
    {
        const QModelIndex firstVisible = indexAt(QPoint(1, 1));
        setCurrentIndex(firstVisible.isValid() ? firstVisible : m_model->index(0));
    }
    viewport()->update();
}

bool DetailsFileList::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::Leave)
    {
        setHoveredRow(-1);
    }
    else if (event->type() == QEvent::ToolTip)
    {
        const auto *helpEvent = static_cast<QHelpEvent *>(event);
        const int row = headRowAt(helpEvent->pos());
        QString tip;
        if (row >= 0)
        {
            const RowParts parts = rowParts(row);
            if (parts.more.contains(helpEvent->pos()))
                tip = tr("More");
            else if (parts.badge.contains(helpEvent->pos()))
                tip = MinimalUtils::priorityBadgeToolTip(rowBadge(row));
            else if (parts.chevron.contains(helpEvent->pos()))
                tip = isFolderOpen(treeRow(row).index) ? tr("Hide what is in this folder") : tr("Show what is in this folder");
        }
        if (tip.isEmpty())
            QToolTip::hideText();
        else
            QToolTip::showText(helpEvent->globalPos(), tip, viewport());
        return true;
    }
    return QListView::viewportEvent(event);
}

bool DetailsFileList::isPickMode() const
{
    return m_pickMode;
}

bool DetailsFileList::isRowValid(const int row) const
{
    return (row >= 0) && (row < m_model->rows.size());
}

FileTreeRow DetailsFileList::treeRow(const int row) const
{
    return m_model->rows.value(row);
}

int DetailsFileList::rowWidth() const
{
    return viewport()->width();
}

int DetailsFileList::nameWidth(const int row) const
{
    const FileTreeRow item = treeRow(row);
    // the room of the "More" button stays free, so that the text does not move when it shows
    int trailing = 0;
    if (item.isFolder)
        trailing = CHEVRON_BOX + (m_pickMode ? 0 : (MORE_CHEVRON_GAP + MORE_SIZE)) + COLUMN_GAP;
    else if (!m_pickMode)
        trailing = MORE_SIZE + COLUMN_GAP;
    return std::max((rowWidth() - (item.depth * INDENT) - TEXT_LEFT - trailing - ROW_PADDING), 40);
}

int DetailsFileList::nameLines(const int row) const
{
    const FileTreeRow item = treeRow(row);
    const qreal width = item.isFolder ? m_model->folderNameWidths.value(item.index) : m_model->fileNameWidths.value(item.index);
    return (width > nameWidth(row)) ? NAME_MAX_LINES : 1;
}

bool DetailsFileList::hasBar(const int row) const
{
    if (m_pickMode || !isRowValid(row))
        return false;

    // A bar says something only while the file or folder is partly there and wanted.
    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
    {
        const FolderSummary summary = folderSummary(item.index);
        return (summary.tickedCount > 0) && (summary.progress > 0) && !summary.isDone;
    }
    const qreal progress = m_model->progress.value(item.index);
    return !isSkipped(item.index) && (progress > 0) && (progress < 0.999);
}

int DetailsFileList::headHeight(const int row) const
{
    return (2 * ROW_PADDING) + (nameLines(row) * NAME_LINE_HEIGHT) + NOTE_LINE_HEIGHT + (hasBar(row) ? (BAR_GAP + BAR_HEIGHT) : 0);
}

int DetailsFileList::rowHeight(const int row) const
{
    return headHeight(row) + ROW_GAP;
}

DetailsFileList::RowParts DetailsFileList::rowParts(const int row) const
{
    return rowParts(row, visualRect(m_model->index(row)));
}

DetailsFileList::RowParts DetailsFileList::rowParts(const int row, const QRect &rowRect) const
{
    RowParts parts;
    if (!isRowValid(row))
        return parts;

    const FileTreeRow item = treeRow(row);
    const int indent = item.depth * INDENT;
    const int head = headHeight(row);
    parts.head = QRectF((rowRect.left() + indent), rowRect.top(), std::max(0, (rowRect.width() - indent)), head);

    const qreal left = parts.head.left();
    const qreal top = parts.head.top();
    parts.box = QRectF((left + ROW_PADDING), (top + ((head - CHECK_SIZE) / 2.0)), CHECK_SIZE, CHECK_SIZE);
    parts.tile = QRectF((parts.box.right() + COLUMN_GAP), (top + ((head - TILE_SIZE) / 2.0)), TILE_SIZE, TILE_SIZE);

    const qreal textLeft = left + TEXT_LEFT;
    const int textWidth = nameWidth(row);
    parts.name = QRectF(textLeft, (top + ROW_PADDING), textWidth, (nameLines(row) * NAME_LINE_HEIGHT));

    const qreal noteTop = parts.name.bottom();
    qreal noteLeft = textLeft;
    const PriorityBadge badge = rowBadge(row);
    if (badge != PriorityBadge::None)
    {
        const int badgeWidth = MinimalTheme::textWidth(badgeFont(), MinimalUtils::priorityBadgeText(badge)) + (2 * BADGE_PADDING);
        parts.badge = QRectF(textLeft, (noteTop + ((NOTE_LINE_HEIGHT - BADGE_HEIGHT) / 2.0)), badgeWidth, BADGE_HEIGHT);
        noteLeft = parts.badge.right() + BADGE_GAP;
    }
    parts.note = QRectF(noteLeft, noteTop, std::max<qreal>(0, ((textLeft + textWidth) - noteLeft)), NOTE_LINE_HEIGHT);
    if (hasBar(row))
        parts.bar = QRectF(textLeft, (noteTop + NOTE_LINE_HEIGHT + BAR_GAP), textWidth, BAR_HEIGHT);

    const qreal right = parts.head.right();
    if (item.isFolder)
        parts.chevron = QRectF((right - ROW_PADDING - CHEVRON_BOX), (top + ((head - CHEVRON_BOX) / 2.0)), CHEVRON_BOX, CHEVRON_BOX);
    if (!m_pickMode)
    {
        const qreal moreRight = item.isFolder ? (parts.chevron.left() - MORE_CHEVRON_GAP) : (right - ROW_PADDING);
        parts.more = QRectF((moreRight - MORE_SIZE), (top + ((head - MORE_SIZE) / 2.0)), MORE_SIZE, MORE_SIZE);
    }
    return parts;
}

int DetailsFileList::headRowAt(const QPoint &pos) const
{
    const QModelIndex index = indexAt(pos);
    if (!index.isValid())
        return -1;

    const int row = index.row();
    const RowParts parts = rowParts(row, visualRect(index));
    // the indent belongs to the folders above
    return parts.head.contains(pos) ? row : -1;
}

bool DetailsFileList::isOnBox(const int row, const QPoint &pos) const
{
    // the checkbox reacts a little outside its square too
    const RowParts parts = rowParts(row);
    return (pos.x() >= parts.head.left()) && (pos.x() < (parts.box.right() + (COLUMN_GAP / 2.0)));
}

bool DetailsFileList::isOnMore(const int row, const QPoint &pos) const
{
    const RowParts parts = rowParts(row);
    // a little more than the circle, so that the button is easy to hit
    return !parts.more.isEmpty() && parts.more.adjusted(-4, -4, 4, 4).contains(pos);
}

bool DetailsFileList::isFolderOpen(const int folder) const
{
    if ((folder <= 0) || (folder >= m_model->tree.folders.size()))
        return false;

    return memory().openState.value(m_model->tree.folders.at(folder).path, MinimalUtils::startsOpen(m_model->tree, folder));
}

FolderSummary DetailsFileList::folderSummary(const int folder) const
{
    return m_model->folderSummaries.value(folder);
}

PriorityBadge DetailsFileList::rowBadge(const int row) const
{
    if (m_pickMode || !isRowValid(row))
        return PriorityBadge::None;

    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
        return m_model->folderBadges.value(item.index, PriorityBadge::None);

    switch (m_model->simplePriorities.value(item.index, FilePriority::Normal))
    {
    case FilePriority::High:
        return PriorityBadge::High;
    case FilePriority::First:
        return PriorityBadge::First;
    case FilePriority::Skipped:
    case FilePriority::Normal:
        break;
    }
    return PriorityBadge::None;
}

QString DetailsFileList::rowName(const int row) const
{
    const FileTreeRow item = treeRow(row);
    return item.isFolder ? m_model->tree.folders.value(item.index).name : m_model->tree.fileNames.value(item.index);
}

QString DetailsFileList::rowNote(const int row, bool *isDone) const
{
    *isDone = false;
    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
    {
        const FolderSummary summary = folderSummary(item.index);
        const QString line = MinimalUtils::folderLine(summary);
        if (m_pickMode)
            return line;
        *isDone = summary.isDone;
        return line + u" · "_s + MinimalUtils::folderStatus(summary);
    }

    const int file = item.index;
    const qint64 size = m_model->sizes.value(file);
    if (m_pickMode)
        return MinimalUtils::formatSize(size);
    const bool skipped = isSkipped(file);
    *isDone = !skipped && isComplete(file);
    return MinimalUtils::fileLine(size, m_model->progress.value(file), skipped, m_model->speeds.value(file), m_showSpeed);
}

bool DetailsFileList::isSkipped(const int file) const
{
    return m_model->priorities.value(file, DownloadPriority::Normal) == DownloadPriority::Ignored;
}

bool DetailsFileList::isComplete(const int file) const
{
    return m_model->progress.value(file) >= 1;
}

QString DetailsFileList::filePath(const int file) const
{
    if ((file < 0) || (file >= fileCount()))
        return {};
    if (!m_torrent)
        return u"D:\\Downloads\\"_s + QString(m_model->paths.at(file)).replace(u'/', u'\\');
    return (m_torrent->actualStorageLocation() / m_torrent->actualFilePath(file)).toString();
}

QString DetailsFileList::folderPath(const int folder) const
{
    if ((folder <= 0) || (folder >= m_model->tree.folders.size()))
        return {};
    if (!m_torrent)
        return u"D:\\Downloads\\"_s + QString(m_model->tree.folders.at(folder).path).replace(u'/', u'\\');

    // The folder on the disk: go up from a file in it. This keeps the folder that all files share.
    const QList<int> files = m_model->folderFiles.value(folder);
    if (files.isEmpty())
        return {};
    const int file = files.first();
    Path path = m_torrent->actualStorageLocation() / m_torrent->actualFilePath(file);
    const int levels = m_model->tree.folders.at(m_model->tree.fileFolder.value(file)).depth - m_model->tree.folders.at(folder).depth + 1;
    for (int i = 0; i < levels; ++i)
        path = path.parentPath();
    return path.toString();
}

QList<qint64> DetailsFileList::history(const int file) const
{
    if (!m_torrent)
        return m_model->sampleHistory.value(file);
    if (m_speedHistory && (m_speedHistory->watchedTorrent() == m_torrent->id()))
        return m_speedHistory->fileHistory(file);
    return {};
}

DetailsFileList::Memory &DetailsFileList::memory()
{
    return m_torrent ? m_memories[m_torrent->id()] : m_sampleMemory;
}

const DetailsFileList::Memory &DetailsFileList::memory() const
{
    static const Memory empty;
    if (!m_torrent)
        return m_sampleMemory;
    const auto found = m_memories.constFind(m_torrent->id());
    return (found != m_memories.cend()) ? *found : empty;
}

void DetailsFileList::rebuildRows()
{
    // keep the keyboard on the same file or folder
    const FileTreeRow current = currentIndex().isValid() ? treeRow(currentIndex().row()) : FileTreeRow {false, -1, 0};
    const QList<FileTreeRow> rows = MinimalUtils::treeRows(m_model->tree, std::as_const(*this).memory().openState);

    m_hoveredRow = -1;
    m_moreHovered = false;
    m_model->setRows(rows);
    if (current.index >= 0)
    {
        for (int row = 0; row < rows.size(); ++row)
        {
            if ((rows.at(row).isFolder == current.isFolder) && (rows.at(row).index == current.index))
            {
                setCurrentIndex(m_model->index(row));
                break;
            }
        }
    }
    relayout();
}

void DetailsFileList::updateSummaries()
{
    QList<FilePriority> priorities;
    priorities.reserve(m_model->priorities.size());
    for (const DownloadPriority priority : asConst(m_model->priorities))
        priorities.append(toFilePriority(priority));
    m_model->simplePriorities = priorities;

    const qsizetype folderCount = m_model->tree.folders.size();
    m_model->folderSummaries.resize(folderCount);
    m_model->folderBadges.resize(folderCount);
    // The pick mode has no progress.
    const QList<qreal> progress = m_pickMode ? QList<qreal>() : m_model->progress;
    for (qsizetype folder = 0; folder < folderCount; ++folder)
    {
        const QList<int> &files = m_model->folderFiles.at(folder);
        m_model->folderSummaries[folder] = MinimalUtils::summarizeFolder(files, m_model->sizes, priorities, progress);
        m_model->folderBadges[folder] = MinimalUtils::commonPriority(files, priorities);
    }
}

void DetailsFileList::applyPriorities(const QList<DownloadPriority> &priorities)
{
    if (priorities.size() != fileCount())
        return;

    if (m_torrent)
    {
        if (priorities == m_torrent->filePriorities())
            return;
        m_torrent->prioritizeFiles(priorities);
    }

    QList<bool> barsBefore;
    barsBefore.reserve(m_model->rows.size());
    for (int row = 0; row < m_model->rows.size(); ++row)
        barsBefore.append(hasBar(row));

    m_model->priorities = priorities;
    updateSummaries();
    updateMenuGraph();

    bool barsChanged = false;
    for (int row = 0; row < barsBefore.size(); ++row)
        barsChanged = barsChanged || (barsBefore.at(row) != hasBar(row));
    if (barsChanged)
        relayout();
    else
        viewport()->update();
    emit selectionChanged();
}

QList<DownloadPriority> DetailsFileList::withTicks(const QList<int> &files, const bool ticked)
{
    QList<bool> wanted = wantedFiles();
    for (const int file : files)
    {
        if ((file >= 0) && (file < wanted.size()))
            wanted[file] = ticked;
    }
    return applyTicks(m_model->priorities, wanted, memory().priorityBeforeSkip);
}

void DetailsFileList::setWanted(const QList<bool> &wanted)
{
    if (wanted.size() != fileCount())
        return;
    applyPriorities(applyTicks(m_model->priorities, wanted, memory().priorityBeforeSkip));
}

void DetailsFileList::applyUndo(const BitTorrent::TorrentID &torrentId, const QList<bool> &wanted)
{
    const bool isShown = m_torrent ? (m_torrent->id() == torrentId) : !torrentId.isValid();
    if (isShown && !m_pickMode)
    {
        setWanted(wanted);
        return;
    }

    // The list shows another torrent now. The undo still goes to the torrent it was made for.
    const BitTorrent::Session *session = BitTorrent::Session::instance();
    BitTorrent::Torrent *torrent = (session && torrentId.isValid()) ? session->getTorrent(torrentId) : nullptr;
    if (!torrent || !torrent->hasMetadata() || (torrent->filesCount() != wanted.size()))
        return;
    torrent->prioritizeFiles(applyTicks(torrent->filePriorities(), wanted, m_memories[torrentId].priorityBeforeSkip));
}

void DetailsFileList::requestUndoToast(const QString &title, const QList<bool> &before)
{
    const BitTorrent::TorrentID torrentId = m_torrent ? m_torrent->id() : BitTorrent::TorrentID();
    const QPointer<DetailsFileList> list {this};
    emit undoToastRequested(title, [list, torrentId, before]
    {
        if (list)
            list->applyUndo(torrentId, before);
    });
}

void DetailsFileList::toggleRow(const int row)
{
    if (!isRowValid(row))
        return;

    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
    {
        // a mixed folder becomes all ticked
        const bool tick = (folderSummary(item.index).tick != TickState::On);
        applyPriorities(withTicks(m_model->folderFiles.value(item.index), tick));
    }
    else
    {
        applyPriorities(withTicks({item.index}, isSkipped(item.index)));
    }
}

void DetailsFileList::toggleFolderOpen(const int folder)
{
    if ((folder <= 0) || (folder >= m_model->tree.folders.size()))
        return;

    memory().openState.insert(m_model->tree.folders.at(folder).path, !isFolderOpen(folder));
    rebuildRows();
}

void DetailsFileList::setFilePriority(const int file, const DownloadPriority priority)
{
    if ((file < 0) || (file >= fileCount()))
        return;

    // choosing a priority also ticks the file
    QList<DownloadPriority> priorities = m_model->priorities;
    priorities[file] = priority;
    applyPriorities(priorities);
}

void DetailsFileList::setFolderPriority(const int folder, const DownloadPriority priority)
{
    QList<DownloadPriority> priorities = m_model->priorities;
    int count = 0;
    // only the ticked files get the priority; the others stay skipped
    for (const int file : asConst(m_model->folderFiles.value(folder)))
    {
        if (priorities.value(file, DownloadPriority::Ignored) == DownloadPriority::Ignored)
            continue;
        priorities[file] = priority;
        ++count;
    }
    if (count == 0)
        return;

    applyPriorities(priorities);
    emit toastRequested(MinimalUtils::folderPriorityToastTitle(toFilePriority(priority), count), {});
}

void DetailsFileList::openFolderOf(const int file)
{
    if ((file < 0) || (file >= fileCount()))
        return;

    const QString path = filePath(file);
    if (m_torrent)
        Utils::Gui::openFolderSelect(Path(path));
    emit toastRequested(tr("Folder opened, file selected"), path);
}

void DetailsFileList::showFolder(const int folder)
{
    const QString path = folderPath(folder);
    if (path.isEmpty())
        return;

    if (m_torrent)
        Utils::Gui::openFolderSelect(Path(path));
    emit toastRequested(tr("Folder opened"), path);
}

void DetailsFileList::openFile(const int file)
{
    if ((file < 0) || (file >= fileCount()) || !isComplete(file))
        return;

    if (m_torrent)
        Utils::Gui::openPath(Path(filePath(file)));
    emit toastRequested(tr("File opened"), m_model->tree.fileNames.value(file));
}

void DetailsFileList::activateRow(const int row, const QPoint &globalPos)
{
    if (!isRowValid(row))
        return;

    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
        toggleFolderOpen(item.index);
    else if (m_pickMode)
        toggleRow(row);
    else
        showMenu(row, globalPos);
}

void DetailsFileList::showMenu(const int row, const QPoint &globalPos, const bool alignEnd)
{
    if (m_pickMode || !isRowValid(row))
        return;

    const FileTreeRow item = treeRow(row);
    if (item.isFolder)
        showFolderMenu(item.index, globalPos, alignEnd);
    else
        showFileMenu(item.index, globalPos, alignEnd);
}

void DetailsFileList::showFileMenu(const int file, const QPoint &globalPos, const bool alignEnd)
{
    // The file list can change while the menu is open. The actions then do nothing.
    const BitTorrent::Torrent *torrent = m_torrent;
    const QString path = m_model->paths.value(file);
    const auto isStillValid = [this, torrent, path, file]
    {
        return (torrent == m_torrent) && !m_pickMode && (m_model->paths.value(file) == path);
    };

    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setAccessibleName(m_model->tree.fileNames.value(file));
    menu->addHeader(filePath(file));

    const bool isWanted = !isSkipped(file);
    const bool complete = isComplete(file);
    // While the torrent downloads, the menu shows the speed of this file in the last minute.
    if (m_showSpeed && isWanted && !complete)
    {
        auto *graphBox = new QWidget;
        auto *caption = new ThemedLabel(tr("Download speed, last minute"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, graphBox);
        auto *graph = new Sparkline(graphBox);
        graph->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        graph->setFixedHeight(28);
        graph->setMinimumWidth(200);
        graph->setAccessibleName(tr("Download speed of this file, last minute"));
        graph->setValues(history(file));
        auto *graphLayout = new QVBoxLayout(graphBox);
        graphLayout->setContentsMargins(12, 2, 14, 6);
        graphLayout->setSpacing(4);
        graphLayout->addWidget(caption);
        graphLayout->addWidget(graph);
        menu->addWidget(graphBox);
        m_menuGraph = graph;
        m_menuGraphFile = file;
    }
    menu->addSeparator();

    const DownloadPriority current = simplePriority(m_model->priorities.value(file, DownloadPriority::Normal));
    for (const DownloadPriority priority : MENU_PRIORITIES)
    {
        QAction *action = menu->addAction(MinimalUtils::priorityMenuText(toFilePriority(priority)));
        action->setCheckable(true);
        action->setChecked(isWanted && (current == priority));
        connect(action, &QAction::triggered, this, [this, isStillValid, file, priority]
        {
            if (isStillValid())
                setFilePriority(file, priority);
        });
    }
    menu->addSeparator();

    const QAction *skipAction = isWanted ? menu->addItem(tr("Skip this file"), MinimalTheme::Icon::Minus)
            : menu->addItem(tr("Download this file"), MinimalTheme::Icon::Download);
    connect(skipAction, &QAction::triggered, this, [this, isStillValid, file, isWanted]
    {
        if (isStillValid())
            applyPriorities(withTicks({file}, !isWanted));
    });

    QAction *openFileAction = menu->addItem((complete ? tr("Open file") : tr("Open file (when done)")), MinimalTheme::Icon::File);
    openFileAction->setEnabled(complete);
    connect(openFileAction, &QAction::triggered, this, [this, isStillValid, file]
    {
        if (isStillValid())
            openFile(file);
    });

    const QAction *showAction = menu->addItem(tr("Show in folder"), MinimalTheme::Icon::Folder);
    connect(showAction, &QAction::triggered, this, [this, isStillValid, file]
    {
        if (isStillValid())
            openFolderOf(file);
    });

    QPoint pos = globalPos;
    if (alignEnd)
        pos.rx() -= menu->sizeHint().width();
    menu->popup(pos);
}

void DetailsFileList::showFolderMenu(const int folder, const QPoint &globalPos, const bool alignEnd)
{
    if ((folder <= 0) || (folder >= m_model->tree.folders.size()))
        return;

    const BitTorrent::Torrent *torrent = m_torrent;
    const QString path = m_model->tree.folders.at(folder).path;
    const auto isStillValid = [this, torrent, path, folder]
    {
        return (torrent == m_torrent) && !m_pickMode && (m_model->tree.folders.value(folder).path == path);
    };

    const FolderSummary summary = folderSummary(folder);
    const QString name = m_model->tree.folders.at(folder).name;

    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setAccessibleName(name);
    menu->addHeader((u"<b>"_s + name.toHtmlEscaped() + u"</b> · "_s + MinimalUtils::fileCountText(summary.fileCount)), true);
    menu->addSeparator();
    menu->addLabel(MinimalUtils::folderPriorityNote(summary.tickedCount, summary.fileCount));

    // The priorities apply to the ticked files in the folder. The check is on the priority they share.
    if (summary.tickedCount > 0)
    {
        const PriorityBadge common = m_model->folderBadges.value(folder, PriorityBadge::None);
        for (const DownloadPriority priority : MENU_PRIORITIES)
        {
            bool isCurrent = false;
            switch (priority)
            {
            case DownloadPriority::High:
                isCurrent = (common == PriorityBadge::High);
                break;
            case DownloadPriority::Maximum:
                isCurrent = (common == PriorityBadge::First);
                break;
            default:
                isCurrent = (common == PriorityBadge::None);
                break;
            }

            QAction *action = menu->addAction(MinimalUtils::priorityMenuText(toFilePriority(priority)));
            action->setCheckable(true);
            action->setChecked(isCurrent);
            connect(action, &QAction::triggered, this, [this, isStillValid, folder, priority]
            {
                if (isStillValid())
                    setFolderPriority(folder, priority);
            });
        }
    }
    menu->addSeparator();

    const bool allTicked = (summary.tick == TickState::On);
    const QAction *skipAction = allTicked ? menu->addItem(tr("Skip this folder"), MinimalTheme::Icon::Minus)
            : menu->addItem(tr("Download all in this folder"), MinimalTheme::Icon::Download);
    connect(skipAction, &QAction::triggered, this, [this, isStillValid, folder, allTicked]
    {
        if (isStillValid())
            applyPriorities(withTicks(m_model->folderFiles.value(folder), !allTicked));
    });

    const QAction *showAction = menu->addItem(tr("Show in folder"), MinimalTheme::Icon::Folder);
    connect(showAction, &QAction::triggered, this, [this, isStillValid, folder]
    {
        if (isStillValid())
            showFolder(folder);
    });

    QPoint pos = globalPos;
    if (alignEnd)
        pos.rx() -= menu->sizeHint().width();
    menu->popup(pos);
}

void DetailsFileList::updateMenuGraph()
{
    if (!m_menuGraph)
        return;
    if ((m_menuGraphFile >= 0) && (m_menuGraphFile < fileCount()))
        m_menuGraph->setValues(history(m_menuGraphFile));
}

void DetailsFileList::relayout()
{
    doItemsLayout();
    viewport()->update();
}

void DetailsFileList::setHoveredRow(const int row)
{
    if (row == m_hoveredRow)
        return;

    m_hoveredRow = row;
    if (row < 0)
        m_moreHovered = false;
    viewport()->update();
}
