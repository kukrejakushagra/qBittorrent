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

#include "torrentlistview.h"

#include <algorithm>

#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QTimer>
#include <QToolTip>

#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "minimalfiltermodel.h"
#include "minimaltheme.h"
#include "minimalutils.h"

namespace
{
    using Part = TorrentCardDelegate::Part;

    // The card grows with its rows up to this height; after that the layout decides.
    const int MAX_HINT_HEIGHT = 20000;
}

TorrentListView::TorrentListView(MinimalFilterModel *model, QWidget *parent)
    : QListView(parent)
    , m_model {model}
    , m_busyTimer {new QTimer(this)}
{
    Q_ASSERT(model);

    setModel(model);
    setModelColumn(MinimalFilterModel::NameColumn);
    setItemDelegate(new TorrentCardDelegate(&m_interaction, this));

    setFrameShape(QFrame::NoFrame);
    setSelectionMode(QAbstractItemView::NoSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    verticalScrollBar()->setSingleStep(24);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setAccessibleName(tr("Torrents"));
    viewport()->setAutoFillBackground(false);
    setStyleSheet(u"QListView { background: transparent; border: 0; outline: 0; }"_s);

    const auto geometryChanged = [this]() { updateGeometry(); };
    connect(model, &QAbstractItemModel::rowsInserted, this, geometryChanged);
    connect(model, &QAbstractItemModel::rowsRemoved, this, geometryChanged);
    connect(model, &QAbstractItemModel::modelReset, this, geometryChanged);
    connect(model, &QAbstractItemModel::layoutChanged, this, geometryChanged);
    connect(model, &QAbstractItemModel::dataChanged, this, geometryChanged);

    // Moves the progress bar of the rows that are getting the details of a magnet link.
    m_busyTimer->setInterval(40);
    connect(m_busyTimer, &QTimer::timeout, this, [this]()
    {
        if (!m_interaction.busySeen || !isVisible())
            return;

        m_interaction.busySeen = false;
        m_interaction.busyPhase += 0.02;
        if (m_interaction.busyPhase >= 1)
            m_interaction.busyPhase -= 1;
        viewport()->update();
    });
    m_busyTimer->start();

    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, viewport(), qOverload<>(&QWidget::update));
}

QSize TorrentListView::sizeHint() const
{
    const int count = m_model->rowCount();
    int height = 0;
    if (m_model->searchText().isEmpty())
    {
        height = static_cast<int>(std::min<qint64>(MAX_HINT_HEIGHT, (static_cast<qint64>(count) * TorrentCardDelegate::rowHeight(false))));
    }
    else
    {
        for (int row = 0; (row < count) && (height < MAX_HINT_HEIGHT); ++row)
            height += TorrentCardDelegate::rowHeight(!m_model->fileNote(m_model->index(row, 0)).isEmpty());
    }
    return {480, height};
}

QSize TorrentListView::minimumSizeHint() const
{
    return {240, std::min(sizeHint().height(), TorrentCardDelegate::rowHeight(false))};
}

void TorrentListView::mouseMoveEvent(QMouseEvent *event)
{
    QModelIndex index;
    const Part part = partAt(event->position().toPoint(), index);
    setHovered(index, part);
    event->accept();
}

void TorrentListView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        event->accept();
        return;
    }

    setFocus(Qt::MouseFocusReason);
    QModelIndex index;
    const Part part = partAt(event->position().toPoint(), index);
    if (index.isValid())
        setCurrentIndex(index);
    setPressed(index, part);
    event->accept();
}

void TorrentListView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        event->accept();
        return;
    }

    QModelIndex index;
    const Part part = partAt(event->position().toPoint(), index);
    const QPersistentModelIndex pressedIndex = m_interaction.pressed;
    const Part pressedPart = m_interaction.pressedPart;
    setPressed({}, Part::None);
    event->accept();

    if (!index.isValid() || (index != pressedIndex) || (part != pressedPart))
        return;

    BitTorrent::Torrent *torrent = m_model->torrent(index);
    if (!torrent)
        return;

    switch (part)
    {
    case Part::CheckBox:
        pickWithModifiers(index, event->modifiers());
        break;
    case Part::Text:
        if (event->modifiers().testAnyFlags(Qt::ControlModifier | Qt::ShiftModifier))
            pickWithModifiers(index, event->modifiers());
        else
            emit openRequested(torrent);
        break;
    case Part::Toggle:
        emit toggleRequested(torrent);
        break;
    case Part::Folder:
        emit folderRequested(torrent);
        break;
    case Part::More:
        {
            const QRect row = visualRect(index);
            const QRect button = TorrentCardDelegate::layout(row, !m_model->fileNote(index).isEmpty()).more;
            emit menuRequested(torrent, viewport()->mapToGlobal(QPoint((button.right() + 1), (button.bottom() + 5))), true);
        }
        break;
    default:
        break;
    }
}

