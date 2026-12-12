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

#include <QWidget>

#include "gui/minimal/minimaltheme.h"

// A surface with a 1 px border and round corners (18 px for the list card, 24 px for the details pane).
// Put a layout and children into it as into any widget; their corners are cut to the round shape.
// Qt has no real clipping for child widgets, so the card paints its corners over the children with
// the colour of the surface behind the card. Set that colour with setOuterToken() when it is not Background.
class CardFrame final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(CardFrame)

public:
    explicit CardFrame(int radius = 18, QWidget *parent = nullptr);

    int radius() const;
    void setRadius(int radius);
    // The colour of the card itself. The default is Background.
    void setFillToken(MinimalTheme::Token token);
    // The colour around the card. The default is Background.
    void setOuterToken(MinimalTheme::Token token);
    void setBorderVisible(bool visible);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void childEvent(QChildEvent *event) override;

private:
    class Overlay;

    int m_radius;
    MinimalTheme::Token m_fill = MinimalTheme::Background;
    MinimalTheme::Token m_outer = MinimalTheme::Background;
    bool m_borderVisible = true;
    Overlay *m_overlay = nullptr;
};
