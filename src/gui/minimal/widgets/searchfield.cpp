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

#include "searchfield.h"

#include <QKeyEvent>
#include <QPainter>

#include "gui/minimal/minimaltheme.h"
#include "iconbutton.h"

namespace
{
    const int FIELD_HEIGHT = 40;
    const int ICON_SIZE = 16;
    const int ICON_LEFT = 14;
    const int CLEAR_SIZE = 28;
    const int CLEAR_RIGHT = 6;
}

SearchField::SearchField(QWidget *parent)
    : QLineEdit(parent)
    , m_clearButton {new IconButton(MinimalTheme::Icon::Close, tr("Clear search"), this)}
{
    setFixedHeight(FIELD_HEIGHT);
    // The style sheet gives 14 px of padding. These margins make room for the icon and the button.
    setTextMargins((ICON_SIZE + 8), 0, (CLEAR_SIZE - 6), 0);
    setAccessibleName(tr("Search"));

    m_clearButton->setDiameter(CLEAR_SIZE);
    m_clearButton->setColorToken(MinimalTheme::MutedForeground);
    m_clearButton->setCursor(Qt::PointingHandCursor);
    m_clearButton->hide();
    connect(m_clearButton, &QAbstractButton::clicked, this, [this]
    {
        clear();
        setFocus();
    });
    connect(this, &QLineEdit::textChanged, this, [this](const QString &text)
    {
        m_clearButton->setVisible(!text.isEmpty());
    });

    MinimalTheme::follow(this);
}

QSize SearchField::sizeHint() const
{
    return {280, FIELD_HEIGHT};
}

void SearchField::paintEvent(QPaintEvent *event)
{
    QLineEdit::paintEvent(event);

    QPainter painter {this};
    const QRectF iconRect {qreal(ICON_LEFT), ((height() - ICON_SIZE) / 2.0), qreal(ICON_SIZE), qreal(ICON_SIZE)};
    const QRectF target = (layoutDirection() == Qt::RightToLeft)
            ? iconRect.translated((width() - (2 * ICON_LEFT) - ICON_SIZE), 0) : iconRect;
    MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::Search, target, MinimalTheme::color(MinimalTheme::MutedForeground));
}

void SearchField::resizeEvent(QResizeEvent *event)
{
    QLineEdit::resizeEvent(event);
    placeClearButton();
}

void SearchField::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Escape) && !text().isEmpty())
    {
        clear();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

void SearchField::placeClearButton()
{
    const int y = (height() - CLEAR_SIZE) / 2;
    const int x = (layoutDirection() == Qt::RightToLeft) ? CLEAR_RIGHT : (width() - CLEAR_SIZE - CLEAR_RIGHT);
    m_clearButton->setGeometry(x, y, CLEAR_SIZE, CLEAR_SIZE);
}
