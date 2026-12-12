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

#include "filterchip.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QLocale>
#include <QPainter>
#include <QPen>

#include "gui/minimal/minimaltheme.h"

namespace
{
    const int CHIP_HEIGHT = 32;
    const int PADDING = 14;
    const int COUNT_GAP = 6;

    QFont labelFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::ButtonSmall);
    }

    QFont countFont()
    {
        return MinimalTheme::font(MinimalTheme::FontRole::Small, true);
    }
}

FilterChip::FilterChip(const QString &label, QWidget *parent)
    : QAbstractButton(parent)
{
    setText(label);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

int FilterChip::count() const
{
    return m_count;
}

void FilterChip::setCount(const int count)
{
    if (m_count == count)
        return;

    m_count = count;
    updateGeometry();
    update();
}

QSize FilterChip::sizeHint() const
{
    int width = MinimalTheme::textWidth(labelFont(), text()) + (2 * PADDING);
    if (m_count >= 0)
        width += COUNT_GAP + MinimalTheme::textWidth(countFont(), countText());
    return {width, CHIP_HEIGHT};
}

QSize FilterChip::minimumSizeHint() const
{
    return sizeHint();
}

void FilterChip::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(0.5);

    const bool hovered = isEnabled() && underMouse();
    const bool selected = isChecked();
    const QRectF area {rect()};
    const qreal radius = area.height() / 2;

    if (selected)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(MinimalTheme::mix(MinimalTheme::Primary, MinimalTheme::Background, (hovered ? 0.1 : 0)));
        painter.drawRoundedRect(area, radius, radius);
    }
    else
    {
        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
        painter.setBrush(MinimalTheme::color((hovered || isDown()) ? MinimalTheme::Accent : MinimalTheme::Background));
        painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), (radius - 0.5), (radius - 0.5));
    }

    const QColor foreground = MinimalTheme::color(selected ? MinimalTheme::PrimaryForeground : MinimalTheme::Foreground);
    painter.setFont(labelFont());
    painter.setPen(foreground);
    const int labelWidth = MinimalTheme::textWidth(labelFont(), text());
    painter.drawText(QRectF(PADDING, 0, labelWidth, height()), (Qt::AlignLeft | Qt::AlignVCenter), text());

    if (m_count >= 0)
    {
        painter.setFont(countFont());
        painter.setPen(selected ? MinimalTheme::color(MinimalTheme::PrimaryForeground, 0.7)
                : MinimalTheme::color(MinimalTheme::MutedForeground));
        const qreal x = PADDING + labelWidth + COUNT_GAP;
        painter.drawText(QRectF(x, 0, (width() - x), height()), (Qt::AlignLeft | Qt::AlignVCenter), countText());
    }

    if (hasFocus() && m_focusVisible)
    {
        painter.setOpacity(1);
        MinimalTheme::paintFocusRing(&painter, area, radius, selected);
    }
}

void FilterChip::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractButton::focusInEvent(event);
}

void FilterChip::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        click();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}

QString FilterChip::countText() const
{
    return QLocale().toString(m_count);
}
