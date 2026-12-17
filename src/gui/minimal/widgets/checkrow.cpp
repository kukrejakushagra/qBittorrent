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

#include "checkrow.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QVBoxLayout>

#include "gui/minimal/minimaltheme.h"
#include "infotip.h"
#include "themedlabel.h"

CheckRow::CheckRow(const QString &label, const QString &description, QWidget *parent)
    : QWidget(parent)
    , m_checkBox {new QCheckBox(this)}
    , m_label {new ThemedLabel(label, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, this)}
    , m_description {new ThemedLabel(description, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_help {new InfoTip({}, this)}
{
    m_checkBox->setAccessibleName(label);
    m_checkBox->setAccessibleDescription(description);
    m_checkBox->setCursor(Qt::PointingHandCursor);
    m_label->setWordWrap(true);
    m_description->setWordWrap(true);
    m_description->setVisible(!description.isEmpty());
    m_help->hide();

    auto *boxLayout = new QVBoxLayout;
    boxLayout->setContentsMargins(0, 2, 0, 0);
    boxLayout->addWidget(m_checkBox);
    boxLayout->addStretch();

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);
    auto *labelLayout = new QHBoxLayout;
    labelLayout->setContentsMargins(0, 0, 0, 0);
    labelLayout->setSpacing(4);
    labelLayout->addWidget(m_label, 0, Qt::AlignVCenter);
    labelLayout->addWidget(m_help, 0, Qt::AlignVCenter);
    labelLayout->addStretch(1);
    textLayout->addLayout(labelLayout);
    textLayout->addWidget(m_description);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    layout->addLayout(boxLayout);
    layout->addLayout(textLayout, 1);

    setCursor(Qt::PointingHandCursor);
    setFocusProxy(m_checkBox);
    connect(m_checkBox, &QCheckBox::toggled, this, &CheckRow::toggled);
}

bool CheckRow::isChecked() const
{
    return m_checkBox->isChecked();
}

void CheckRow::setChecked(const bool checked)
{
    m_checkBox->setChecked(checked);
}

void CheckRow::setLabel(const QString &label)
{
    m_label->setText(label);
    m_checkBox->setAccessibleName(label);
}

void CheckRow::setDescription(const QString &description)
{
    m_description->setText(description);
    m_description->setVisible(!description.isEmpty());
    m_checkBox->setAccessibleDescription(description);
}

void CheckRow::setHelp(const QString &text)
{
    m_help->setText(text);
    m_help->setVisible(!text.isEmpty());
    // A wrapping label is made narrow by its layout; the (i) must stand right after the whole label.
    m_label->setWordWrap(text.isEmpty());
    if (m_description->text().isEmpty())
        m_checkBox->setAccessibleDescription(text);
}

QCheckBox *CheckRow::checkBox() const
{
    return m_checkBox;
}

void CheckRow::mouseReleaseEvent(QMouseEvent *event)
{
    if ((event->button() == Qt::LeftButton) && rect().contains(event->position().toPoint()) && isEnabled())
    {
        m_checkBox->toggle();
        m_checkBox->setFocus(Qt::MouseFocusReason);
        return;
    }
    QWidget::mouseReleaseEvent(event);
}
