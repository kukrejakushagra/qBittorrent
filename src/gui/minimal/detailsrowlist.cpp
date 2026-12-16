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

#include "detailsrowlist.h"

#include <algorithm>

#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QFocusEvent>
#include <QHelpEvent>
#include <QPainter>
#include <QScrollBar>
#include <QToolTip>

#include "base/global.h"
#include "detailstext.h"
#include "minimaltheme.h"
#include "widgets/minimalmenu.h"

namespace
{
    const int ROW_PADDING = 10;
    const int COLUMN_GAP = 12;
    const int TITLE_MAX_LINES = 3;
    const int NOTE_MAX_LINES = 2;
    const int MINIMUM_HEIGHT = 56;

    QFont titleFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::Mono);
    }

    QFont noteFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::Small, true);
    }
}

DetailsRowList::DetailsRowList(QWidget *parent)
    : QAbstractScrollArea(parent)
    , m_copyActionText {tr("Copy address")}
{
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setFocusPolicy(Qt::TabFocus);
    viewport()->setAutoFillBackground(false);
    verticalScrollBar()->setSingleStep(24);
    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, viewport(), qOverload<>(&QWidget::update));
    m_rowTops.append(0);
}

void DetailsRowList::setRows(const QList<DetailsRow> &rows)
{
    m_rows = rows;
    updateLayout();
    viewport()->update();
}

int DetailsRowList::count() const
{
    return m_rows.size();
}

void DetailsRowList::setPreferredMaximumHeight(const int height)
{
    m_preferredMaximumHeight = height;
    updateGeometry();
}

void DetailsRowList::setCopyActionText(const QString &text)
{
    m_copyActionText = text;
}

QSize DetailsRowList::sizeHint() const
{
    return {320, std::clamp(m_rowTops.constLast(), MINIMUM_HEIGHT, std::max(m_preferredMaximumHeight, MINIMUM_HEIGHT))};
}

QSize DetailsRowList::minimumSizeHint() const
{
    return {200, std::min(std::max(m_rowTops.constLast(), 1), MINIMUM_HEIGHT)};
}

void DetailsRowList::paintEvent(QPaintEvent *event)
{
    QPainter painter {viewport()};
    painter.setRenderHint(QPainter::Antialiasing);

    const int offset = verticalScrollBar()->value();
    const int width = viewport()->width();
    const QColor mutedColor = MinimalTheme::color(MinimalTheme::MutedForeground);

    for (qsizetype i = 0; i < m_rows.size(); ++i)
    {
        const int top = m_rowTops.at(i) - offset;
        const int bottom = m_rowTops.at(i + 1) - offset;
        if (bottom < event->rect().top())
            continue;
        if (top > event->rect().bottom())
            break;

        const DetailsRow &row = m_rows.at(i);
        const int rightWidth = trailingWidth(row);
        const int textWidth = width - ((rightWidth > 0) ? (rightWidth + COLUMN_GAP) : 0);

        qreal y = top + ROW_PADDING;
        const int titleHeight = DetailsText::wrappedHeight(row.title, titleFont(), textWidth, TITLE_MAX_LINES);
        DetailsText::paintWrapped(&painter, QRectF(0, y, textWidth, titleHeight), row.title, titleFont()
                , MinimalTheme::color(MinimalTheme::Foreground), TITLE_MAX_LINES);
        y += titleHeight;
        if (!row.note.isEmpty())
        {
            const int noteHeight = DetailsText::wrappedHeight(row.note, noteFont(), textWidth, NOTE_MAX_LINES);
            DetailsText::paintWrapped(&painter, QRectF(0, y, textWidth, noteHeight), row.note, noteFont(), mutedColor, NOTE_MAX_LINES);
        }

        const qreal middle = (top + bottom - 1) / 2.0;
        if (!row.badge.isEmpty())
        {
            const QSize size = DetailsText::badgeSize(row.badge);
            DetailsText::paintBadge(&painter, QRectF((width - size.width()), (middle - (size.height() / 2.0)), size.width(), size.height())
                    , row.badge, row.badgeTone);
        }
        else if (!row.trailing.isEmpty())
        {
            const int lineHeight = DetailsText::lineHeight(noteFont());
            qreal lineY = middle - ((row.trailing.size() * lineHeight) / 2.0);
            painter.setFont(noteFont());
            painter.setPen(mutedColor);
            for (const QString &line : row.trailing)
            {
                MinimalTheme::paintSpeedText(&painter, QRectF((width - rightWidth), lineY, rightWidth, lineHeight), (Qt::AlignRight | Qt::AlignVCenter), line);
                lineY += lineHeight;
            }
        }

        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
        painter.drawLine(QPointF(0, (bottom - 0.5)), QPointF(width, (bottom - 0.5)));
    }

    if (m_focusVisible && hasFocus())
        MinimalTheme::paintFocusRing(&painter, QRectF(viewport()->rect()), 6);
}

