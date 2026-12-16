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

#include "floatingactionbutton.h"

#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>

namespace
{
    const int HEIGHT = 56;
    const int ICON_SIZE = 24;
    const qreal ICON_STROKE = 2;
    // the extended button: space before the icon, between the icon and the text, and after the text
    const int EXTENDED_LEFT = 18;
    const int EXTENDED_GAP = 10;
    const int EXTENDED_RIGHT = 24;
}

// Paints the shadow of the button. It is a sibling under the button, so the shadow can reach out
// of the button, and it lets clicks through to the widgets under it.
class FloatingActionButton::Shadow final : public QWidget
{
public:
    explicit Shadow(QWidget *parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        MinimalTheme::follow(this);
    }

protected:
    void paintEvent([[maybe_unused]] QPaintEvent *event) override
    {
        QPainter painter {this};
        const QRectF button = QRectF(rect()).adjusted(MinimalTheme::SHADOW_SPREAD, MinimalTheme::SHADOW_SPREAD
                , -MinimalTheme::SHADOW_SPREAD, -(MinimalTheme::SHADOW_SPREAD + MinimalTheme::SHADOW_OFFSET));
        MinimalTheme::paintShadow(&painter, button, (button.height() / 2));
    }
};

FloatingActionButton::FloatingActionButton(const QString &text, QWidget *parent)
    : QAbstractButton(parent)
{
    Q_ASSERT(parent);

    m_shadow = new Shadow(parent);
    setText(text);
    setAccessibleName(text);
    setToolTip(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    resize(sizeHint());
    parent->installEventFilter(this);
    MinimalTheme::follow(this);
}

void FloatingActionButton::setAnchor(QWidget *anchor, const int margin)
{
    if (m_anchor)
        m_anchor->removeEventFilter(this);
    m_anchor = anchor;
    m_margin = margin;
    if (m_anchor)
        m_anchor->installEventFilter(this);
    reposition();
}

bool FloatingActionButton::isExtended() const
{
    return m_extended;
}

void FloatingActionButton::setExtended(const bool extended)
{
    if (extended == m_extended)
        return;

    m_extended = extended;
    updateGeometry();
    resize(sizeHint());
    reposition();
    update();
}

bool FloatingActionButton::isOpen() const
{
    return m_open;
}

void FloatingActionButton::setOpen(const bool open)
{
    m_open = open;
    update();
}

bool FloatingActionButton::isFocusRingVisible() const
{
    return hasFocus() && m_focusVisible;
}

QSize FloatingActionButton::sizeHint() const
{
    if (!m_extended)
        return {HEIGHT, HEIGHT};

    const int textWidth = MinimalTheme::textWidth(MinimalTheme::font(MinimalTheme::FontRole::Button), text());
    return {(EXTENDED_LEFT + ICON_SIZE + EXTENDED_GAP + textWidth + EXTENDED_RIGHT), HEIGHT};
}

QSize FloatingActionButton::minimumSizeHint() const
{
    return sizeHint();
}

bool FloatingActionButton::hitButton(const QPoint &pos) const
{
    const qreal radius = height() / 2.0;
    QPainterPath shape;
    shape.addRoundedRect(QRectF(rect()), radius, radius);
    return shape.contains(QPointF(pos));
}

bool FloatingActionButton::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == m_anchor) || (watched == parent()))
    {
        switch (event->type())
        {
        case QEvent::Move:
        case QEvent::Resize:
        case QEvent::Show:
            reposition();
            break;
        default:
            break;
        }
    }
    return QAbstractButton::eventFilter(watched, event);
}

void FloatingActionButton::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);

    const bool hovered = underMouse();
    const bool pressed = isDown();
    const qreal shade = pressed ? 0.2 : (hovered ? 0.1 : 0);

    const QRectF area {rect()};
    const qreal radius = area.height() / 2;
    painter.setPen(Qt::NoPen);
    painter.setBrush(MinimalTheme::mix(MinimalTheme::Brand, MinimalTheme::Background, shade));
    painter.drawRoundedRect(area, radius, radius);

    const QColor foreground = MinimalTheme::color(MinimalTheme::BrandForeground);
    const MinimalTheme::Icon icon = m_open ? MinimalTheme::Icon::Close : MinimalTheme::Icon::Plus;
    const qreal iconTop = (height() - ICON_SIZE) / 2.0;
    if (m_extended)
    {
        MinimalTheme::paintIcon(&painter, icon, QRectF(EXTENDED_LEFT, iconTop, ICON_SIZE, ICON_SIZE), foreground, ICON_STROKE);
        const qreal textLeft = EXTENDED_LEFT + ICON_SIZE + EXTENDED_GAP;
        painter.setFont(MinimalTheme::font(MinimalTheme::FontRole::Button));
        painter.setPen(foreground);
        painter.drawText(QRectF(textLeft, 0, (width() - textLeft), height()), (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine), text());
    }
    else
    {
        MinimalTheme::paintIcon(&painter, icon, QRectF(((width() - ICON_SIZE) / 2.0), iconTop, ICON_SIZE, ICON_SIZE), foreground, ICON_STROKE);
    }

    if (hasFocus() && m_focusVisible)
        MinimalTheme::paintFocusRing(&painter, area, radius, true);
}

void FloatingActionButton::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractButton::focusInEvent(event);
}

void FloatingActionButton::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        click();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}

void FloatingActionButton::moveEvent(QMoveEvent *event)
{
    QAbstractButton::moveEvent(event);
    syncShadow();
}

void FloatingActionButton::resizeEvent(QResizeEvent *event)
{
    QAbstractButton::resizeEvent(event);
    syncShadow();
}

void FloatingActionButton::showEvent(QShowEvent *event)
{
    QAbstractButton::showEvent(event);
    reposition();
    syncShadow();
}

void FloatingActionButton::hideEvent(QHideEvent *event)
{
    QAbstractButton::hideEvent(event);
    m_shadow->hide();
}

void FloatingActionButton::reposition()
{
    if (!m_anchor || !parentWidget())
        return;

    const QPoint bottomRight = m_anchor->mapTo(parentWidget(), QPoint(m_anchor->width(), m_anchor->height()));
    move((bottomRight.x() - m_margin - width()), (bottomRight.y() - m_margin - height()));
}

void FloatingActionButton::syncShadow()
{
    m_shadow->setGeometry(geometry().adjusted(-MinimalTheme::SHADOW_SPREAD, -MinimalTheme::SHADOW_SPREAD
            , MinimalTheme::SHADOW_SPREAD, (MinimalTheme::SHADOW_SPREAD + MinimalTheme::SHADOW_OFFSET)));
    m_shadow->setVisible(isVisible());
    m_shadow->stackUnder(this);
}
