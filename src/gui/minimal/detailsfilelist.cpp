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

#include <QAbstractListModel>
#include <QActionGroup>
#include <QApplication>
#include <QBoxLayout>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyledItemDelegate>

#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/path.h"
#include "gui/utils.h"
#include "detailstext.h"
#include "minimaltheme.h"
#include "minimalutils.h"
#include "sparkline.h"
#include "speedhistory.h"
#include "torrentsummary.h"
#include "widgets/minimalmenu.h"
#include "widgets/pillbutton.h"
#include "widgets/segmentedcontrol.h"
#include "widgets/themedlabel.h"
#include "widgets/thinprogressbar.h"

using BitTorrent::DownloadPriority;

namespace
{
    const int ROW_PADDING = 8;
    const int ROW_GAP = 2;
    const int ROW_RADIUS = 10;
    const int CHECK_SIZE = 16;
    const int COLUMN_GAP = 10;
    // the small picture of the kind of file
    const int TILE_SIZE = 28;
    const int TILE_RADIUS = 8;
    const int TILE_ICON_SIZE = 15;
    // the "More" button at the end of a row, shown while the row is hovered or has the keyboard focus
    const int MORE_SIZE = 28;
    const int NAME_LINE_HEIGHT = 20;
    const int NOTE_LINE_HEIGHT = 16;
    const int NAME_MAX_LINES = 2;
    // the thin bar under the line of a file that is partly downloaded
    const int BAR_GAP = 5;
    const int BAR_HEIGHT = 3;
    const int MINIMUM_HEIGHT = 72;
    // where the name starts, and where the open row lines up its content
    const int TEXT_LEFT = ROW_PADDING + CHECK_SIZE + COLUMN_GAP + TILE_SIZE + COLUMN_GAP;

    QFont nameFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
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
}

class DetailsFileModel final : public QAbstractListModel
{
public:
    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(names.size());
    }

    QVariant data(const QModelIndex &index, const int role) const override
    {
        if (!index.isValid() || (index.row() >= names.size()))
            return {};

        switch (role)
        {
        case Qt::DisplayRole:
        case Qt::AccessibleTextRole:
            return names.at(index.row());
        case Qt::CheckStateRole:
            return (priorities.value(index.row(), DownloadPriority::Normal) == DownloadPriority::Ignored) ? Qt::Unchecked : Qt::Checked;
        default:
            return {};
        }
    }

    void reset(const QStringList &newNames, const QList<qint64> &newSizes)
    {
        beginResetModel();
        names = newNames;
        sizes = newSizes;
        nameWidths.clear();
        nameWidths.reserve(names.size());
        kinds.clear();
        kinds.reserve(names.size());
        const QFontMetricsF metrics {nameFont()};
        for (const QString &name : asConst(names))
        {
            nameWidths.append(metrics.horizontalAdvance(name));
            kinds.append(MinimalUtils::fileKind(name));
        }
        progress.clear();
        priorities.clear();
        speeds.clear();
        sampleHistory.clear();
        endResetModel();
    }

    QStringList names;
    QList<qint64> sizes;
    QList<qreal> nameWidths;
    QList<MinimalUtils::FileKind> kinds;
    QList<qreal> progress;
    QList<DownloadPriority> priorities;
    QList<qint64> speeds;
    QList<QList<qint64>> sampleHistory;
};