void TorrentListView::mouseDoubleClickEvent(QMouseEvent *event)
{
    // A double click is two clicks here: the second one must reach the buttons too.
    mousePressEvent(event);
}

void TorrentListView::leaveEvent(QEvent *event)
{
    setHovered({}, Part::None);
    QListView::leaveEvent(event);
}

void TorrentListView::keyPressEvent(QKeyEvent *event)
{
    const QModelIndex current = currentIndex();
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
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
    case Qt::Key_Home:
    case Qt::Key_End:
        if (!m_interaction.keyboardFocus)
        {
            m_interaction.keyboardFocus = true;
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

    QListView::keyPressEvent(event);
}

void TorrentListView::contextMenuEvent(QContextMenuEvent *event)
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

    BitTorrent::Torrent *torrent = m_model->torrent(index);
    if (torrent)
    {
        setCurrentIndex(index);
        emit menuRequested(torrent, globalPos, false);
    }
    event->accept();
}

void TorrentListView::focusInEvent(QFocusEvent *event)
{
    m_interaction.keyboardFocus = MinimalTheme::isKeyboardFocus(event->reason(), m_interaction.keyboardFocus);
    if (m_interaction.keyboardFocus && !currentIndex().isValid() && (m_model->rowCount() > 0))
        setCurrentIndex(m_model->index(0, 0));
    QListView::focusInEvent(event);
    viewport()->update();
}

void TorrentListView::focusOutEvent(QFocusEvent *event)
{
    QListView::focusOutEvent(event);
    viewport()->update();
}

bool TorrentListView::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::ToolTip)
    {
        const auto *helpEvent = static_cast<QHelpEvent *>(event);
        QModelIndex index;
        const Part part = partAt(helpEvent->pos(), index);
        QString text;
        switch (part)
        {
        case Part::Toggle:
            text = MinimalUtils::isRunning(m_model->summary(index).state) ? tr("Pause") : tr("Resume");
            break;
        case Part::Folder:
            text = tr("Open download folder");
            break;
        case Part::More:
            text = tr("More actions");
            break;
        default:
            break;
        }

        if (text.isEmpty())
            QToolTip::hideText();
        else
            QToolTip::showText(helpEvent->globalPos(), text, viewport());
        return true;
    }

    return QListView::viewportEvent(event);
}

TorrentCardDelegate::Part TorrentListView::partAt(const QPoint &pos, QModelIndex &index) const
{
    index = indexAt(pos);
    if (!index.isValid())
        return Part::None;

    const QRect row = visualRect(index);
    const TorrentCardDelegate::Layout parts = TorrentCardDelegate::layout(row, !m_model->fileNote(index).isEmpty());
    return TorrentCardDelegate::partAt(parts, row, pos);
}

void TorrentListView::setHovered(const QModelIndex &index, const Part part)
{
    if ((m_interaction.hovered == index) && (m_interaction.hoveredPart == part))
        return;

    const QModelIndex previous = m_interaction.hovered;
    m_interaction.hovered = index;
    m_interaction.hoveredPart = part;
    if (previous.isValid())
        viewport()->update(visualRect(previous));
    if (index.isValid())
        viewport()->update(visualRect(index));

    if ((part == Part::None) || !index.isValid())
        viewport()->unsetCursor();
    else
        viewport()->setCursor(Qt::PointingHandCursor);
}

void TorrentListView::setPressed(const QModelIndex &index, const Part part)
{
    const QModelIndex previous = m_interaction.pressed;
    m_interaction.pressed = index;
    m_interaction.pressedPart = part;
    if (previous.isValid())
        viewport()->update(visualRect(previous));
    if (index.isValid())
        viewport()->update(visualRect(index));
}

void TorrentListView::pickWithModifiers(const QModelIndex &index, const Qt::KeyboardModifiers modifiers)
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
