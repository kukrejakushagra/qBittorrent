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

#include "infotip.h"

#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

#include "base/global.h"
#include "gui/minimal/minimaltheme.h"

namespace
{
    const int ICON_SIZE = 16;
    // The widget is larger than the icon, so that it is easy to hit.
    const int SIDE = 22;
    // A longer tip wraps at this width, so that it reads as a short paragraph.
    const int MAX_TIP_WIDTH = 300;
}

InfoTip::InfoTip(const QString &text, QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::TabFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setText(text);
    MinimalTheme::follow(this);
}

QString InfoTip::text() const
{
    return m_text;
}

void InfoTip::setText(const QString &text)
{
    m_text = text;
    if (text.isEmpty())
    {
        setToolTip({});
    }
    else if (QFontMetrics(QToolTip::font()).horizontalAdvance(text) <= MAX_TIP_WIDTH)
    {
        setToolTip(u"<p style=\"white-space:nowrap\">%1</p>"_s.arg(text.toHtmlEscaped()));
    }
    else
    {
        // Without a set width, Qt wraps rich text tips into narrow lines.
        setToolTip(u"<table width=\"%1\" cellspacing=\"0\" cellpadding=\"0\"><tr><td>%2</td></tr></table>"_s
                .arg(QString::number(MAX_TIP_WIDTH), text.toHtmlEscaped()));
    }
    setAccessibleName(tr("More information"));
    setAccessibleDescription(text);
}

QSize InfoTip::sizeHint() const
{
    return {SIDE, SIDE};
}

void InfoTip::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF iconRect {((width() - ICON_SIZE) / 2.0), ((height() - ICON_SIZE) / 2.0), ICON_SIZE, ICON_SIZE};
    const QColor color = MinimalTheme::color(m_hovered ? MinimalTheme::Foreground : MinimalTheme::MutedForeground);
    MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::Info, iconRect, color);
    if (m_keyboardFocus && hasFocus())
        MinimalTheme::paintFocusRing(&painter, QRectF(rect()).adjusted(1, 1, -1, -1), (SIDE / 2.0));
}

void InfoTip::enterEvent(QEnterEvent *event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void InfoTip::leaveEvent(QEvent *event)
{
    m_hovered = false;
    update();
    QWidget::leaveEvent(event);
}

void InfoTip::mousePressEvent(QMouseEvent *event)
{
    // The click must not reach a row that toggles a check box.
    event->accept();
    if (event->button() == Qt::LeftButton)
        showTip();
}

void InfoTip::keyPressEvent(QKeyEvent *event)
{
    switch (event->key())
    {
    case Qt::Key_Space:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        showTip();
        event->accept();
        return;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
}

void InfoTip::focusInEvent(QFocusEvent *event)
{
    m_keyboardFocus = MinimalTheme::isKeyboardFocus(event->reason(), m_keyboardFocus);
    update();
    QWidget::focusInEvent(event);
}

void InfoTip::focusOutEvent(QFocusEvent *event)
{
    QToolTip::hideText();
    update();
    QWidget::focusOutEvent(event);
}

void InfoTip::showTip()
{
    QToolTip::showText(mapToGlobal(QPoint(0, height())), toolTip(), this, rect());
}
