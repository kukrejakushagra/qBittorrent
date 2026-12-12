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

#include "banner.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>

#include "gui/minimal/minimaltheme.h"
#include "iconwidget.h"
#include "pillbutton.h"
#include "themedlabel.h"

Banner::Banner(const Tone tone, const Variant variant, QWidget *parent)
    : QWidget(parent)
    , m_tone {tone}
    , m_variant {variant}
    , m_icon {new MinimalIconWidget(MinimalTheme::Icon::Info, MinimalTheme::Brand, 16, this)}
    , m_title {new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, this)}
    , m_text {new ThemedLabel({}, MinimalTheme::FontRole::Body, MinimalTheme::Foreground, this)}
    , m_primaryButton {new PillButton({}, PillButton::Variant::Primary, this)}
    , m_secondaryButton {new PillButton({}, PillButton::Variant::Outline, this)}
{
    m_title->setWordWrap(true);
    m_title->hide();
    m_text->setWordWrap(true);
    m_text->hide();
    m_primaryButton->setSize(PillButton::Size::Small);
    m_primaryButton->hide();
    m_secondaryButton->setSize(PillButton::Size::Small);
    m_secondaryButton->hide();

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);
    textLayout->addWidget(m_title);
    textLayout->addWidget(m_text);

    m_iconLayout = new QVBoxLayout;
    m_iconLayout->addWidget(m_icon);

    auto *layout = new QHBoxLayout(this);
    layout->setSpacing(10);
    layout->addLayout(m_iconLayout);
    layout->addLayout(textLayout, 1);
    layout->addWidget(m_secondaryButton, 0, Qt::AlignVCenter);
    layout->addWidget(m_primaryButton, 0, Qt::AlignVCenter);

    connect(m_primaryButton, &QAbstractButton::clicked, this, &Banner::primaryActionTriggered);
    connect(m_secondaryButton, &QAbstractButton::clicked, this, &Banner::secondaryActionTriggered);

    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    MinimalTheme::follow(this);
    applyLook();
}

void Banner::setTone(const Tone tone)
{
    m_tone = tone;
    applyLook();
}

void Banner::setVariant(const Variant variant)
{
    m_variant = variant;
    applyLook();
}

void Banner::setCompact(const bool compact)
{
    m_compact = compact;
    applyLook();
}

void Banner::setTitle(const QString &title)
{
    m_title->setText(title);
    m_title->setVisible(!title.isEmpty());
    setAccessibleName(title);
}

void Banner::setText(const QString &text)
{
    m_text->setText(text);
    m_text->setVisible(!text.isEmpty());
    setAccessibleDescription(text);
    applyLook();
}

void Banner::setPrimaryAction(const QString &text)
{
    m_primaryButton->setText(text);
    m_primaryButton->setVisible(!text.isEmpty());
    m_primaryButton->updateGeometry();
}

void Banner::setSecondaryAction(const QString &text)
{
    m_secondaryButton->setText(text);
    m_secondaryButton->setVisible(!text.isEmpty());
    m_secondaryButton->updateGeometry();
}

void Banner::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    MinimalTheme::Token background = MinimalTheme::BrandSoft;
    if (m_tone == Tone::Warning)
        background = MinimalTheme::WarningSoft;
    else if (m_tone == Tone::Danger)
        background = MinimalTheme::DestructiveSoft;

    QPainter painter {this};
    if (m_variant == Variant::Strip)
    {
        painter.fillRect(rect(), MinimalTheme::color(background));
        return;
    }

    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(MinimalTheme::color(background));
    painter.drawRoundedRect(QRectF(rect()), 14, 14);
}

void Banner::applyLook()
{
    switch (m_tone)
    {
    case Tone::Info:
        m_icon->setIcon(MinimalTheme::Icon::Info);
        m_icon->setColorToken(MinimalTheme::Brand);
        break;
    case Tone::Warning:
        m_icon->setIcon(MinimalTheme::Icon::Alert);
        m_icon->setColorToken(MinimalTheme::Warning);
        break;
    case Tone::Danger:
        m_icon->setIcon(MinimalTheme::Icon::Alert);
        m_icon->setColorToken(MinimalTheme::DestructiveText);
        break;
    }

    m_title->setFontRole(m_compact ? MinimalTheme::FontRole::SmallMedium : MinimalTheme::FontRole::BodyMedium);
    m_text->setFontRole(m_compact ? MinimalTheme::FontRole::Small : MinimalTheme::FontRole::Body);
    m_text->setColorToken(MinimalTheme::Foreground, 0.8);

    // The icon sits beside the first line. With a title only, that line is in the middle of the banner.
    const bool singleLine = m_text->text().isEmpty();
    m_iconLayout->setContentsMargins(0, (singleLine ? 0 : (m_compact ? 0 : 2)), 0, 0);
    m_iconLayout->setAlignment(m_icon, (singleLine ? Qt::AlignVCenter : Qt::AlignTop));

    const int horizontal = (m_variant == Variant::Strip) ? 20 : (m_compact ? 12 : 16);
    const int vertical = m_compact ? 8 : 12;
    layout()->setContentsMargins(horizontal, vertical, horizontal, vertical);
    update();
}
