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

#include "speedchart.h"

#include <algorithm>
#include <cmath>

#include <QDate>
#include <QDateTime>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QToolTip>

#include "base/global.h"
#include "minimaltheme.h"
#include "minimalutils.h"

namespace
{
    const int LEGEND_HEIGHT = 16;
    const int LEGEND_ICON_SIZE = 14;
    const int LEGEND_GAP = 8;
    const int AXIS_HEIGHT = 16;
    const int AXIS_GAP = 2;
    const int SCALE_GAP = 8;

    // The top of the scale: the smallest "round" speed that is not below the fastest sample.
    qint64 niceMaximum(const qint64 value)
    {
        const qint64 floor = 10 * 1024;  // an idle torrent still gets a scale
        if (value <= floor)
            return floor;

        qint64 unit = 1024;
        while ((value / unit) >= 1000)
            unit *= 1024;
        const qreal amount = static_cast<qreal>(value) / unit;
        for (const int step : {1, 2, 4, 5, 10, 20, 40, 50, 100, 200, 400, 500, 1000})
        {
            if (amount <= step)
                return step * unit;
        }
        return 1024 * unit;
    }

    qint64 mean(const QList<qint64> &values)
    {
        if (values.isEmpty())
            return 0;

        qint64 sum = 0;
        for (const qint64 value : values)
            sum += value;
        return sum / values.size();
    }

    QPolygonF linePoints(const QList<qint64> &values, const QRectF &plot, const qint64 maximum)
    {
        QPolygonF points;
        if (values.size() < 2)
            return points;

        points.reserve(values.size());
        const qreal step = plot.width() / (values.size() - 1);
        for (qsizetype i = 0; i < values.size(); ++i)
        {
            const qreal share = std::clamp((static_cast<qreal>(values.at(i)) / maximum), 0.0, 1.0);
            points.append(QPointF((plot.left() + (i * step)), (plot.bottom() - (share * plot.height()))));
        }
        return points;
    }
}

SpeedChart::SpeedChart(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMouseTracking(true);
    setAccessibleName(tr("Download and upload speed over the last minute"));
    MinimalTheme::follow(this);
}

void SpeedChart::setSeries(const QList<qint64> &download, const QList<qint64> &upload)
{
    SpeedTimeline::Series series;
    series.download = download;
    series.upload = upload;
    series.pointSeconds = 1;
    series.firstTime = QDateTime::currentSecsSinceEpoch() - download.size() + 1;
    setSeries(series, SpeedTimeline::Range::LastMinute);
}

void SpeedChart::setSeries(const SpeedTimeline::Series &series, const SpeedTimeline::Range range)
{
    m_download = series.download;
    m_upload = series.upload;
    // One point is a flat line.
    if (m_download.size() == 1)
        m_download.append(m_download.first());
    if (m_upload.size() == 1)
        m_upload.append(m_upload.first());
    m_range = range;
    m_firstTime = series.firstTime;
    m_pointSeconds = std::max<qint64>(1, series.pointSeconds);
    if (m_hovered >= m_download.size())
        m_hovered = -1;
    updateDescription();
    update();
}

void SpeedChart::setCompact(const bool compact)
{
    if (compact == m_compact)
        return;

    m_compact = compact;
    updateGeometry();
    update();
}

QSize SpeedChart::sizeHint() const
{
    return {320, (m_compact ? 100 : 128)};
}

QSize SpeedChart::minimumSizeHint() const
{
    return {200, (m_compact ? 84 : 88)};
}

