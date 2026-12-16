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

#include "torrenttableview.h"

#include <algorithm>

#include <QContextMenuEvent>
#include <QCursor>
#include <QHeaderView>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>

#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "minimalfiltermodel.h"
#include "minimaltheme.h"
#include "minimalutils.h"
#include "torrentcarddelegate.h"

namespace
{
    const int ROW_HEIGHT = 40;
    const int HEADER_HEIGHT = 36;
    const int CELL_PADDING = 10;
    const int CHECK_BOX = 16;
    const int CHECK_BOX_LEFT = 16;
    const int NAME_MIN_WIDTH = 180;
    const int MAX_HINT_HEIGHT = 20000;

    int fixedColumnWidth(const int column)
    {
        switch (column)
        {
        case MinimalFilterModel::SizeColumn:
            return 80;
        case MinimalFilterModel::ProgressColumn:
            return 82;
        case MinimalFilterModel::StatusColumn:
            return 112;
        case MinimalFilterModel::DownColumn:
            return 92;
        case MinimalFilterModel::UpColumn:
            return 92;
        case MinimalFilterModel::TimeLeftColumn:
            return 92;
        case MinimalFilterModel::RatioColumn:
            return 64;
        default:
            return NAME_MIN_WIDTH;
        }
    }

    // The heading row. It is painted here, because the style sheet puts the sort arrow over right-aligned text.
    class TableHeader final : public QHeaderView
    {
    public:
        explicit TableHeader(QWidget *parent)
            : QHeaderView(Qt::Horizontal, parent)
        {
            setMouseTracking(true);
        }

        void setSorting(const int column, const Qt::SortOrder order)
        {
            m_sortColumn = column;
            m_sortOrder = order;
            viewport()->update();
        }

    protected:
        void paintSection(QPainter *painter, const QRect &rect, const int logicalIndex) const override
        {
            if (!rect.isValid())
                return;

            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->fillRect(rect, MinimalTheme::color(MinimalTheme::Background));
            painter->fillRect(QRect(rect.left(), rect.bottom(), rect.width(), 1), MinimalTheme::color(MinimalTheme::Border));

            MinimalUtils::SortField field {};
            const bool sorts = MinimalFilterModel::sortFieldOfColumn(logicalIndex, field);
            const bool isHovered = sorts && underMouse()
                    && (logicalIndexAt(viewport()->mapFromGlobal(QCursor::pos())) == logicalIndex);
            const bool isSorted = (logicalIndex == m_sortColumn);

            const QFont font = MinimalTheme::font(MinimalTheme::FontRole::SmallMedium);
            const QFontMetrics metrics {font};
            const QString text = model()->headerData(logicalIndex, Qt::Horizontal, Qt::DisplayRole).toString();
            const Qt::Alignment alignment = model()->headerData(logicalIndex, Qt::Horizontal, Qt::TextAlignmentRole).value<Qt::Alignment>();
            const bool alignRight = alignment.testFlag(Qt::AlignRight);

            const int arrowSize = 12;
            const int arrowGap = 4;
            QRect textRect = rect.adjusted(CELL_PADDING, 0, -CELL_PADDING, -1);
            // textWidth() rounds up; QFontMetrics::horizontalAdvance() may round down, and then the text would be cut.
            const int textWidth = std::min(MinimalTheme::textWidth(font, text), (textRect.width() - (isSorted ? (arrowSize + arrowGap) : 0)));

            const QColor color = MinimalTheme::color((isHovered || isSorted) ? MinimalTheme::Foreground : MinimalTheme::MutedForeground);
            painter->setPen(color);
            painter->setFont(font);

            int textLeft = alignRight ? (textRect.right() + 1 - textWidth) : textRect.left();
            const QRect drawRect {textLeft, textRect.top(), textWidth, textRect.height()};
            painter->drawText(drawRect, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine)
                    , metrics.elidedText(text, Qt::ElideRight, textWidth));

            if (isSorted)
            {
                // The arrow stands next to the text, on the inner side.
                const int arrowLeft = alignRight ? (textLeft - arrowGap - arrowSize) : (textLeft + textWidth + arrowGap);
                const QRectF arrowRect {static_cast<qreal>(arrowLeft), (rect.center().y() - (arrowSize / 2.0)), static_cast<qreal>(arrowSize), static_cast<qreal>(arrowSize)};
                MinimalTheme::paintIcon(painter, ((m_sortOrder == Qt::AscendingOrder) ? MinimalTheme::Icon::ArrowUp : MinimalTheme::Icon::ArrowDown)
                        , arrowRect, color);
            }

            painter->restore();
        }

        void mouseMoveEvent(QMouseEvent *event) override
        {
            QHeaderView::mouseMoveEvent(event);
            viewport()->update();
        }

