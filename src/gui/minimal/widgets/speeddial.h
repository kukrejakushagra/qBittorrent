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

#include <QList>
#include <QWidget>

#include "gui/minimal/minimaltheme.h"

class FloatingActionButton;
class PillButton;

// The actions of a floating action button. A click on the button shows them stacked above it,
// right-aligned, over a light veil that covers the window. A click outside, Esc, or choosing
// an action hides them again. Arrow keys and Tab move between the actions; Enter chooses one.
// Create it as a child of the window, with the button.
class SpeedDial final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SpeedDial)

public:
    SpeedDial(FloatingActionButton *button, QWidget *parent);

    // Adds an action under the ones added before; the last one is the closest to the button.
    // A primary action is a larger pill in the brand colour; the others are outline pills.
    // Connect to the clicked() signal of the result. The actions hide before that signal arrives.
    PillButton *addAction(const QString &text, MinimalTheme::Icon icon, bool primary = false);

    bool isOpen() const;
    // `byKeyboard` shows the focus ring on the action that gets the focus.
    void open(bool byKeyboard);
    void dismiss();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void arrange();
    void moveFocus(int step);

    FloatingActionButton *m_button = nullptr;
    QList<PillButton *> m_actions;
    bool m_byKeyboard = false;
};