// What an open row shows under its name.
class DetailsFilePanel final : public QWidget
{
public:
    explicit DetailsFilePanel(QWidget *parent)
        : QWidget(parent)
        , speedGraph {new Sparkline(this)}
        , pathLabel {new DetailsWrapLabel(MinimalTheme::FontRole::Mono, MinimalTheme::MutedForeground, this)}
        , priorityControl {new SegmentedControl(SegmentedControl::Variant::Segments, this)}
        , openFolderButton {new PillButton(DetailsFileList::tr("Open folder"), PillButton::Variant::Outline, this)}
        , openFileButton {new PillButton(DetailsFileList::tr("Open file"), PillButton::Variant::Outline, this)}
    {
        speedGraph->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        speedGraph->setFixedHeight(28);
        speedGraph->setAccessibleName(DetailsFileList::tr("Download speed of this file, last minute"));
        speedGraph->setToolTip(DetailsFileList::tr("Download speed, last minute"));
        speedGraph->hide();
        pathLabel->setMaxLines(3);

        auto *priorityLabel = new ThemedLabel(DetailsFileList::tr("Priority"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
        priorityControl->setSize(SegmentedControl::Size::Small);
        priorityControl->setAccessibleName(DetailsFileList::tr("Priority"));
        priorityControl->addOption(static_cast<int>(DownloadPriority::Normal), DetailsFileList::tr("Normal"));
        priorityControl->addOption(static_cast<int>(DownloadPriority::High), DetailsFileList::tr("High"));
        priorityControl->addOption(static_cast<int>(DownloadPriority::Maximum), DetailsFileList::tr("First"));

        openFolderButton->setSize(PillButton::Size::Small);
        openFolderButton->setLeadingIcon(MinimalTheme::Icon::Folder);
        openFolderButton->setToolTip(DetailsFileList::tr("Opens the folder with this file selected"));
        openFileButton->setSize(PillButton::Size::Small);
        openFileButton->setLeadingIcon(MinimalTheme::Icon::OpenExternal);

        auto *priorityLayout = new QHBoxLayout;
        priorityLayout->setContentsMargins(0, 0, 0, 0);
        priorityLayout->setSpacing(8);
        priorityLayout->addWidget(priorityLabel);
        priorityLayout->addWidget(priorityControl);
        priorityLayout->addStretch();

        auto *buttonLayout = new QHBoxLayout;
        buttonLayout->setContentsMargins(0, 0, 0, 0);
        buttonLayout->setSpacing(8);
        buttonLayout->addWidget(openFolderButton);
        buttonLayout->addWidget(openFileButton);
        buttonLayout->addStretch();

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(TEXT_LEFT, 2, ROW_PADDING, 12);
        layout->setSpacing(10);
        layout->addWidget(speedGraph);
        layout->addWidget(pathLabel);
        layout->addLayout(priorityLayout);
        layout->addLayout(buttonLayout);
    }

    Sparkline *speedGraph = nullptr;
    DetailsWrapLabel *pathLabel = nullptr;
    SegmentedControl *priorityControl = nullptr;
    PillButton *openFolderButton = nullptr;
    PillButton *openFileButton = nullptr;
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
        const DetailsFileModel *model = m_view->m_model;
        if ((row < 0) || (row >= model->names.size()))
            return;

        const QRectF rowRect = QRectF(option.rect).adjusted(0, 0, 0, -ROW_GAP);
        const int headHeight = m_view->headHeight(row);
        const QRectF headRect {rowRect.left(), rowRect.top(), rowRect.width(), static_cast<qreal>(headHeight)};
        const bool isSkipped = m_view->isSkipped(row);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);

        painter->setPen(Qt::NoPen);
        if (row == m_view->m_expandedRow)
        {
            painter->setBrush(MinimalTheme::color(MinimalTheme::Accent));
            painter->drawRoundedRect(rowRect, ROW_RADIUS, ROW_RADIUS);
        }
        else if (row == m_view->m_hoveredRow)
        {
            painter->setBrush(MinimalTheme::color(MinimalTheme::Accent, 0.6));
            painter->drawRoundedRect(headRect, ROW_RADIUS, ROW_RADIUS);
        }

        // the checkbox: ticked means "download this file"
        const QRectF box {(headRect.left() + ROW_PADDING), (headRect.top() + ((headHeight - CHECK_SIZE) / 2.0)), CHECK_SIZE, CHECK_SIZE};
        if (isSkipped)
        {
            painter->setPen(QPen(MinimalTheme::color(MinimalTheme::Primary), 1));
            painter->setBrush(MinimalTheme::color(MinimalTheme::Background));
            painter->drawRoundedRect(box.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
        }
        else
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(MinimalTheme::color(MinimalTheme::Primary));
            painter->drawRoundedRect(box, 4, 4);
            MinimalTheme::paintIcon(painter, MinimalTheme::Icon::Check, box.adjusted(2, 2, -2, -2)
                    , MinimalTheme::color(MinimalTheme::PrimaryForeground), 2);
        }

        // the kind of file; faint when the file is skipped
        const TileLook look = tileLook(model->kinds.value(row, MinimalUtils::FileKind::Other));
        const QRectF tile {(box.right() + COLUMN_GAP), (headRect.top() + ((headHeight - TILE_SIZE) / 2.0)), TILE_SIZE, TILE_SIZE};
        painter->setOpacity(isSkipped ? 0.45 : 1);
        painter->setPen(Qt::NoPen);
        painter->setBrush(MinimalTheme::color(look.background));
        painter->drawRoundedRect(tile, TILE_RADIUS, TILE_RADIUS);
        const QRectF tileIcon {(tile.center().x() - (TILE_ICON_SIZE / 2.0)), (tile.center().y() - (TILE_ICON_SIZE / 2.0)), TILE_ICON_SIZE, TILE_ICON_SIZE};
        MinimalTheme::paintIcon(painter, look.icon, tileIcon, MinimalTheme::color(look.foreground), 1.4);
        painter->setOpacity(1);

        // the name, the line under it, and a thin bar while the file is partly there
        const qreal textLeft = headRect.left() + TEXT_LEFT;
        const int textWidth = m_view->nameWidth();
        const int nameHeight = m_view->nameLines(row) * NAME_LINE_HEIGHT;
        DetailsText::paintWrapped(painter, QRectF(textLeft, (headRect.top() + ROW_PADDING), textWidth, nameHeight)
                , model->names.at(row), nameFont()
                , MinimalTheme::color(isSkipped ? MinimalTheme::MutedForeground : MinimalTheme::Foreground), NAME_MAX_LINES);

        const QFont noteFont = MinimalTheme::font(MinimalTheme::FontRole::Small, true);
        const QString note = MinimalUtils::fileLine(model->sizes.value(row), model->progress.value(row), isSkipped
                , model->speeds.value(row), m_view->m_showSpeed);
        const qreal noteTop = headRect.top() + ROW_PADDING + nameHeight;
        painter->setFont(noteFont);
        painter->setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
        painter->drawText(QRectF(textLeft, noteTop, textWidth, NOTE_LINE_HEIGHT)
                , (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine)
                , QFontMetricsF(noteFont).elidedText(note, Qt::ElideRight, textWidth));

        if (m_view->hasBar(row))
        {
            const QRectF barRect {textLeft, (noteTop + NOTE_LINE_HEIGHT + BAR_GAP), static_cast<qreal>(textWidth), BAR_HEIGHT};
            paintThinProgressBar(painter, barRect, (std::clamp(model->progress.value(row), 0.0, 1.0) * 100), m_view->m_barTone);
        }

        // "More": only while the row is hovered or has the keyboard focus. A right click opens the same menu.
        const bool hasKeyboardFocus = m_view->m_focusVisible && m_view->hasFocus() && (m_view->currentIndex() == index);
        if ((row == m_view->m_hoveredRow) || hasKeyboardFocus)
        {
            const QRectF more = m_view->moreRect(headRect.toRect());
            if ((row == m_view->m_hoveredRow) && m_view->m_moreHovered)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(MinimalTheme::color(MinimalTheme::Accent));
                painter->drawEllipse(more);
            }
            MinimalTheme::paintIcon(painter, MinimalTheme::Icon::More, more.adjusted(6, 6, -6, -6), MinimalTheme::color(MinimalTheme::Foreground));
        }

