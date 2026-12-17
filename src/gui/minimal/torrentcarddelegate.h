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

#include <QPersistentModelIndex>
#include <QRect>
#include <QStyledItemDelegate>

#include "minimaltheme.h"
#include "minimalutils.h"
#include "widgets/thinprogressbar.h"

class QPainter;
class QRectF;

// Painting that the list view and the table view share.
namespace TorrentRowPainting
{
    // The colour of the progress bar for a tone of MinimalUtils.
    ProgressTone barTone(MinimalUtils::ProgressTone tone);
    // A 16 px check box in the minimal look.
    void paintCheckBox(QPainter *painter, const QRectF &rect, bool checked, bool hovered);
    // A round icon button like IconButton, for rows that are painted and have no real buttons.
    void paintRoundButton(QPainter *painter, const QRectF &circle, MinimalTheme::Icon icon, bool hovered, bool pressed);
}

// Paints one row of the list view: check box, name, status line, optional file-match
// line, progress bar and two round buttons (pause or resume, and more). The view tells it where the mouse is.
class TorrentCardDelegate final : public QStyledItemDelegate
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TorrentCardDelegate)

public:
    enum class Part
    {
        None,
        CheckBox,
        Text,
        Toggle,
        More
    };

    // Where the parts of a row are, in viewport coordinates.
    struct Layout
    {
        QRect checkBox;
        QRect name;
        QRect status;
        QRect note;
        QRect progress;
        QRect toggle;
        QRect more;
    };

    // What the view knows about the mouse and the keyboard.
    struct Interaction
    {
        QPersistentModelIndex hovered;
        Part hoveredPart = Part::None;
        QPersistentModelIndex pressed;
        Part pressedPart = Part::None;
        bool keyboardFocus = false;
        qreal busyPhase = 0;
        // Set by paint() when a row with a moving progress bar was painted.
        mutable bool busySeen = false;
    };

    explicit TorrentCardDelegate(const Interaction *interaction, QObject *parent = nullptr);

    static int rowHeight(bool hasNote);
    static Layout layout(const QRect &row, bool hasNote);
    static Part partAt(const Layout &layout, const QRect &row, const QPoint &pos);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    const Interaction *m_interaction = nullptr;
};