void SpeedChart::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);

    const QColor downloadColor = MinimalTheme::color(MinimalTheme::Brand);
    const QColor uploadColor = MinimalTheme::color(MinimalTheme::Warning);
    const QColor mutedColor = MinimalTheme::color(MinimalTheme::MutedForeground);
    const QColor textColor = MinimalTheme::color(MinimalTheme::Foreground);
    const QFont smallFont = MinimalTheme::font(MinimalTheme::FontRole::Small, true);

    const bool hasHover = (m_hovered >= 0) && (m_hovered < m_download.size());
    // Over a longer range, the legend shows the averages, except for the point under the mouse pointer.
    const bool showsAverage = !hasHover && (m_range != SpeedTimeline::Range::LastMinute);
    const qsizetype shown = hasHover ? m_hovered : (m_download.size() - 1);
    const qint64 downloadValue = showsAverage ? mean(m_download) : m_download.value(shown);
    const qint64 uploadValue = showsAverage ? mean(m_upload) : m_upload.value(shown);

    // legend: the arrow of each direction and its value. The colours of the arrows are those of the lines.
    QFont valueFont = MinimalTheme::font(MinimalTheme::FontRole::SmallMedium, true);
    valueFont.setWeight(QFont::DemiBold);
    qreal x = 0;
    const auto paintLegendItem = [&](const bool upload, const qint64 value) -> QRectF
    {
        const qreal start = x;
        MinimalTheme::paintSpeedArrow(&painter, upload, QRectF(x, ((LEGEND_HEIGHT - LEGEND_ICON_SIZE) / 2.0), LEGEND_ICON_SIZE, LEGEND_ICON_SIZE));
        x += LEGEND_ICON_SIZE + 3;

        const QString valueText = MinimalUtils::formatSpeed(value);
        painter.setFont(valueFont);
        painter.setPen(textColor);
        const int valueWidth = MinimalTheme::textWidth(valueFont, valueText);
        painter.drawText(QRectF(x, 0, valueWidth, LEGEND_HEIGHT), (Qt::AlignLeft | Qt::AlignVCenter), valueText);
        x += valueWidth;
        if (showsAverage)
        {
            const QString averageText = u' ' + tr("avg", "average");
            painter.setFont(smallFont);
            painter.setPen(mutedColor);
            const int averageWidth = MinimalTheme::textWidth(smallFont, averageText);
            painter.drawText(QRectF(x, 0, averageWidth, LEGEND_HEIGHT), (Qt::AlignLeft | Qt::AlignVCenter), averageText);
            x += averageWidth;
        }
        const QRectF item {start, 0, (x - start), static_cast<qreal>(LEGEND_HEIGHT)};
        x += 16;
        return item;
    };
    m_downloadLegend = paintLegendItem(false, downloadValue);
    m_uploadLegend = paintLegendItem(true, uploadValue);

    if (hasHover)
    {
        const QString when = pointLabel(m_hovered);
        painter.setFont(smallFont);
        painter.setPen(mutedColor);
        painter.drawText(QRectF(x, 0, (width() - x), LEGEND_HEIGHT), (Qt::AlignRight | Qt::AlignVCenter), when);
    }

    // scale and grid
    const QRectF plot = plotRect();
    const qint64 fastest = std::max((m_download.isEmpty() ? 0 : *std::max_element(m_download.cbegin(), m_download.cend()))
            , (m_upload.isEmpty() ? 0 : *std::max_element(m_upload.cbegin(), m_upload.cend())));
    const qint64 maximum = niceMaximum(fastest);

    painter.setFont(smallFont);
    for (int i = 0; i <= 2; ++i)
    {
        const qreal y = plot.top() + ((plot.height() * i) / 2);
        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
        painter.drawLine(QPointF(plot.left(), (std::floor(y) + 0.5)), QPointF(plot.right(), (std::floor(y) + 0.5)));

        const QString label = (i == 2) ? u"0"_s : MinimalUtils::formatSpeed(maximum / (i + 1));
        painter.setPen(mutedColor);
        const QRectF labelRect {0, (y - 8), (plot.left() - SCALE_GAP), 16};
        painter.drawText(labelRect, (Qt::AlignRight | Qt::AlignVCenter), label);
    }

    // time axis
    const QRectF axisRect {plot.left(), (plot.bottom() + AXIS_GAP), plot.width(), AXIS_HEIGHT};
    painter.setPen(mutedColor);
    painter.drawText(axisRect, (Qt::AlignLeft | Qt::AlignVCenter), startLabel());
    painter.drawText(axisRect, (Qt::AlignRight | Qt::AlignVCenter), tr("now"));

    // lines
    const QPolygonF downloadPoints = linePoints(m_download, plot, maximum);
    const QPolygonF uploadPoints = linePoints(m_upload, plot, maximum);

    if (!downloadPoints.isEmpty())
    {
        QPainterPath fill;
        fill.moveTo(plot.left(), plot.bottom());
        for (const QPointF &point : downloadPoints)
            fill.lineTo(point);
        fill.lineTo(plot.right(), plot.bottom());
        fill.closeSubpath();
        QColor fillColor = downloadColor;
        fillColor.setAlphaF(0.14F);
        painter.fillPath(fill, fillColor);
    }

    painter.setBrush(Qt::NoBrush);
    painter.setClipRect(plot.adjusted(-1, -2, 1, 2));
    if (!uploadPoints.isEmpty())
    {
        painter.setPen(QPen(uploadColor, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(uploadPoints);
    }
    if (!downloadPoints.isEmpty())
    {
        painter.setPen(QPen(downloadColor, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(downloadPoints);
    }
    painter.setClipping(false);

    // the sample under the mouse pointer
    if (hasHover && (m_hovered < downloadPoints.size()))
    {
        const QPointF downloadPoint = downloadPoints.at(m_hovered);
        painter.setPen(QPen(mutedColor, 1));
        painter.drawLine(QPointF((std::floor(downloadPoint.x()) + 0.5), plot.top()), QPointF((std::floor(downloadPoint.x()) + 0.5), plot.bottom()));

        painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Background), 1.5));
        if (m_hovered < uploadPoints.size())
        {
            painter.setBrush(uploadColor);
            painter.drawEllipse(uploadPoints.at(m_hovered), 3.5, 3.5);
        }
        painter.setBrush(downloadColor);
        painter.drawEllipse(downloadPoint, 3.5, 3.5);
    }
}