        if (m_view->m_focusVisible && m_view->hasFocus() && (m_view->currentIndex() == index))
            MinimalTheme::paintFocusRing(painter, headRect, ROW_RADIUS);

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

    m_panel = new DetailsFilePanel(viewport());
    m_panel->hide();
    connect(m_panel->priorityControl, &SegmentedControl::valueChanged, this, [this](const QVariant &value)
    {
        setPriority(m_expandedRow, static_cast<DownloadPriority>(value.toInt()));
    });
    connect(m_panel->openFolderButton, &QAbstractButton::clicked, this, [this] { openFolder(m_expandedRow); });
    connect(m_panel->openFileButton, &QAbstractButton::clicked, this, [this] { openFile(m_expandedRow); });

    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, viewport(), qOverload<>(&QWidget::update));
}

DetailsFileList::~DetailsFileList() = default;

void DetailsFileList::setTorrent(BitTorrent::Torrent *torrent)
{
    if (torrent == m_torrent)
        return;

    m_torrent = torrent;
    reloadFiles();
}

void DetailsFileList::reloadFiles()
{
    QStringList names;
    QList<qint64> sizes;
    if (m_torrent && m_torrent->hasMetadata())
    {
        PathList paths = m_torrent->filePaths();
        // The name of a file is its path inside the torrent, without the folder that all files share.
        Path::stripRootFolder(paths);
        names.reserve(paths.size());
        sizes.reserve(paths.size());
        for (qsizetype i = 0; i < paths.size(); ++i)
        {
            names.append(paths.at(i).toString());
            sizes.append(m_torrent->fileSize(static_cast<int>(i)));
        }
    }

    m_expandedRow = -1;
    m_hoveredRow = -1;
    m_pressedRow = -1;
    m_priorityBeforeSkip.clear();
    m_model->reset(names, sizes);
    verticalScrollBar()->setValue(0);
    refresh();
    relayout();
}

