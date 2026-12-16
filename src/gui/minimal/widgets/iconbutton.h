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

// A round button that shows only an icon. The accessible name is also the tool tip.
class IconButton final : public QAbstractButton
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(IconButton)

public:
    enum class Size
    {
        Medium,  // 40 px circle
        Small  // 32 px circle
    };

    explicit IconButton(MinimalTheme::Icon icon, const QString &accessibleName, QWidget *parent = nullptr);

    void setIconType(MinimalTheme::Icon icon);
    void setSize(Size size);
    // Any other diameter in pixels, for example 28 inside an input field.
    void setDiameter(int diameter);
    // The colour of the icon. The default is Foreground.
    void setColorToken(MinimalTheme::Token token);
    // Red icon and red hover background.
    void setDanger(bool danger);
    // Sets the accessible name and the tool tip.
    void setLabel(const QString &label);
    // A small Brand dot at the top right corner, for example when a setting is not the default.
    void setDotVisible(bool visible);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    MinimalTheme::Icon m_icon;
    MinimalTheme::Token m_token = MinimalTheme::Foreground;
    int m_diameter = 40;
    bool m_danger = false;
    bool m_dotVisible = false;
    bool m_focusVisible = false;
};
