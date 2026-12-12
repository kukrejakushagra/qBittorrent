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

#include <QWidget>

class QPainter;
class QRectF;
class QTimer;

enum class ProgressTone
{
    Brand,
    Success,
    Warning,
    Danger,
    Muted
};

// Paints a thin progress bar with round ends into `rect`. `value` is 0..100.
// Item delegates use this function, so that rows and widgets look the same.
void paintThinProgressBar(QPainter *painter, const QRectF &rect, qreal value, ProgressTone tone = ProgressTone::Brand);
// The same bar for work of unknown length. `phase` runs from 0 to 1 and then starts again.
void paintBusyProgressBar(QPainter *painter, const QRectF &rect, qreal phase, ProgressTone tone = ProgressTone::Brand);

// A thin progress bar, 6 px high (rows) or 4 px high (mini view).
class ThinProgressBar final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ThinProgressBar)

public:
    using Tone = ProgressTone;

    explicit ThinProgressBar(QWidget *parent = nullptr);

    qreal value() const;
    // 0..100
    void setValue(qreal value);
    void setTone(Tone tone);
    // 6 (default) or 4
    void setBarHeight(int height);
    // Shows a moving piece instead of the value.
    void setIndeterminate(bool indeterminate);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void updateTimer();

    qreal m_value = 0;
    Tone m_tone = Tone::Brand;
    int m_barHeight = 6;
    bool m_indeterminate = false;
    qreal m_phase = 0.35;
    QTimer *m_timer = nullptr;
};