void DetailsFileList::refresh()
{
    QList<bool> barsBefore;
    if (m_torrent && m_torrent->hasMetadata())
    {
        barsBefore.reserve(fileCount());
        for (int row = 0; row < fileCount(); ++row)
            barsBefore.append(hasBar(row));

        m_model->progress = m_torrent->filesProgress();
        m_model->priorities = m_torrent->filePriorities();
        const bool isWatched = m_speedHistory && (m_speedHistory->watchedTorrent() == m_torrent->id());
        m_model->speeds = isWatched ? m_speedHistory->fileSpeeds() : QList<qint64>();
        const MinimalUtils::SimpleState state = MinimalUtils::simpleState(m_torrent->state());
        m_showSpeed = (state == MinimalUtils::SimpleState::Downloading);
        m_barTone = barTone(state);
    }

    updatePanel();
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
}

int DetailsFileList::fileCount() const
{
    return static_cast<int>(m_model->names.size());
}

void DetailsFileList::setSampleFiles(const QList<SampleFile> &files, const bool showSpeed)
{
    m_torrent = nullptr;

    QStringList names;
    QList<qint64> sizes;
    for (const SampleFile &file : files)
    {
        names.append(file.name);
        sizes.append(file.size);
    }

    m_expandedRow = -1;
    m_hoveredRow = -1;
    m_priorityBeforeSkip.clear();
    m_model->reset(names, sizes);
    for (const SampleFile &file : files)
    {
        m_model->progress.append(file.progress);
        m_model->priorities.append(file.priority);
        m_model->speeds.append(file.history.isEmpty() ? 0 : file.history.constLast());
        m_model->sampleHistory.append(file.history);
    }
    m_showSpeed = showSpeed;
    updatePanel();
    relayout();
}

void DetailsFileList::setExpandedRow(const int row)
{
    const int newRow = ((row >= 0) && (row < fileCount())) ? row : -1;
    if (newRow == m_expandedRow)
        return;

    m_expandedRow = newRow;
    updatePanel();
    relayout();
    if (m_expandedRow >= 0)
        scrollTo(m_model->index(m_expandedRow), QAbstractItemView::EnsureVisible);
    placePanel();
}

int DetailsFileList::expandedRow() const
{
    return m_expandedRow;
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
    }
    placePanel();
}

void DetailsFileList::scrollContentsBy(const int dx, const int dy)
{
    QListView::scrollContentsBy(dx, dy);
    placePanel();
}

void DetailsFileList::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    placePanel();
}

