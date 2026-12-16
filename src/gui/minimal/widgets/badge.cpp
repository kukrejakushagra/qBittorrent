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

#include "badge.h"

#include <QPainter>

#include "gui/minimal/minimaltheme.h"

namespace
{
    const int BADGE_HEIGHT = 22;
    const int PADDING = 9;
}

Badge::Badge(const QString &text, const Tone tone, QWidget *parent)
    : QWidget(parent)
    , m_text {text}
    , m_tone {tone}
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAccessibleName(text);
    MinimalTheme::follow(this);
}

QString Badge::text() const
{
    return m_text;
}

void Badge::setText(const QString &text)
{
    m_text = text;
    setAccessibleName(text);
    updateGeometry();
    update();
}

void Badge::setTone(const Tone tone)
{
    m_tone = tone;
    update();
}

QSize Badge::sizeHint() const
{
    const int textWidth = MinimalTheme::textWidth(MinimalTheme::font(MinimalTheme::FontRole::SmallMedium), m_text);
    return {(textWidth + (2 * PADDING)), BADGE_HEIGHT};
}

QSize Badge::minimumSizeHint() const
{
    return sizeHint();
}

void Badge::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    MinimalTheme::Token background = MinimalTheme::BrandSoft;
    MinimalTheme::Token foreground = MinimalTheme::Brand;
    switch (m_tone)
    {
    case Tone::Soft:
        break;
    case Tone::Success:
        foreground = MinimalTheme::Success;
        break;
    case Tone::Secondary:
        background = MinimalTheme::Secondary;
        foreground = MinimalTheme::Foreground;
        break;
    case Tone::Warning:
        background = MinimalTheme::WarningSoft;
        foreground = MinimalTheme::Warning;
        break;
    case Tone::Danger:
        background = MinimalTheme::DestructiveSoft;
        foreground = MinimalTheme::DestructiveText;
        break;
    }

    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(((m_tone == Tone::Success)
            ? MinimalTheme::mix(MinimalTheme::Success, MinimalTheme::Background, 0.86) : MinimalTheme::color(background)));
    const QRectF area {rect()};
    painter.drawRoundedRect(area, (area.height() / 2), (area.height() / 2));

    painter.setFont(MinimalTheme::font(MinimalTheme::FontRole::SmallMedium));
    painter.setPen(MinimalTheme::color(foreground));
    painter.drawText(area, Qt::AlignCenter, m_text);
}
