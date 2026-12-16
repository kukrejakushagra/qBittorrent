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
#include <QPointer>

#include "gui/minimal/minimaltheme.h"

// A round button in the brand colour that floats over the page. It shows "+", or "×" while
// the actions it opens are shown. Extended, it is a pill with the "+" and its text.
// Its bottom right corner keeps a fixed distance from the bottom right corner of an anchor
// widget, and a soft shadow lies under it. Create it as a child of the window.
class FloatingActionButton final : public QAbstractButton
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(FloatingActionButton)

public:
    // `text` is the accessible name, the tooltip and the label of the extended button.
    explicit FloatingActionButton(const QString &text, QWidget *parent);

    // `anchor` is the parent widget or one of its descendants.
    void setAnchor(QWidget *anchor, int margin);

    bool isExtended() const;
    void setExtended(bool extended);
    // Shows "×" instead of "+".
    bool isOpen() const;
    void setOpen(bool open);
    // True while the focus ring shows, that is, while the keyboard is in use.
    bool isFocusRingVisible() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    bool hitButton(const QPoint &pos) const override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    class Shadow;

    void reposition();
    void syncShadow();

    Shadow *m_shadow = nullptr;
    QPointer<QWidget> m_anchor;
    int m_margin = 0;
    bool m_extended = false;
    bool m_open = false;
    bool m_focusVisible = false;
};
