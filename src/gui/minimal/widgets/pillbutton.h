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

#pragma once

#include <QAbstractButton>

#include "gui/minimal/minimaltheme.h"

// The standard push button: a pill with text and an optional icon in front of it.
class PillButton final : public QAbstractButton
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(PillButton)

public:
    enum class Variant
    {
        Primary,
        Outline,
        Ghost,
        Destructive,
        Brand,
        Text  // brand-coloured text without a border, for small actions next to a line of text
    };

    enum class Size
    {
        Medium,  // 40 px high
        Small,  // 32 px high
        Large  // 48 px high, for the main action of a speed dial
    };

    explicit PillButton(QWidget *parent = nullptr);
    explicit PillButton(const QString &text, Variant variant = Variant::Primary, QWidget *parent = nullptr);

    Variant variant() const;
    void setVariant(Variant variant);
    void setSize(Size size);
    // The icon in front of the text. Icon::None removes it.
    void setLeadingIcon(MinimalTheme::Icon icon);
    // Red text and border. It has an effect on the Outline and Ghost variants only.
    void setDanger(bool danger);
    // Shows the focus ring also when the focus does not come from the keyboard. Dialogs use it for their default button.
    void setFocusRingVisible(bool visible);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    int controlHeight() const;
    int horizontalPadding() const;
    QFont textFont() const;

    Variant m_variant = Variant::Primary;
    Size m_size = Size::Medium;
    MinimalTheme::Icon m_icon = MinimalTheme::Icon::None;
    bool m_danger = false;
    bool m_focusVisible = false;
};