void DetailsRowList::resizeEvent(QResizeEvent *event)
{
    QAbstractScrollArea::resizeEvent(event);
    updateLayout();
}

void DetailsRowList::contextMenuEvent(QContextMenuEvent *event)
{
    const int row = (event->reason() == QContextMenuEvent::Keyboard)
            ? (m_rows.isEmpty() ? -1 : 0)
            : rowAt(viewport()->mapFrom(this, event->pos()).y());
    if (row < 0)
        return;

    const QString title = m_rows.at(row).title;
    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const QAction *copyAction = menu->addItem(m_copyActionText, MinimalTheme::Icon::Copy);
    connect(copyAction, &QAction::triggered, this, [this, title]
    {
        QApplication::clipboard()->setText(title);
        emit copied(title);
    });
    menu->popup(event->globalPos());
}

bool DetailsRowList::viewportEvent(QEvent *event)
{
    if (event->type() == QEvent::ToolTip)
    {
        const auto *helpEvent = static_cast<QHelpEvent *>(event);
        const int row = rowAt(helpEvent->pos().y());
        const QString text = (row >= 0) ? m_rows.at(row).toolTip : QString();
        if (text.isEmpty())
            QToolTip::hideText();
        else
            QToolTip::showText(helpEvent->globalPos(), text, viewport());
        return true;
    }
    return QAbstractScrollArea::viewportEvent(event);
}

void DetailsRowList::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractScrollArea::focusInEvent(event);
    viewport()->update();
}

void DetailsRowList::focusOutEvent(QFocusEvent *event)
{
    QAbstractScrollArea::focusOutEvent(event);
    viewport()->update();
}

int DetailsRowList::trailingWidth(const DetailsRow &row) const
{
    if (!row.badge.isEmpty())
        return DetailsText::badgeSize(row.badge).width();

    int width = 0;
    for (const QString &line : row.trailing)
        width = std::max(width, MinimalTheme::textWidth(noteFont(), line));
    return width;
}

int DetailsRowList::rowHeight(const DetailsRow &row, const int width) const
{
    const int rightWidth = trailingWidth(row);
    const int textWidth = width - ((rightWidth > 0) ? (rightWidth + COLUMN_GAP) : 0);

    int textHeight = DetailsText::wrappedHeight(row.title, titleFont(), textWidth, TITLE_MAX_LINES);
    if (!row.note.isEmpty())
        textHeight += DetailsText::wrappedHeight(row.note, noteFont(), textWidth, NOTE_MAX_LINES);
    const int rightHeight = !row.badge.isEmpty() ? DetailsText::badgeSize(row.badge).height()
            : static_cast<int>(row.trailing.size() * DetailsText::lineHeight(noteFont()));
    return std::max(textHeight, rightHeight) + (2 * ROW_PADDING) + 1;
}

int DetailsRowList::rowAt(const int y) const
{
    const int contentY = y + verticalScrollBar()->value();
    if ((contentY < 0) || (contentY >= m_rowTops.constLast()))
        return -1;

    const auto it = std::upper_bound(m_rowTops.cbegin(), m_rowTops.cend(), contentY);
    return static_cast<int>(std::distance(m_rowTops.cbegin(), it)) - 1;
}

void DetailsRowList::updateLayout()
{
    const int width = viewport()->width();
    const int oldHeight = m_rowTops.constLast();

    m_rowTops.clear();
    m_rowTops.reserve(m_rows.size() + 1);
    int top = 0;
    for (const DetailsRow &row : asConst(m_rows))
    {
        m_rowTops.append(top);
        top += rowHeight(row, width);
    }
    m_rowTops.append(top);

    verticalScrollBar()->setPageStep(viewport()->height());
    verticalScrollBar()->setRange(0, std::max((top - viewport()->height()), 0));

    if (top != oldHeight)
    {
        setMaximumHeight(std::max(top, 1));
        updateGeometry();
    }
}
