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

#include "emptystate.h"

#include <algorithm>

#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>

#include "iconwidget.h"
#include "pillbutton.h"
#include "themedlabel.h"

namespace
{
    const int ICON_CIRCLE = 48;
    const int SIDE_MARGIN = 24;
    const int TEXT_WIDTH = 380;
}

EmptyState::EmptyState(QWidget *parent)
    : EmptyState(MinimalTheme::Icon::Search, {}, {}, parent)
{
}

EmptyState::EmptyState(const MinimalTheme::Icon icon, const QString &title, const QString &text, QWidget *parent)
    : QWidget(parent)
    , m_icon {new MinimalIconWidget(icon, MinimalTheme::MutedForeground, 22, this)}
    , m_title {new ThemedLabel(title, MinimalTheme::FontRole::Title, MinimalTheme::Foreground, this)}
    , m_text {new ThemedLabel(text, MinimalTheme::FontRole::Body, MinimalTheme::MutedForeground, this)}
    , m_primaryButton {new PillButton({}, PillButton::Variant::Primary, this)}
    , m_secondaryButton {new PillButton({}, PillButton::Variant::Outline, this)}
{
    m_icon->setFixedSize(ICON_CIRCLE, ICON_CIRCLE);
    m_title->setAlignment(Qt::AlignCenter);
    m_title->setWordWrap(true);
    m_text->setAlignment(Qt::AlignCenter);
    m_text->setWordWrap(true);
    m_text->setVisible(!text.isEmpty());
    m_primaryButton->hide();
    m_secondaryButton->hide();

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->setContentsMargins(0, 8, 0, 0);
    buttonLayout->setSpacing(8);
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_primaryButton);
    buttonLayout->addWidget(m_secondaryButton);
    buttonLayout->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(SIDE_MARGIN, 32, SIDE_MARGIN, 32);
    layout->setSpacing(8);
    layout->addStretch();
    layout->addWidget(m_icon, 0, Qt::AlignHCenter);
    layout->addSpacing(4);
    layout->addWidget(m_title);
    layout->addWidget(m_text);
    layout->addLayout(buttonLayout);
    layout->addStretch();

    connect(m_primaryButton, &QAbstractButton::clicked, this, &EmptyState::primaryActionTriggered);
    connect(m_secondaryButton, &QAbstractButton::clicked, this, &EmptyState::secondaryActionTriggered);

    setAccessibleName(title);
    setAccessibleDescription(text);
    MinimalTheme::follow(this);
}

void EmptyState::setIcon(const MinimalTheme::Icon icon)
{
    m_icon->setIcon(icon);
}

void EmptyState::setTitle(const QString &title)
{
    m_title->setText(title);
    setAccessibleName(title);
}

void EmptyState::setText(const QString &text)
{
    m_text->setText(text);
    m_text->setVisible(!text.isEmpty());
    setAccessibleDescription(text);
}

void EmptyState::setPrimaryAction(const QString &text, const MinimalTheme::Icon icon)
{
    m_primaryButton->setText(text);
    m_primaryButton->setLeadingIcon(icon);
    m_primaryButton->setVisible(!text.isEmpty());
}

void EmptyState::setSecondaryAction(const QString &text, const MinimalTheme::Icon icon)
{
    m_secondaryButton->setText(text);
    m_secondaryButton->setLeadingIcon(icon);
    m_secondaryButton->setVisible(!text.isEmpty());
}

void EmptyState::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    // The round background of the icon.
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(MinimalTheme::color(MinimalTheme::Secondary));
    painter.drawEllipse(QRectF(m_icon->geometry()));
}

void EmptyState::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // The text stays readable in a wide list: its lines are never longer than TEXT_WIDTH.
    const int side = std::max(((width() - (2 * SIDE_MARGIN) - TEXT_WIDTH) / 2), 0);
    m_text->setContentsMargins(side, 0, side, 0);
}
