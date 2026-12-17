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

#include "elidedlabel.h"

#include <QFontMetrics>
#include <QPainter>

ElidedLabel::ElidedLabel(const MinimalTheme::FontRole role, const MinimalTheme::Token color, QWidget *parent)
    : QWidget(parent)
    , m_role {role}
    , m_token {color}
{
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

QString ElidedLabel::text() const
{
    return m_text;
}

void ElidedLabel::setText(const QString &text)
{
    if (text == m_text)
        return;

    m_text = text;
    setToolTip(text);
    setAccessibleName(text);
    updateGeometry();
    update();
}

QSize ElidedLabel::sizeHint() const
{
    const QFont font = MinimalTheme::font(m_role);
    return {MinimalTheme::textWidth(font, m_text), QFontMetrics(font).height()};
}

QSize ElidedLabel::minimumSizeHint() const
{
    return {0, sizeHint().height()};
}

void ElidedLabel::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    const QFont font = MinimalTheme::font(m_role);
    painter.setFont(font);
    painter.setPen(MinimalTheme::color(m_token));
    painter.drawText(rect(), (Qt::AlignLeft | Qt::AlignVCenter), QFontMetrics(font).elidedText(m_text, Qt::ElideMiddle, width()));
}
