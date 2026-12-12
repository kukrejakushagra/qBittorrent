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

#include "cardframe.h"

#include <QChildEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

// Lies over all children of the card and paints the corners and the border.
class CardFrame::Overlay final : public QWidget
{
public:
    explicit Overlay(CardFrame *card)
        : QWidget(card)
        , m_card {card}
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }

protected:
    void paintEvent([[maybe_unused]] QPaintEvent *event) override
    {
        QPainter painter {this};
        painter.setRenderHint(QPainter::Antialiasing);

        const QRectF area {rect()};
        const qreal radius = m_card->m_radius;
        QPainterPath corners;
        corners.addRect(area);
        corners.addRoundedRect(area, radius, radius);
        painter.fillPath(corners, MinimalTheme::color(m_card->m_outer));

        if (m_card->m_borderVisible)
        {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
            painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), (radius - 0.5), (radius - 0.5));
        }
    }

private:
    CardFrame *m_card = nullptr;
};

CardFrame::CardFrame(const int radius, QWidget *parent)
    : QWidget(parent)
    , m_radius {radius}
{
    m_overlay = new Overlay(this);
    MinimalTheme::follow(this);
    MinimalTheme::follow(m_overlay);
}

int CardFrame::radius() const
{
    return m_radius;
}

void CardFrame::setRadius(const int radius)
{
    m_radius = radius;
    update();
}

void CardFrame::setFillToken(const MinimalTheme::Token token)
{
    m_fill = token;
    update();
}

void CardFrame::setOuterToken(const MinimalTheme::Token token)
{
    m_outer = token;
    update();
}

void CardFrame::setBorderVisible(const bool visible)
{
    m_borderVisible = visible;
    update();
}

void CardFrame::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.fillRect(rect(), MinimalTheme::color(m_fill));
}

void CardFrame::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_overlay->setGeometry(rect());
    m_overlay->raise();
}

void CardFrame::childEvent(QChildEvent *event)
{
    QWidget::childEvent(event);
    // Keep the overlay above children that are added later.
    if (m_overlay && event->added() && (event->child() != m_overlay))
        m_overlay->raise();
}