        void leaveEvent(QEvent *event) override
        {
            QHeaderView::leaveEvent(event);
            viewport()->update();
        }

    private:
        int m_sortColumn = -1;
        Qt::SortOrder m_sortOrder = Qt::AscendingOrder;
    };

    class TableDelegate final : public QStyledItemDelegate
    {
    public:
        explicit TableDelegate(TorrentTableView *view)
            : QStyledItemDelegate(view)
            , m_view {view}
        {
        }

        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            const auto *model = qobject_cast<const MinimalFilterModel *>(index.model());
            if (!model)
                return;

            const QRect cell = option.rect;
            const bool isOpen = (model->torrent(index) == model->openTorrent());
            const bool isHovered = (m_view->hoveredRow() == index.row());

            painter->save();
            if (isOpen)
                painter->fillRect(cell, MinimalTheme::color(MinimalTheme::Accent));
            else if (isHovered)
                painter->fillRect(cell, MinimalTheme::mix(MinimalTheme::Background, MinimalTheme::Accent, 0.6));
            painter->fillRect(QRect(cell.left(), cell.bottom(), cell.width(), 1), MinimalTheme::color(MinimalTheme::Border));

            QRect textRect = cell.adjusted(CELL_PADDING, 0, -CELL_PADDING, -1);
            const bool isName = (index.column() == MinimalFilterModel::NameColumn);
            if (isName)
            {
                const QRect box = TorrentTableView::checkBoxRect(cell);
                TorrentRowPainting::paintCheckBox(painter, box, model->isPicked(index)
                        , (isHovered && m_view->isCheckBoxHovered()));
                textRect.setLeft(box.right() + 1 + 12);
            }

            const QFont font = MinimalTheme::font((isName ? MinimalTheme::FontRole::BodyMedium : MinimalTheme::FontRole::Body), !isName);
            painter->setFont(font);

            MinimalTheme::Token token = MinimalTheme::Foreground;
            if ((index.column() == MinimalFilterModel::StatusColumn)
                && (model->summary(index).state == MinimalUtils::SimpleState::Error))
            {
                token = MinimalTheme::DestructiveText;
            }
            painter->setPen(MinimalTheme::color(token));

            QString text = index.data(Qt::DisplayRole).toString();
            // The speeds get the arrow of their direction.
            if (!text.isEmpty() && (index.column() == MinimalFilterModel::DownColumn))
                text.prepend(MinimalUtils::DOWN_ARROW);
            else if (!text.isEmpty() && (index.column() == MinimalFilterModel::UpColumn))
                text.prepend(MinimalUtils::UP_ARROW);
            text = QFontMetrics(font).elidedText(text, Qt::ElideRight, textRect.width());
            const Qt::Alignment alignment = index.data(Qt::TextAlignmentRole).value<Qt::Alignment>();
            MinimalTheme::paintSpeedText(painter, QRectF(textRect), alignment, text);

            if (isName && m_view->hasKeyboardFocus() && (m_view->currentIndex().row() == index.row()))
            {
                // one ring around the whole row
                const int width = m_view->horizontalHeader()->length();
                const QRectF rowRect {static_cast<qreal>(cell.left()), static_cast<qreal>(cell.top())
                        , static_cast<qreal>(width), static_cast<qreal>(cell.height() - 1)};
                painter->setClipping(false);
                painter->setRenderHint(QPainter::Antialiasing);
                MinimalTheme::paintFocusRing(painter, rowRect.adjusted(2, 2, -2, -2), 8);
            }

            painter->restore();
        }

        QSize sizeHint([[maybe_unused]] const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            return {fixedColumnWidth(index.column()), ROW_HEIGHT};
        }

    private:
        TorrentTableView *m_view = nullptr;
    };
}

