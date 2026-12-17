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

#include "minimaldialog.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QVBoxLayout>

#include "gui/minimal/minimaltheme.h"
#include "pillbutton.h"
#include "themedlabel.h"

namespace
{
    const int PADDING = 20;
}

MinimalDialog::MinimalDialog(const QString &title, QWidget *parent)
    : QDialog(parent)
    , m_title {new ThemedLabel(title, MinimalTheme::FontRole::Title, MinimalTheme::Foreground, this)}
    , m_description {new ThemedLabel({}, MinimalTheme::FontRole::Body, MinimalTheme::MutedForeground, this)}
    , m_contentLayout {new QVBoxLayout}
    , m_confirmButton {new PillButton(tr("OK"), PillButton::Variant::Primary, this)}
    , m_cancelButton {new PillButton(tr("Cancel"), PillButton::Variant::Outline, this)}
{
    setFont(MinimalTheme::font(MinimalTheme::FontRole::Body));  // see MinimalWindow
    setWindowTitle(title);
    setModal(true);

    m_title->setWordWrap(true);
    m_description->setWordWrap(true);
    m_description->hide();

    auto *headLayout = new QVBoxLayout;
    headLayout->setContentsMargins(0, 0, 0, 0);
    headLayout->setSpacing(6);
    headLayout->addWidget(m_title);
    headLayout->addWidget(m_description);

    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(12);

    auto *footerLayout = new QHBoxLayout;
    footerLayout->setContentsMargins(0, 4, 0, 0);
    footerLayout->setSpacing(8);
    footerLayout->addStretch();
    footerLayout->addWidget(m_cancelButton);
    footerLayout->addWidget(m_confirmButton);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(PADDING, PADDING, PADDING, PADDING);
    layout->setSpacing(16);
    layout->addLayout(headLayout);
    layout->addLayout(m_contentLayout);
    layout->addStretch();
    layout->addLayout(footerLayout);

    connect(m_confirmButton, &QAbstractButton::clicked, this, &MinimalDialog::accept);
    connect(m_cancelButton, &QAbstractButton::clicked, this, &MinimalDialog::reject);

    setFixedWidth(dialogWidth());
}

void MinimalDialog::setTitle(const QString &title)
{
    m_title->setText(title);
    setWindowTitle(title);
}

void MinimalDialog::setDescription(const QString &description)
{
    m_description->setText(description);
    m_description->setVisible(!description.isEmpty());
}

void MinimalDialog::addContent(QWidget *widget)
{
    m_contentLayout->addWidget(widget);
}

QVBoxLayout *MinimalDialog::contentLayout() const
{
    return m_contentLayout;
}

void MinimalDialog::setConfirmText(const QString &text)
{
    m_confirmButton->setText(text);
    m_confirmButton->updateGeometry();
}

void MinimalDialog::setConfirmEnabled(const bool enabled)
{
    m_confirmButton->setEnabled(enabled);
}

void MinimalDialog::setConfirmStyle(const ConfirmStyle style)
{
    m_confirmButton->setVariant((style == ConfirmStyle::Destructive) ? PillButton::Variant::Destructive : PillButton::Variant::Primary);
}

void MinimalDialog::setCancelText(const QString &text)
{
    m_cancelButton->setText(text);
    m_cancelButton->updateGeometry();
}

void MinimalDialog::setDefaultFocus(const Button button)
{
    m_defaultFocus = button;
}

void MinimalDialog::setDialogSize(const Size size)
{
    m_size = size;
    setFixedWidth(dialogWidth());
}

PillButton *MinimalDialog::confirmButton() const
{
    return m_confirmButton;
}

PillButton *MinimalDialog::cancelButton() const
{
    return m_cancelButton;
}

QSize MinimalDialog::sizeHint() const
{
    const int width = dialogWidth();
    const QLayout *dialogLayout = layout();
    const int height = dialogLayout->hasHeightForWidth() ? dialogLayout->totalHeightForWidth(width) : dialogLayout->totalSizeHint().height();
    return {width, height};
}

void MinimalDialog::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return) || (event->key() == Qt::Key_Enter))
    {
        if (m_confirmButton->isEnabled())
            m_confirmButton->click();
        return;
    }
    QDialog::keyPressEvent(event);
}

void MinimalDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // The user must see which button Enter presses, so the focus ring is shown from the start.
    if (PillButton *button = (m_defaultFocus == Button::Confirm) ? m_confirmButton
            : ((m_defaultFocus == Button::Cancel) ? m_cancelButton : nullptr))
    {
        button->setFocus(Qt::TabFocusReason);
        button->setFocusRingVisible(true);
    }
}

int MinimalDialog::dialogWidth() const
{
    switch (m_size)
    {
    case Size::Large:
        return 520;
    case Size::Wide:
        return 600;
    case Size::Normal:
    default:
        return 420;
    }
}