void DetailsFileList::mousePressEvent(QMouseEvent *event)
{
    m_pressedRow = -1;
    if (event->button() == Qt::LeftButton)
    {
        const QModelIndex index = indexAt(event->position().toPoint());
        if (index.isValid() && ((event->position().y() - visualRect(index).top()) < headHeight(index.row())))
            m_pressedRow = index.row();
    }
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
    const QModelIndex index = indexAt(pos);
    if (!index.isValid() || (index.row() != pressedRow))
        return;

    const QRect rowRect = visualRect(index);
    if ((pos.y() - rowRect.top()) >= headHeight(pressedRow))
        return;

    // the checkbox reacts a little outside its square too
    if ((pos.x() - rowRect.left()) < (ROW_PADDING + CHECK_SIZE + (COLUMN_GAP / 2)))
    {
        toggleSkipped(pressedRow);
    }
    else if (isOnMore(pressedRow, pos))
    {
        const QRect headRect {rowRect.left(), rowRect.top(), rowRect.width(), headHeight(pressedRow)};
        const QRect more = moreRect(headRect);
        // the menu opens under the button and ends at its right edge
        const QPoint corner = viewport()->mapToGlobal(QPoint((more.right() + 1), (more.bottom() + 4)));
        showMenu(pressedRow, corner, true);
    }
    else
    {
        setExpandedRow((pressedRow == m_expandedRow) ? -1 : pressedRow);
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
    const QModelIndex index = indexAt(pos);
    const bool isOnHead = index.isValid() && ((pos.y() - visualRect(index).top()) < headHeight(index.row()));
    setHoveredRow(isOnHead ? index.row() : -1);
    const bool moreHovered = isOnHead && isOnMore(index.row(), pos);
    if (moreHovered != m_moreHovered)
    {
        m_moreHovered = moreHovered;
        viewport()->setToolTip(moreHovered ? tr("More") : QString());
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
    switch (event->key())
    {
    case Qt::Key_Space:
        if (row >= 0)
            toggleSkipped(row);
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (row >= 0)
            setExpandedRow((row == m_expandedRow) ? -1 : row);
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

    const QPoint pos = viewport()->mapFrom(this, event->pos());
    const QModelIndex index = indexAt(pos);
    if (index.isValid() && ((pos.y() - visualRect(index).top()) < headHeight(index.row())))
        showMenu(index.row(), event->globalPos());
}

void DetailsFileList::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QListView::focusInEvent(event);
    // The keyboard needs a row to start from: the first one that is in view. A mouse click picks its own row.
    if (m_focusVisible && !currentIndex().isValid() && (fileCount() > 0))
    {
        const QModelIndex firstVisible = indexAt(QPoint(1, 1));
        setCurrentIndex(firstVisible.isValid() ? firstVisible : m_model->index(0));
    }
    viewport()->update();
}

bool DetailsFileList::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::Leave)
        setHoveredRow(-1);
    return QListView::viewportEvent(event);
}

int DetailsFileList::rowWidth() const
{
    return viewport()->width();
}

int DetailsFileList::nameWidth() const
{
    // the room of the "More" button stays free, so that the text does not move when it shows
    return std::max((rowWidth() - TEXT_LEFT - COLUMN_GAP - MORE_SIZE - ROW_PADDING), 40);
}

int DetailsFileList::nameLines(const int row) const
{
    return (m_model->nameWidths.value(row) > nameWidth()) ? NAME_MAX_LINES : 1;
}

bool DetailsFileList::hasBar(const int row) const
{
    // A bar says something only while the file is partly there and wanted.
    const qreal progress = m_model->progress.value(row);
    return !isSkipped(row) && (progress > 0) && (progress < 0.999);
}

int DetailsFileList::headHeight(const int row) const
{
    return (2 * ROW_PADDING) + (nameLines(row) * NAME_LINE_HEIGHT) + NOTE_LINE_HEIGHT + (hasBar(row) ? (BAR_GAP + BAR_HEIGHT) : 0);
}

QRect DetailsFileList::moreRect(const QRect &headRect) const
{
    return {(headRect.right() + 1 - ROW_PADDING - MORE_SIZE), (headRect.top() + ((headRect.height() - MORE_SIZE) / 2)), MORE_SIZE, MORE_SIZE};
}

