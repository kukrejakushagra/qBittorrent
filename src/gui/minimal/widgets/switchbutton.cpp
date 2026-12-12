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

#include "switchbutton.h"

#include <QFocusEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>

#include "gui/minimal/minimaltheme.h"

namespace
{
    // The track is 36 x 20. The widget is larger by the width of the focus ring.
    const int TRACK_WIDTH = 36;
    const int TRACK_HEIGHT = 20;
    const int RING_SPACE = 3;
}

SwitchButton::SwitchButton(QWidget *parent)
    : SwitchButton({}, parent)
{
}

SwitchButton::SwitchButton(const QString &accessibleName, QWidget *parent)
    : QAbstractButton(parent)
{
    setAccessibleName(accessibleName);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

QSize SwitchButton::sizeHint() const
{
    return {(TRACK_WIDTH + (2 * RING_SPACE)), (TRACK_HEIGHT + (2 * RING_SPACE))};
}

QSize SwitchButton::minimumSizeHint() const
{
    return sizeHint();
}

void SwitchButton::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(0.5);

    const QRectF track {((width() - TRACK_WIDTH) / 2.0), ((height() - TRACK_HEIGHT) / 2.0), qreal(TRACK_WIDTH), qreal(TRACK_HEIGHT)};
    const qreal radius = TRACK_HEIGHT / 2.0;
    const bool on = isChecked();

    painter.setPen(Qt::NoPen);
    painter.setBrush(on ? MinimalTheme::color(MinimalTheme::Primary)
            : MinimalTheme::mix(MinimalTheme::Border, MinimalTheme::MutedForeground, (underMouse() ? 0.35 : 0.2)));
    painter.drawRoundedRect(track, radius, radius);

    const qreal knob = TRACK_HEIGHT - 4;
    const qreal knobX = on ? (track.right() - 2 - knob) : (track.left() + 2);
    const bool lightKnob = !MinimalTheme::isDark() || !on;
    painter.setBrush(lightKnob ? QColor(Qt::white) : MinimalTheme::color(MinimalTheme::Background));
    painter.drawEllipse(QRectF(knobX, (track.top() + 2), knob, knob));

    if (hasFocus() && m_focusVisible)
    {
        painter.setOpacity(1);
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Ring), 2));
        const QRectF ring = track.adjusted(-2, -2, 2, 2);
        painter.drawRoundedRect(ring, (ring.height() / 2), (ring.height() / 2));
    }
}

void SwitchButton::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractButton::focusInEvent(event);
}

void SwitchButton::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        click();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}
