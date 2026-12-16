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

#include "themedlabel.h"

#include <QPainter>
#include <QPalette>

#include "gui/minimal/minimalutils.h"

ThemedLabel::ThemedLabel(QWidget *parent)
    : ThemedLabel({}, MinimalTheme::FontRole::Body, MinimalTheme::Foreground, parent)
{
}

ThemedLabel::ThemedLabel(const QString &text, const MinimalTheme::FontRole role, const MinimalTheme::Token color, QWidget *parent)
    : QLabel(text, parent)
    , m_role {role}
    , m_token {color}
{
    setTextFormat(Qt::PlainText);
    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, this, &ThemedLabel::applyTheme);
    applyTheme();
}

void ThemedLabel::setFontRole(const MinimalTheme::FontRole role, const bool tabularFigures)
{
    m_role = role;
    m_tabularFigures = tabularFigures;
    applyTheme();
}

void ThemedLabel::setColorToken(const MinimalTheme::Token token, const qreal alpha)
{
    m_token = token;
    m_alpha = alpha;
    applyTheme();
}

void ThemedLabel::applyTheme()
{
    setFont(MinimalTheme::font(m_role, m_tabularFigures));

    QPalette newPalette = palette();
    newPalette.setColor(QPalette::WindowText, MinimalTheme::color(m_token, m_alpha));
    setPalette(newPalette);
}

void ThemedLabel::paintEvent(QPaintEvent *event)
{
    const QString content = text();
    const bool hasArrow = content.contains(MinimalUtils::DOWN_ARROW) || content.contains(MinimalUtils::UP_ARROW);
    if (!hasArrow || wordWrap() || content.contains(u'\n'))
    {
        QLabel::paintEvent(event);
        return;
    }

    QPainter painter {this};
    painter.setFont(font());
    painter.setPen(palette().color(QPalette::WindowText));
    const QRect area = contentsRect().marginsRemoved(QMargins(margin(), margin(), margin(), margin()));
    MinimalTheme::paintSpeedText(&painter, QRectF(area), alignment(), content);
}
