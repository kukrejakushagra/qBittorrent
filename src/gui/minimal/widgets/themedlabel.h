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

#include <QLabel>

#include "gui/minimal/minimaltheme.h"

// A plain text label that takes its font and colour from the theme and follows theme changes.
// Speed arrows in a single-line text ("↓1.6 MB/s") are painted as icons; see MinimalTheme::paintSpeedText().
class ThemedLabel final : public QLabel
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ThemedLabel)

public:
    explicit ThemedLabel(QWidget *parent = nullptr);
    explicit ThemedLabel(const QString &text, MinimalTheme::FontRole role = MinimalTheme::FontRole::Body
            , MinimalTheme::Token color = MinimalTheme::Foreground, QWidget *parent = nullptr);

    void setFontRole(MinimalTheme::FontRole role, bool tabularFigures = false);
    // `alpha` is the opacity of the text (0..1).
    void setColorToken(MinimalTheme::Token token, qreal alpha = 1);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void applyTheme();

    MinimalTheme::FontRole m_role;
    MinimalTheme::Token m_token;
    qreal m_alpha = 1;
    bool m_tabularFigures = false;
};
