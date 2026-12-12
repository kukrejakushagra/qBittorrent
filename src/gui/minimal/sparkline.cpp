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

#include "sparkline.h"

#include <algorithm>

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

void paintSparkline(QPainter *painter, const QRectF &rect, const QList<qint64> &values, const QColor &color, const bool area)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    // 1 px of room on each side, so that the line is not cut at the edges
    const QRectF plot = rect.adjusted(1, 1.5, -1, -1.5);
    const qint64 maxValue = values.isEmpty() ? 0 : *std::max_element(values.cbegin(), values.cend());
    if ((maxValue <= 0) || (values.size() < 2))
    {
        painter->setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1.5, Qt::SolidLine, Qt::RoundCap));
        painter->drawLine(QPointF(plot.left(), plot.bottom()), QPointF(plot.right(), plot.bottom()));
        painter->restore();
        return;
    }

    QPolygonF points;
    points.reserve(values.size());
    const qreal step = plot.width() / (values.size() - 1);
    for (qsizetype i = 0; i < values.size(); ++i)
    {
        const qreal share = static_cast<qreal>(std::max<qint64>(values.at(i), 0)) / maxValue;
        points.append(QPointF((plot.left() + (i * step)), (plot.bottom() - (share * plot.height()))));
    }

    if (area)
    {
        QPainterPath fill;
        fill.moveTo(plot.left(), plot.bottom());
        for (const QPointF &point : points)
            fill.lineTo(point);
        fill.lineTo(plot.right(), plot.bottom());
        fill.closeSubpath();
        QColor fillColor = color;
        fillColor.setAlphaF(0.16F);
        painter->fillPath(fill, fillColor);
    }

    painter->setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPolyline(points);
    painter->restore();
}

Sparkline::Sparkline(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

void Sparkline::setValues(const QList<qint64> &values)
{
    m_values = values;
    update();
}

void Sparkline::setColorToken(const MinimalTheme::Token token)
{
    m_token = token;
    update();
}

QSize Sparkline::sizeHint() const
{
    return {72, 24};
}

QSize Sparkline::minimumSizeHint() const
{
    return sizeHint();
}

void Sparkline::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    paintSparkline(&painter, QRectF(rect()), m_values, MinimalTheme::color(m_token));
}
