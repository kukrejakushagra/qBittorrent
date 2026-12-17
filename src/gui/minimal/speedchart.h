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

#pragma once

#include <QtTypes>
#include <QList>
#include <QRectF>
#include <QWidget>

#include "speedtimeline.h"

// The speed graph of the details: a download line and an upload line, a legend with an arrow icon
// before each value, and the value under the mouse pointer. Over the last minute the legend shows the
// current speeds; over longer ranges it shows the averages, marked "avg".
class SpeedChart final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SpeedChart)

public:
    explicit SpeedChart(QWidget *parent = nullptr);

    // Values in bytes per second, one per second, oldest first. Both lists should have the same length.
    void setSeries(const QList<qint64> &download, const QList<qint64> &upload);
    // The speeds over a range of a torrent's history.
    void setSeries(const SpeedTimeline::Series &series, SpeedTimeline::Range range);
    // A lower graph, for the overview above the tabs.
    void setCompact(bool compact);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    QRectF plotRect() const;
    int sampleAt(qreal x) const;
    void updateDescription();

    QString startLabel() const;
    QString pointLabel(int index) const;

    QList<qint64> m_download;
    QList<qint64> m_upload;
    SpeedTimeline::Range m_range = SpeedTimeline::Range::LastMinute;
    qint64 m_firstTime = 0;
    qint64 m_pointSeconds = 1;
    bool m_compact = false;
    int m_hovered = -1;
    // where paintEvent() put the legend items, for their tool tips
    QRectF m_downloadLegend;
    QRectF m_uploadLegend;
};