TorrentTableView::TorrentTableView(MinimalFilterModel *model, QWidget *parent)
    : QTableView(parent)
    , m_model {model}
{
    Q_ASSERT(model);

    setModel(model);
    setItemDelegate(new TableDelegate(this));

    setFrameShape(QFrame::NoFrame);
    setShowGrid(false);
    setSelectionMode(QAbstractItemView::NoSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    verticalScrollBar()->setSingleStep(20);
    setWordWrap(false);
    setCornerButtonEnabled(false);
    setTabKeyNavigation(false);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(tr("Torrents"));
    viewport()->setAutoFillBackground(false);
    setStyleSheet(u"QTableView { background: transparent; }"_s);

    verticalHeader()->hide();
    verticalHeader()->setMinimumSectionSize(ROW_HEIGHT);
    verticalHeader()->setDefaultSectionSize(ROW_HEIGHT);
    verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    auto *header = new TableHeader(this);
    setHorizontalHeader(header);
    header->setFixedHeight(HEADER_HEIGHT);
    header->setSectionsMovable(false);
    header->setSectionsClickable(true);
    header->setHighlightSections(false);
    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::Fixed);
    header->setSortIndicatorShown(false);
    header->setMinimumSectionSize(60);
    for (int column = 0; column < MinimalFilterModel::ColumnCount; ++column)
        header->resizeSection(column, fixedColumnWidth(column));
    connect(header, &QHeaderView::sectionClicked, this, [this](const int column)
    {
        MinimalUtils::SortField field {};
        if (MinimalFilterModel::sortFieldOfColumn(column, field))
            emit sortColumnClicked(column);
    });

    const auto geometryChanged = [this]() { updateGeometry(); };
    connect(model, &QAbstractItemModel::rowsInserted, this, geometryChanged);
    connect(model, &QAbstractItemModel::rowsRemoved, this, geometryChanged);
    connect(model, &QAbstractItemModel::modelReset, this, geometryChanged);
    connect(model, &QAbstractItemModel::layoutChanged, this, geometryChanged);
    connect(model, &QAbstractItemModel::layoutChanged, this, &TorrentTableView::fitNameColumn, Qt::QueuedConnection);
    connect(model, &QAbstractItemModel::modelReset, this, &TorrentTableView::fitNameColumn, Qt::QueuedConnection);

    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, viewport(), qOverload<>(&QWidget::update));
}

QSize TorrentTableView::sizeHint() const
{
    const qint64 rowsHeight = static_cast<qint64>(m_model->rowCount()) * ROW_HEIGHT;
    int height = HEADER_HEIGHT + static_cast<int>(std::min<qint64>(MAX_HINT_HEIGHT, rowsHeight));
    // room for the horizontal scroll bar of a narrow window
    if (horizontalHeader()->length() > viewport()->width())
        height += horizontalScrollBar()->sizeHint().height();
    return {640, height};
}

QSize TorrentTableView::minimumSizeHint() const
{
    return {240, std::min(sizeHint().height(), (HEADER_HEIGHT + ROW_HEIGHT))};
}

void TorrentTableView::showSortIndicator(const int column, const Qt::SortOrder order)
{
    static_cast<TableHeader *>(horizontalHeader())->setSorting(column, order);
}

int TorrentTableView::hoveredRow() const
{
    return m_hoveredRow;
}

bool TorrentTableView::isCheckBoxHovered() const
{
    return m_checkBoxHovered;
}

bool TorrentTableView::hasKeyboardFocus() const
{
    return m_keyboardFocus && hasFocus();
}

QRect TorrentTableView::checkBoxRect(const QRect &cell)
{
    return {(cell.left() + CHECK_BOX_LEFT), (cell.top() + ((cell.height() - 1 - CHECK_BOX) / 2)), CHECK_BOX, CHECK_BOX};
}

void TorrentTableView::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint pos = event->position().toPoint();
    const QModelIndex index = indexAt(pos);
    const bool onCheckBox = index.isValid() && (index.column() == MinimalFilterModel::NameColumn)
            && (pos.x() < (checkBoxRect(visualRect(index)).right() + 8));
    setHovered((index.isValid() ? index.row() : -1), onCheckBox);
    event->accept();
}

void TorrentTableView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        event->accept();
        return;
    }

    setFocus(Qt::MouseFocusReason);
    const QPoint pos = event->position().toPoint();
    const QModelIndex index = indexAt(pos);
    m_pressed = index;
    m_pressedOnCheckBox = index.isValid() && (index.column() == MinimalFilterModel::NameColumn)
            && (pos.x() < (checkBoxRect(visualRect(index)).right() + 8));
    if (index.isValid())
        setCurrentIndex(m_model->index(index.row(), 0));
    event->accept();
}

void TorrentTableView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        event->accept();
        return;
    }

    const QModelIndex index = indexAt(event->position().toPoint());
    const QPersistentModelIndex pressed = m_pressed;
    m_pressed = QModelIndex();
    event->accept();

    if (!index.isValid() || !pressed.isValid() || (index.row() != pressed.row()))
        return;

    const QModelIndex nameIndex = m_model->index(index.row(), MinimalFilterModel::NameColumn);
    if (m_pressedOnCheckBox || event->modifiers().testAnyFlags(Qt::ControlModifier | Qt::ShiftModifier))
    {
        pickWithModifiers(nameIndex, event->modifiers());
        return;
    }

    if (BitTorrent::Torrent *torrent = m_model->torrent(nameIndex))
        emit openRequested(torrent);
}

void TorrentTableView::mouseDoubleClickEvent(QMouseEvent *event)
{
    mousePressEvent(event);
}

void TorrentTableView::leaveEvent(QEvent *event)
{
    setHovered(-1, false);
    QTableView::leaveEvent(event);
}

