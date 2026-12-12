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

#include "segmentedcontrol.h"

#include <algorithm>

#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>

#include "base/global.h"
#include "gui/minimal/minimaltheme.h"

namespace
{
    const int TRACK_PADDING = 4;
    const int MIN_SEGMENT_WIDTH = 56;
}

SegmentedControl::SegmentedControl(const Variant variant, QWidget *parent)
    : QWidget(parent)
    , m_variant {variant}
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setVariant(variant);
    MinimalTheme::follow(this);
}

void SegmentedControl::addOption(const QVariant &value, const QString &label)
{
    m_options.append({value, label});
    if (m_current < 0)
        m_current = 0;
    updateGeometry();
    update();
}

void SegmentedControl::clear()
{
    m_options.clear();
    m_current = -1;
    m_hovered = -1;
    updateGeometry();
    update();
}

int SegmentedControl::count() const
{
    return m_options.size();
}

QVariant SegmentedControl::currentValue() const
{
    return ((m_current >= 0) && (m_current < m_options.size())) ? m_options.at(m_current).value : QVariant();
}

void SegmentedControl::setCurrentValue(const QVariant &value)
{
    for (int i = 0; i < m_options.size(); ++i)
    {
        if (m_options.at(i).value == value)
        {
            setCurrentIndex(i);
            return;
        }
    }
}

int SegmentedControl::currentIndex() const
{
    return m_current;
}

void SegmentedControl::setCurrentIndex(const int index)
{
    if ((index < 0) || (index >= m_options.size()) || (index == m_current))
        return;

    m_current = index;
    update();
    emit valueChanged(m_options.at(index).value);
}

void SegmentedControl::setVariant(const Variant variant)
{
    m_variant = variant;
    setSizePolicy(((variant == Variant::Tabs) ? QSizePolicy::Expanding : QSizePolicy::Fixed), QSizePolicy::Fixed);
    updateGeometry();
    update();
}

void SegmentedControl::setSize(const Size size)
{
    m_size = size;
    updateGeometry();
    update();
}

QSize SegmentedControl::sizeHint() const
{
    const QFont font = textFont();
    int widest = 0;
    int total = 0;
    for (const Option &option : m_options)
    {
        const int width = std::max((MinimalTheme::textWidth(font, option.label) + (2 * segmentPadding())), MIN_SEGMENT_WIDTH);
        widest = std::max(widest, width);
        total += width;
    }
    if (m_variant == Variant::Tabs)
        total = widest * static_cast<int>(m_options.size());
    return {(total + (2 * TRACK_PADDING)), controlHeight()};
}

QSize SegmentedControl::minimumSizeHint() const
{
    if (m_variant == Variant::Tabs)
        return {((40 * static_cast<int>(m_options.size())) + (2 * TRACK_PADDING)), controlHeight()};
    return sizeHint();
}

void SegmentedControl::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(0.5);

    const QRectF track {rect()};
    const qreal trackRadius = track.height() / 2;
    painter.setPen(Qt::NoPen);
    painter.setBrush(MinimalTheme::color(MinimalTheme::Secondary));
    painter.drawRoundedRect(track, trackRadius, trackRadius);

    const QFont font = textFont();
    const QFontMetrics metrics {font};
    painter.setFont(font);

    const QList<QRectF> rects = segmentRects();
    for (int i = 0; i < rects.size(); ++i)
    {
        const QRectF &segment = rects.at(i);
        const bool selected = (i == m_current);
        if (selected)
        {
            const qreal radius = segment.height() / 2;
            painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
            painter.setBrush(MinimalTheme::color(MinimalTheme::Background));
            painter.drawRoundedRect(segment.adjusted(0.5, 0.5, -0.5, -0.5), (radius - 0.5), (radius - 0.5));
        }

        painter.setPen(MinimalTheme::color((selected || (i == m_hovered)) ? MinimalTheme::Foreground : MinimalTheme::MutedForeground));
        const QString label = metrics.elidedText(m_options.at(i).label, Qt::ElideRight, static_cast<int>(segment.width() - 8));
        painter.drawText(segment, Qt::AlignCenter, label);
    }

    if (hasFocus() && m_focusVisible)
    {
        painter.setOpacity(1);
        MinimalTheme::paintFocusRing(&painter, track, trackRadius);
    }
}

