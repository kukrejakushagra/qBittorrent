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

#include "thinprogressbar.h"

#include <algorithm>

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>

#include "gui/minimal/minimaltheme.h"

namespace
{
    QColor toneColor(const ProgressTone tone)
    {
        switch (tone)
        {
        case ProgressTone::Brand:
            return MinimalTheme::color(MinimalTheme::Brand);
        case ProgressTone::Success:
            return MinimalTheme::color(MinimalTheme::Success);
        case ProgressTone::Warning:
            return MinimalTheme::color(MinimalTheme::Warning);
        case ProgressTone::Danger:
            return MinimalTheme::color(MinimalTheme::DestructiveText);
        case ProgressTone::Muted:
            return MinimalTheme::mix(MinimalTheme::MutedForeground, MinimalTheme::Secondary, 0.35);
        }
        return {};
    }

    // Downloading bars run from a light to a deep blue, like the prototype. Sepia keeps flat colours.
    QBrush toneBrush(const ProgressTone tone, const QRectF &filled)
    {
        if ((tone != ProgressTone::Brand) || (MinimalTheme::scheme() == MinimalTheme::Scheme::Sepia))
            return toneColor(tone);

        QLinearGradient gradient {filled.topLeft(), filled.topRight()};
        if (MinimalTheme::isDark())
        {
            gradient.setColorAt(0, QColor(0x38, 0xbd, 0xf8));
            gradient.setColorAt(1, QColor(0x7d, 0xd3, 0xfc));
        }
        else
        {
            gradient.setColorAt(0, QColor(0x0b, 0x8b, 0xd0));
            gradient.setColorAt(1, QColor(0x03, 0x5a, 0x8a));
        }
        return gradient;
    }

    void paintBar(QPainter *painter, const QRectF &rect, const qreal from, const qreal to, const ProgressTone tone)
    {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);

        const qreal radius = rect.height() / 2;
        QPainterPath track;
        track.addRoundedRect(rect, radius, radius);
        // A little stronger than Secondary: rows under the pointer and the open row have that colour.
        painter->fillPath(track, MinimalTheme::mix(MinimalTheme::Secondary, MinimalTheme::Foreground, 0.06));

        if (to > from)
        {
            // The filled part is never shorter than its height, so that its ends stay round.
            const qreal width = std::max(((to - from) * rect.width()), rect.height());
            const qreal left = std::min((rect.left() + (from * rect.width())), (rect.right() - width));
            const QRectF filled {left, rect.top(), width, rect.height()};
            painter->setClipPath(track);
            painter->setBrush(toneBrush(tone, filled));
            painter->drawRoundedRect(filled, radius, radius);
        }
        painter->restore();
    }
}

void paintThinProgressBar(QPainter *painter, const QRectF &rect, const qreal value, const ProgressTone tone)
{
    paintBar(painter, rect, 0, (std::clamp<qreal>(value, 0, 100) / 100), tone);
}

void paintBusyProgressBar(QPainter *painter, const QRectF &rect, const qreal phase, const ProgressTone tone)
{
    // A piece of 30 % of the width that enters on the left and leaves on the right.
    const qreal start = (phase * 1.3) - 0.3;
    paintBar(painter, rect, std::max<qreal>(start, 0), std::min<qreal>((start + 0.3), 1), tone);
}

ThinProgressBar::ThinProgressBar(QWidget *parent)
    : QWidget(parent)
    , m_timer {new QTimer(this)}
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_timer->setInterval(40);
    connect(m_timer, &QTimer::timeout, this, [this]
    {
        m_phase += 0.02;
        if (m_phase >= 1)
            m_phase = 0;
        update();
    });
    MinimalTheme::follow(this);
}

qreal ThinProgressBar::value() const
{
    return m_value;
}

void ThinProgressBar::setValue(const qreal value)
{
    const qreal bounded = std::clamp<qreal>(value, 0, 100);
    if (qFuzzyCompare((bounded + 1), (m_value + 1)))
        return;

    m_value = bounded;
    update();
}

void ThinProgressBar::setTone(const Tone tone)
{
    m_tone = tone;
    update();
}

void ThinProgressBar::setBarHeight(const int height)
{
    m_barHeight = height;
    updateGeometry();
    update();
}

void ThinProgressBar::setIndeterminate(const bool indeterminate)
{
    m_indeterminate = indeterminate;
    updateTimer();
    update();
}

QSize ThinProgressBar::sizeHint() const
{
    return {120, m_barHeight};
}

QSize ThinProgressBar::minimumSizeHint() const
{
    return {24, m_barHeight};
}

void ThinProgressBar::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    const QRectF bar {0, ((height() - m_barHeight) / 2.0), qreal(width()), qreal(m_barHeight)};
    if (m_indeterminate)
        paintBusyProgressBar(&painter, bar, m_phase, m_tone);
    else
        paintThinProgressBar(&painter, bar, m_value, m_tone);
}

void ThinProgressBar::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateTimer();
}

void ThinProgressBar::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    updateTimer();
}

void ThinProgressBar::updateTimer()
{
    if (m_indeterminate && isVisible())
        m_timer->start();
    else
        m_timer->stop();
}