void TorrentTableView::keyPressEvent(QKeyEvent *event)
{
    const QModelIndex current = currentIndex().isValid() ? m_model->index(currentIndex().row(), 0) : QModelIndex();
    BitTorrent::Torrent *torrent = m_model->torrent(current);

    switch (event->key())
    {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (torrent)
            emit openRequested(torrent);
        return;
    case Qt::Key_Space:
        emit toggleSelectionRequested(torrent);
        return;
    case Qt::Key_Delete:
        emit removeSelectionRequested(torrent);
        return;
    case Qt::Key_A:
        if (event->modifiers().testFlag(Qt::ControlModifier))
        {
            m_model->pickAllShown();
            return;
        }
        break;
    case Qt::Key_Insert:
        if (current.isValid())
            m_model->setPicked(current, !m_model->isPicked(current));
        return;
    case Qt::Key_Left:
    case Qt::Key_Right:
        // The focus is a whole row.
        return;
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
    case Qt::Key_Home:
    case Qt::Key_End:
        if (!m_keyboardFocus)
        {
            m_keyboardFocus = true;
            viewport()->update();
        }
        if (!current.isValid() && (m_model->rowCount() > 0))
        {
            setCurrentIndex(m_model->index(0, 0));
            return;
        }
        break;
    default:
        break;
    }

    const int previousRow = current.isValid() ? current.row() : -1;
    QTableView::keyPressEvent(event);
    updateRow(previousRow);
    updateRow(currentIndex().row());
}

void TorrentTableView::contextMenuEvent(QContextMenuEvent *event)
{
    QModelIndex index;
    QPoint globalPos = event->globalPos();
    if (event->reason() == QContextMenuEvent::Keyboard)
    {
        index = currentIndex();
        globalPos = viewport()->mapToGlobal(visualRect(index).center());
    }
    else
    {
        index = indexAt(viewport()->mapFromGlobal(event->globalPos()));
    }

    if (index.isValid())
    {
        const QModelIndex nameIndex = m_model->index(index.row(), MinimalFilterModel::NameColumn);
        if (BitTorrent::Torrent *torrent = m_model->torrent(nameIndex))
        {
            setCurrentIndex(nameIndex);
            emit menuRequested(torrent, globalPos, false);
        }
    }
    event->accept();
}

void TorrentTableView::focusInEvent(QFocusEvent *event)
{
    m_keyboardFocus = MinimalTheme::isKeyboardFocus(event->reason(), m_keyboardFocus);
    if (m_keyboardFocus && !currentIndex().isValid() && (m_model->rowCount() > 0))
        setCurrentIndex(m_model->index(0, 0));
    QTableView::focusInEvent(event);
    viewport()->update();
}

void TorrentTableView::focusOutEvent(QFocusEvent *event)
{
    QTableView::focusOutEvent(event);
    viewport()->update();
}

void TorrentTableView::resizeEvent(QResizeEvent *event)
{
    QTableView::resizeEvent(event);
    fitNameColumn();
}

void TorrentTableView::setHovered(const int row, const bool onCheckBox)
{
    if ((row == m_hoveredRow) && (onCheckBox == m_checkBoxHovered))
        return;

    const int previous = m_hoveredRow;
    m_hoveredRow = row;
    m_checkBoxHovered = onCheckBox;
    updateRow(previous);
    updateRow(row);

    if (row >= 0)
        viewport()->setCursor(Qt::PointingHandCursor);
    else
        viewport()->unsetCursor();
}

void TorrentTableView::updateRow(const int row)
{
    if ((row < 0) || (row >= m_model->rowCount()))
        return;

    viewport()->update(QRect(0, rowViewportPosition(row), viewport()->width(), rowHeight(row)));
}

void TorrentTableView::fitNameColumn()
{
    // The header forgets its section sizes when the model changes its layout, so all of them are set here.
    QHeaderView *header = horizontalHeader();
    int others = 0;
    for (int column = 1; column < MinimalFilterModel::ColumnCount; ++column)
    {
        const int width = fixedColumnWidth(column);
        if (header->sectionSize(column) != width)
            header->resizeSection(column, width);
        others += width;
    }

    const int nameWidth = std::max(NAME_MIN_WIDTH, (viewport()->width() - others));
    if (header->sectionSize(MinimalFilterModel::NameColumn) != nameWidth)
        header->resizeSection(MinimalFilterModel::NameColumn, nameWidth);
}

void TorrentTableView::pickWithModifiers(const QModelIndex &index, const Qt::KeyboardModifiers modifiers)
{
    if (modifiers.testFlag(Qt::ShiftModifier) && (m_anchorRow >= 0) && (m_anchorRow < m_model->rowCount()))
    {
        m_model->setRangePicked(m_anchorRow, index.row(), true);
    }
    else
    {
        m_model->setPicked(index, !m_model->isPicked(index));
        m_anchorRow = index.row();
    }
}