void SegmentedControl::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const int index = indexAt(event->position());
    if (index >= 0)
        setCurrentIndex(index);
}

void SegmentedControl::mouseMoveEvent(QMouseEvent *event)
{
    const int index = indexAt(event->position());
    if (index != m_hovered)
    {
        m_hovered = index;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void SegmentedControl::leaveEvent(QEvent *event)
{
    m_hovered = -1;
    update();
    QWidget::leaveEvent(event);
}

void SegmentedControl::keyPressEvent(QKeyEvent *event)
{
    const int last = static_cast<int>(m_options.size()) - 1;
    const bool rightToLeft = (layoutDirection() == Qt::RightToLeft);
    switch (event->key())
    {
    case Qt::Key_Left:
    case Qt::Key_Right:
        {
            const bool forward = ((event->key() == Qt::Key_Right) != rightToLeft);
            m_focusVisible = true;
            setCurrentIndex(std::clamp((m_current + (forward ? 1 : -1)), 0, last));
            update();
        }
        break;
    case Qt::Key_Home:
        setCurrentIndex(0);
        break;
    case Qt::Key_End:
        setCurrentIndex(last);
        break;
    default:
        QWidget::keyPressEvent(event);
        break;
    }
}

void SegmentedControl::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    update();
    QWidget::focusInEvent(event);
}

void SegmentedControl::focusOutEvent(QFocusEvent *event)
{
    update();
    QWidget::focusOutEvent(event);
}

int SegmentedControl::controlHeight() const
{
    return (m_size == Size::Medium) ? 40 : 32;
}

int SegmentedControl::segmentPadding() const
{
    return (m_size == Size::Medium) ? 16 : 12;
}

QFont SegmentedControl::textFont() const
{
    return MinimalTheme::font((m_size == Size::Medium) ? MinimalTheme::FontRole::Button : MinimalTheme::FontRole::ButtonSmall);
}

QList<QRectF> SegmentedControl::segmentRects() const
{
    QList<QRectF> result;
    if (m_options.isEmpty())
        return result;

    const qreal top = TRACK_PADDING;
    const qreal segmentHeight = height() - (2 * TRACK_PADDING);
    const qreal available = width() - (2 * TRACK_PADDING);
    const bool rightToLeft = (layoutDirection() == Qt::RightToLeft);

    QList<qreal> widths;
    if (m_variant == Variant::Tabs)
    {
        widths.fill((available / m_options.size()), m_options.size());
    }
    else
    {
        const QFont font = textFont();
        qreal total = 0;
        for (const Option &option : m_options)
        {
            widths.append(std::max((MinimalTheme::textWidth(font, option.label) + (2 * segmentPadding())), MIN_SEGMENT_WIDTH));
            total += widths.last();
        }
        // Shrink all parts by the same factor when there is not enough room.
        if (total > available)
        {
            for (qreal &width : widths)
                width *= (available / total);
        }
    }

    qreal x = TRACK_PADDING;
    for (const qreal width : asConst(widths))
    {
        result.append(rightToLeft ? QRectF((this->width() - x - width), top, width, segmentHeight) : QRectF(x, top, width, segmentHeight));
        x += width;
    }
    return result;
}

int SegmentedControl::indexAt(const QPointF &pos) const
{
    const QList<QRectF> rects = segmentRects();
    for (int i = 0; i < rects.size(); ++i)
    {
        if (rects.at(i).contains(pos))
            return i;
    }
    return -1;
}