void SpeedChart::mouseMoveEvent(QMouseEvent *event)
{
    const int sample = sampleAt(event->position().x());
    if (sample != m_hovered)
    {
        m_hovered = sample;
        update();
    }
}

bool SpeedChart::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip)
    {
        // The legend has icons instead of words, so it names them when the mouse pointer rests on it.
        const auto *helpEvent = static_cast<QHelpEvent *>(event);
        QString text;
        const bool isAverage = (m_range != SpeedTimeline::Range::LastMinute) && (m_hovered < 0);
        if (m_downloadLegend.contains(helpEvent->pos()))
            text = isAverage ? tr("Average download speed") : tr("Download speed");
        else if (m_uploadLegend.contains(helpEvent->pos()))
            text = isAverage ? tr("Average upload speed") : tr("Upload speed");
        if (text.isEmpty())
            QToolTip::hideText();
        else
            QToolTip::showText(helpEvent->globalPos(), text, this);
        return true;
    }
    return QWidget::event(event);
}

void SpeedChart::leaveEvent([[maybe_unused]] QEvent *event)
{
    if (m_hovered >= 0)
    {
        m_hovered = -1;
        update();
    }
}

QRectF SpeedChart::plotRect() const
{
    const QFont font = MinimalTheme::font(MinimalTheme::FontRole::Small, true);
    // the widest label the scale can show
    const int scaleWidth = MinimalTheme::textWidth(font, MinimalUtils::formatSpeed(888 * 1024)) + SCALE_GAP;
    const qreal top = LEGEND_HEIGHT + LEGEND_GAP;
    const qreal bottom = height() - AXIS_HEIGHT - AXIS_GAP;
    return {static_cast<qreal>(scaleWidth), top, static_cast<qreal>(std::max((width() - scaleWidth - 1), 10)), std::max((bottom - top), 10.0)};
}

int SpeedChart::sampleAt(const qreal x) const
{
    if (m_download.size() < 2)
        return -1;

    const QRectF plot = plotRect();
    if ((x < (plot.left() - 4)) || (x > (plot.right() + 4)))
        return -1;

    const qreal step = plot.width() / (m_download.size() - 1);
    const int sample = static_cast<int>(std::lround((x - plot.left()) / step));
    return std::clamp(sample, 0, static_cast<int>(m_download.size() - 1));
}

QString SpeedChart::startLabel() const
{
    switch (m_range)
    {
    case SpeedTimeline::Range::LastMinute:
        return tr("1 min ago");
    case SpeedTimeline::Range::LastHour:
        return tr("1 hour ago");
    case SpeedTimeline::Range::SinceAdded:
        break;
    }
    return MinimalUtils::formatDateTime(QDateTime::fromSecsSinceEpoch(m_firstTime), QDate::currentDate());
}

QString SpeedChart::pointLabel(const int index) const
{
    const qsizetype pointsAgo = m_download.size() - 1 - index;
    if (pointsAgo == 0)
        return tr("now");

    switch (m_range)
    {
    case SpeedTimeline::Range::LastMinute:
        return tr("%1 s ago").arg(pointsAgo);
    case SpeedTimeline::Range::LastHour:
        return tr("%1 min ago").arg(pointsAgo);
    case SpeedTimeline::Range::SinceAdded:
        break;
    }
    return MinimalUtils::formatDateTime(QDateTime::fromSecsSinceEpoch(m_firstTime + (index * m_pointSeconds)), QDate::currentDate());
}

void SpeedChart::updateDescription()
{
    switch (m_range)
    {
    case SpeedTimeline::Range::LastMinute:
        setAccessibleName(tr("Download and upload speed over the last minute"));
        break;
    case SpeedTimeline::Range::LastHour:
        setAccessibleName(tr("Download and upload speed over the last hour"));
        break;
    case SpeedTimeline::Range::SinceAdded:
        setAccessibleName(tr("Download and upload speed since the torrent was added"));
        break;
    }

    if (m_range == SpeedTimeline::Range::LastMinute)
    {
        setAccessibleDescription(tr("Download speed %1, upload speed %2")
                .arg(MinimalUtils::formatSpeed(m_download.isEmpty() ? 0 : m_download.constLast())
                    , MinimalUtils::formatSpeed(m_upload.isEmpty() ? 0 : m_upload.constLast())));
    }
    else
    {
        setAccessibleDescription(tr("Average download speed %1, average upload speed %2")
                .arg(MinimalUtils::formatSpeed(mean(m_download)), MinimalUtils::formatSpeed(mean(m_upload))));
    }
}