bool DetailsFileList::isOnMore(const int row, const QPoint &pos) const
{
    if ((row < 0) || (row >= fileCount()))
        return false;

    const QRect rowRect = visualRect(m_model->index(row));
    const QRect headRect {rowRect.left(), rowRect.top(), rowRect.width(), headHeight(row)};
    // a little more than the circle, so that the button is easy to hit
    return moreRect(headRect).adjusted(-4, -4, 4, 4).contains(pos);
}

int DetailsFileList::panelHeight() const
{
    if (!m_panel)
        return 0;

    const int width = rowWidth();
    return m_panel->hasHeightForWidth() ? m_panel->heightForWidth(width) : m_panel->sizeHint().height();
}

int DetailsFileList::rowHeight(const int row) const
{
    return headHeight(row) + ((row == m_expandedRow) ? panelHeight() : 0) + ROW_GAP;
}

bool DetailsFileList::isSkipped(const int row) const
{
    return m_model->priorities.value(row, DownloadPriority::Normal) == DownloadPriority::Ignored;
}

bool DetailsFileList::isComplete(const int row) const
{
    return m_model->progress.value(row) >= 1;
}

QString DetailsFileList::fullPath(const int row) const
{
    if ((row < 0) || (row >= fileCount()))
        return {};
    if (!m_torrent)
        return u"D:\\Downloads\\"_s + m_model->names.at(row);
    return (m_torrent->actualStorageLocation() / m_torrent->actualFilePath(row)).toString();
}

QList<qint64> DetailsFileList::history(const int row) const
{
    if (!m_torrent)
        return m_model->sampleHistory.value(row);
    if (m_speedHistory && (m_speedHistory->watchedTorrent() == m_torrent->id()))
        return m_speedHistory->fileHistory(row);
    return {};
}

void DetailsFileList::toggleSkipped(const int row)
{
    if ((row < 0) || (row >= fileCount()))
        return;

    if (isSkipped(row))
    {
        setPriority(row, m_priorityBeforeSkip.value(row, DownloadPriority::Normal));
    }
    else
    {
        m_priorityBeforeSkip[row] = simplePriority(m_model->priorities.value(row, DownloadPriority::Normal));
        setPriority(row, DownloadPriority::Ignored);
    }
}

void DetailsFileList::setPriority(const int row, const DownloadPriority priority)
{
    if ((row < 0) || (row >= fileCount()))
        return;

    if (m_torrent)
    {
        QList<DownloadPriority> priorities = m_torrent->filePriorities();
        if ((row >= priorities.size()) || (priorities.at(row) == priority))
            return;

        priorities[row] = priority;
        m_torrent->prioritizeFiles(priorities);
        m_model->priorities = priorities;
    }
    else if (row < m_model->priorities.size())
    {
        m_model->priorities[row] = priority;
    }

    updatePanel();
    viewport()->update();
}

void DetailsFileList::openFolder(const int row)
{
    if ((row < 0) || (row >= fileCount()))
        return;

    const QString path = fullPath(row);
    if (m_torrent)
        Utils::Gui::openFolderSelect(Path(path));
    emit toastRequested(tr("Folder opened, file selected"), path);
}

void DetailsFileList::openFile(const int row)
{
    if ((row < 0) || (row >= fileCount()) || !isComplete(row))
        return;

    if (m_torrent)
        Utils::Gui::openPath(Path(fullPath(row)));
    emit toastRequested(tr("File opened"), m_model->names.at(row));
}

