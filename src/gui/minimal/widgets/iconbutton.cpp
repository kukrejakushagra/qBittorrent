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

#include "iconbutton.h"

#include <algorithm>

#include <QFocusEvent>
#include <QKeyEvent>
#include <QPainter>

IconButton::IconButton(const MinimalTheme::Icon icon, const QString &accessibleName, QWidget *parent)
    : QAbstractButton(parent)
    , m_icon {icon}
{
    setLabel(accessibleName);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

void IconButton::setIconType(const MinimalTheme::Icon icon)
{
    m_icon = icon;
    update();
}

void IconButton::setSize(const Size size)
{
    setDiameter((size == Size::Medium) ? 40 : 32);
}

void IconButton::setDiameter(const int diameter)
{
    m_diameter = diameter;
    updateGeometry();
    update();
}

void IconButton::setColorToken(const MinimalTheme::Token token)
{
    m_token = token;
    update();
}

void IconButton::setDanger(const bool danger)
{
    m_danger = danger;
    update();
}

void IconButton::setLabel(const QString &label)
{
    setAccessibleName(label);
    setToolTip(label);
}

void IconButton::setDotVisible(const bool visible)
{
    if (m_dotVisible == visible)
        return;

    m_dotVisible = visible;
    update();
}

QSize IconButton::sizeHint() const
{
    return {m_diameter, m_diameter};
}

QSize IconButton::minimumSizeHint() const
{
    return sizeHint();
}

void IconButton::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(0.5);

    const bool hovered = isEnabled() && underMouse();
    const bool pressed = isEnabled() && isDown();
    const MinimalTheme::Token hoverToken = m_danger ? MinimalTheme::DestructiveSoft : MinimalTheme::Accent;

    const qreal side = std::min(width(), height());
    const QRectF circle {((width() - side) / 2.0), ((height() - side) / 2.0), side, side};
    if (pressed || hovered || isChecked())
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(pressed ? MinimalTheme::mix(hoverToken, MinimalTheme::Foreground, 0.06) : MinimalTheme::color(hoverToken));
        painter.drawEllipse(circle);
    }

    const qreal iconSize = (side >= 40) ? 18 : 16;
    const QRectF iconRect {((width() - iconSize) / 2.0), ((height() - iconSize) / 2.0), iconSize, iconSize};
    MinimalTheme::paintIcon(&painter, m_icon, iconRect, MinimalTheme::color(m_danger ? MinimalTheme::DestructiveText : m_token));

    if (m_dotVisible)
    {
        // a ring in the background colour keeps the dot apart from the icon
        const qreal dotSize = 7;
        const QPointF centre {(circle.left() + (side * 0.78)), (circle.top() + (side * 0.22))};
        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Background), 2));
        painter.setBrush(MinimalTheme::color(MinimalTheme::Brand));
        painter.drawEllipse(centre, ((dotSize / 2) + 1), ((dotSize / 2) + 1));
    }

    if (hasFocus() && m_focusVisible)
    {
        painter.setOpacity(1);
        MinimalTheme::paintFocusRing(&painter, circle, (side / 2));
    }
}

void IconButton::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractButton::focusInEvent(event);
}

void IconButton::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        click();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}
