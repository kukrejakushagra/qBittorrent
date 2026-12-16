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

#include "pillbutton.h"

#include <algorithm>

#include <QFocusEvent>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QPainter>
#include <QPen>

namespace
{
    const int ICON_SIZE = 16;
    const int ICON_GAP = 8;
}

PillButton::PillButton(QWidget *parent)
    : PillButton({}, Variant::Primary, parent)
{
}

PillButton::PillButton(const QString &text, const Variant variant, QWidget *parent)
    : QAbstractButton(parent)
    , m_variant {variant}
{
    setText(text);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    MinimalTheme::follow(this);
}

PillButton::Variant PillButton::variant() const
{
    return m_variant;
}

void PillButton::setVariant(const Variant variant)
{
    m_variant = variant;
    update();
}

void PillButton::setSize(const Size size)
{
    m_size = size;
    updateGeometry();
    update();
}

void PillButton::setLeadingIcon(const MinimalTheme::Icon icon)
{
    m_icon = icon;
    updateGeometry();
    update();
}

void PillButton::setDanger(const bool danger)
{
    m_danger = danger;
    update();
}

void PillButton::setFocusRingVisible(const bool visible)
{
    m_focusVisible = visible;
    update();
}

QSize PillButton::sizeHint() const
{
    int width = MinimalTheme::textWidth(textFont(), text()) + (2 * horizontalPadding());
    if (m_icon != MinimalTheme::Icon::None)
        width += ICON_SIZE + (text().isEmpty() ? 0 : ICON_GAP);
    return {width, controlHeight()};
}

QSize PillButton::minimumSizeHint() const
{
    return sizeHint();
}

void PillButton::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    if (!isEnabled())
        painter.setOpacity(0.5);

    const bool hovered = isEnabled() && underMouse();
    const bool pressed = isEnabled() && isDown();
    const qreal shade = pressed ? 0.2 : (hovered ? 0.1 : 0);

    QColor background {Qt::transparent};
    QColor foreground;
    QColor border;
    bool filled = false;
    switch (m_variant)
    {
    case Variant::Primary:
        background = MinimalTheme::mix(MinimalTheme::Primary, MinimalTheme::Background, shade);
        foreground = MinimalTheme::color(MinimalTheme::PrimaryForeground);
        filled = true;
        break;
    case Variant::Destructive:
        background = MinimalTheme::mix(MinimalTheme::Destructive, MinimalTheme::Background, shade);
        foreground = MinimalTheme::color(MinimalTheme::DestructiveForeground);
        filled = true;
        break;
    case Variant::Brand:
        background = MinimalTheme::mix(MinimalTheme::Brand, MinimalTheme::Background, shade);
        foreground = MinimalTheme::color(MinimalTheme::BrandForeground);
        filled = true;
        break;
    case Variant::Text:
        foreground = MinimalTheme::color(MinimalTheme::Brand);
        if (pressed || hovered)
            background = pressed ? MinimalTheme::mix(MinimalTheme::BrandSoft, MinimalTheme::Foreground, 0.06) : MinimalTheme::color(MinimalTheme::BrandSoft);
        break;
    case Variant::Outline:
    case Variant::Ghost:
        foreground = MinimalTheme::color(m_danger ? MinimalTheme::DestructiveText : MinimalTheme::Foreground);
        if (m_variant == Variant::Outline)
        {
            background = MinimalTheme::color(MinimalTheme::Background);
            border = m_danger ? MinimalTheme::mix(MinimalTheme::DestructiveText, MinimalTheme::Background, 0.55)
                    : MinimalTheme::color(MinimalTheme::Border);
        }
        if (pressed || hovered)
        {
            const MinimalTheme::Token hoverToken = m_danger ? MinimalTheme::DestructiveSoft : MinimalTheme::Accent;
            background = pressed ? MinimalTheme::mix(hoverToken, MinimalTheme::Foreground, 0.06) : MinimalTheme::color(hoverToken);
        }
        break;
    }

    const QRectF area {rect()};
    const qreal radius = area.height() / 2;
    painter.setBrush(background);
    if (border.isValid())
    {
        painter.setPen(QPen(border, 1));
        painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), (radius - 0.5), (radius - 0.5));
    }
    else
    {
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(area, radius, radius);
    }

    const QFont font = textFont();
    const QFontMetrics metrics {font};
    const bool hasIcon = (m_icon != MinimalTheme::Icon::None);
    const int iconSpace = hasIcon ? (ICON_SIZE + (text().isEmpty() ? 0 : ICON_GAP)) : 0;
    const int available = width() - (2 * horizontalPadding()) - iconSpace;
    const QString shownText = (MinimalTheme::textWidth(font, text()) <= available)
            ? text() : metrics.elidedText(text(), Qt::ElideRight, std::max(available, 0));
    const int contentWidth = iconSpace + MinimalTheme::textWidth(font, shownText);
    qreal x = (width() - contentWidth) / 2.0;
    if (hasIcon)
    {
        MinimalTheme::paintIcon(&painter, m_icon, QRectF(x, ((height() - ICON_SIZE) / 2.0), ICON_SIZE, ICON_SIZE), foreground);
        x += iconSpace;
    }
    painter.setFont(font);
    painter.setPen(foreground);
    painter.drawText(QRectF(x, 0, (width() - x), height()), (Qt::AlignLeft | Qt::AlignVCenter), shownText);

    if (hasFocus() && m_focusVisible)
    {
        painter.setOpacity(1);
        MinimalTheme::paintFocusRing(&painter, area, radius, filled);
    }
}

void PillButton::focusInEvent(QFocusEvent *event)
{
    m_focusVisible = MinimalTheme::isKeyboardFocus(event->reason(), m_focusVisible);
    QAbstractButton::focusInEvent(event);
}

void PillButton::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        click();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}

int PillButton::controlHeight() const
{
    switch (m_size)
    {
    case Size::Small:
        return 32;
    case Size::Large:
        return 48;
    case Size::Medium:
        break;
    }
    return 40;
}

int PillButton::horizontalPadding() const
{
    if (m_variant == Variant::Text)
        return 8;

    switch (m_size)
    {
    case Size::Small:
        return 14;
    case Size::Large:
        return 22;
    case Size::Medium:
        break;
    }
    return 18;
}

QFont PillButton::textFont() const
{
    return MinimalTheme::font((m_size == Size::Small) ? MinimalTheme::FontRole::ButtonSmall : MinimalTheme::FontRole::Button);
}