void DetailsFileList::showMenu(const int row, const QPoint &globalPos, const bool alignEnd)
{
    if ((row < 0) || (row >= fileCount()))
        return;

    // The file list can change while the menu is open. The actions then do nothing.
    const BitTorrent::Torrent *torrent = m_torrent;
    const QString name = m_model->names.at(row);
    const auto isStillValid = [this, torrent, name, row]
    {
        return (torrent == m_torrent) && (m_model->names.value(row) == name);
    };

    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    QAction *openFileAction = menu->addItem(tr("Open file"), MinimalTheme::Icon::OpenExternal);
    openFileAction->setEnabled(isComplete(row));
    connect(openFileAction, &QAction::triggered, this, [this, isStillValid, row]
    {
        if (isStillValid())
            openFile(row);
    });

    const QAction *openFolderAction = menu->addItem(tr("Open folder"), MinimalTheme::Icon::Folder, tr("With this file selected"));
    connect(openFolderAction, &QAction::triggered, this, [this, isStillValid, row]
    {
        if (isStillValid())
            openFolder(row);
    });

    const QAction *copyAction = menu->addItem(tr("Copy name"), MinimalTheme::Icon::Copy);
    connect(copyAction, &QAction::triggered, this, [this, name]
    {
        QApplication::clipboard()->setText(name);
        emit toastRequested(tr("Name copied"), name);
    });

    menu->addSeparator();
    const QActionGroup *group = menu->addRadioGroup(tr("Download")
            , {{static_cast<int>(DownloadPriority::Ignored), tr("Skip this file")}
                , {static_cast<int>(DownloadPriority::Normal), tr("Normal")}
                , {static_cast<int>(DownloadPriority::High), tr("High")}
                , {static_cast<int>(DownloadPriority::Maximum), tr("First")}}
            , static_cast<int>(simplePriority(m_model->priorities.value(row, DownloadPriority::Normal))));
    connect(group, &QActionGroup::triggered, this, [this, isStillValid, row](const QAction *action)
    {
        if (!isStillValid())
            return;

        const auto priority = static_cast<DownloadPriority>(action->data().toInt());
        if ((priority == DownloadPriority::Ignored) && !isSkipped(row))
            m_priorityBeforeSkip[row] = simplePriority(m_model->priorities.value(row, DownloadPriority::Normal));
        setPriority(row, priority);
    });

    QPoint pos = globalPos;
    if (alignEnd)
        pos.rx() -= menu->sizeHint().width();
    menu->popup(pos);
}

void DetailsFileList::relayout()
{
    doItemsLayout();
    placePanel();
    viewport()->update();
}

void DetailsFileList::placePanel()
{
    // the view lays itself out already while it is constructed
    if (!m_panel)
        return;

    if ((m_expandedRow < 0) || (m_expandedRow >= fileCount()))
    {
        m_panel->hide();
        return;
    }

    const QRect rowRect = visualRect(m_model->index(m_expandedRow));
    m_panel->setGeometry(rowRect.left(), (rowRect.top() + headHeight(m_expandedRow)), rowRect.width(), panelHeight());
    m_panel->show();
}

void DetailsFileList::updatePanel()
{
    const int row = m_expandedRow;
    if ((row < 0) || (row >= fileCount()))
        return;

    const int oldHeight = panelHeight();
    const bool skipped = isSkipped(row);
    const bool complete = isComplete(row);

    // The row shows the progress; the open row adds the speed of the last minute while the torrent downloads.
    const bool showsGraph = m_showSpeed && !skipped && !complete;
    if (showsGraph)
        m_panel->speedGraph->setValues(history(row));
    m_panel->speedGraph->setVisible(showsGraph);
    m_panel->pathLabel->setText(fullPath(row));
    {
        const QSignalBlocker blocker {m_panel->priorityControl};
        const DownloadPriority shown = skipped ? m_priorityBeforeSkip.value(row, DownloadPriority::Normal)
                : simplePriority(m_model->priorities.value(row, DownloadPriority::Normal));
        m_panel->priorityControl->setCurrentValue(static_cast<int>(shown));
    }
    // A skipped file has no priority. Tick the file to give it one.
    m_panel->priorityControl->setEnabled(!skipped);
    m_panel->priorityControl->setToolTip(skipped ? tr("Tick the file to download it, then pick a priority") : QString());
    m_panel->openFileButton->setEnabled(complete);
    m_panel->openFileButton->setToolTip(complete ? QString() : tr("You can open the file when it is complete"));

    if (panelHeight() != oldHeight)
        relayout();
}

void DetailsFileList::setHoveredRow(const int row)
{
    if (row == m_hoveredRow)
        return;

    m_hoveredRow = row;
    if (row < 0)
    {
        m_moreHovered = false;
        viewport()->setToolTip({});
    }
    viewport()->update();
}
