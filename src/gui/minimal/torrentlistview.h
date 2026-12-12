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

#include <QListView>

#include "torrentcarddelegate.h"

namespace BitTorrent
{
    class Torrent;
}

class QTimer;

class MinimalFilterModel;

// The list view of the minimal window: one painted card row per torrent.
// It has no selection of its own. Ticked rows and the open row live in MinimalFilterModel.
class TorrentListView final : public QListView
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TorrentListView)

public:
    explicit TorrentListView(MinimalFilterModel *model, QWidget *parent = nullptr);

    // The height of all rows, so that the card around the list is not taller than its content.
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    // A click on the name, or Enter on the focused row.
    void openRequested(BitTorrent::Torrent *torrent);
    void toggleRequested(BitTorrent::Torrent *torrent);
    void folderRequested(BitTorrent::Torrent *torrent);
    // With alignEnd the menu ends at globalPos (three-dot button); otherwise it starts there (right-click).
    void menuRequested(BitTorrent::Torrent *torrent, const QPoint &globalPos, bool alignEnd);
    // Space and Delete act on the ticked rows, or on the focused row when nothing is ticked.
    void toggleSelectionRequested(BitTorrent::Torrent *focusedTorrent);
    void removeSelectionRequested(BitTorrent::Torrent *focusedTorrent);

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    bool viewportEvent(QEvent *event) override;

private:
    TorrentCardDelegate::Part partAt(const QPoint &pos, QModelIndex &index) const;
    void setHovered(const QModelIndex &index, TorrentCardDelegate::Part part);
    void setPressed(const QModelIndex &index, TorrentCardDelegate::Part part);
    void pickWithModifiers(const QModelIndex &index, Qt::KeyboardModifiers modifiers);

    MinimalFilterModel *m_model = nullptr;
    TorrentCardDelegate::Interaction m_interaction;
    QTimer *m_busyTimer = nullptr;
    int m_anchorRow = -1;
};
