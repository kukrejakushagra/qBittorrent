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

#include <QHash>
#include <QPersistentModelIndex>
#include <QSet>
#include <QTableView>

namespace BitTorrent
{
    class Torrent;
}

class MinimalFilterModel;

// The table view of the minimal window: compact rows with the columns Name, Size, Progress,
// Status, Down, Up, Time left and Ratio, and Seeds, Peers and Added when the user turns them on.
// Columns are resized by dragging their edge; a right-click on the heading chooses the columns.
// Widths and hidden columns are saved.
// It has no selection of its own. Ticked rows and the open row live in MinimalFilterModel.
class TorrentTableView final : public QTableView
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TorrentTableView)

public:
    explicit TorrentTableView(MinimalFilterModel *model, QWidget *parent = nullptr);

    // The height of the heading and all rows, so that the card is not taller than its content.
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    // Shows the arrow in the heading of the column that sorts. Column -1 removes the arrow.
    void showSortIndicator(int column, Qt::SortOrder order);

    // What the delegate needs to know.
    int hoveredRow() const;
    bool isCheckBoxHovered() const;
    bool hasKeyboardFocus() const;
    static QRect checkBoxRect(const QRect &cell);

    // The column chooser of the heading.
    bool isColumnShown(int column) const;
    void setColumnShown(int column, bool shown);
    // The usual widths and columns.
    void resetColumns();

signals:
    // A click on a row, or Enter on the focused row.
    void openRequested(BitTorrent::Torrent *torrent);
    void menuRequested(BitTorrent::Torrent *torrent, const QPoint &globalPos, bool alignEnd);
    // Space and Delete act on the ticked rows, or on the focused row when nothing is ticked.
    void toggleSelectionRequested(BitTorrent::Torrent *focusedTorrent);
    void removeSelectionRequested(BitTorrent::Torrent *focusedTorrent);
    // A click on the heading of a column that sorts.
    void sortColumnClicked(int column);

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
    void resizeEvent(QResizeEvent *event) override;

private:
    void setHovered(int row, bool onCheckBox);
    void updateRow(int row);
    void fitNameColumn();
    void showColumnMenu(const QPoint &globalPos);
    void loadColumns();
    void saveColumns() const;
    void applyColumns();
    void pickWithModifiers(const QModelIndex &index, Qt::KeyboardModifiers modifiers);

    MinimalFilterModel *m_model = nullptr;
    int m_hoveredRow = -1;
    bool m_checkBoxHovered = false;
    QPersistentModelIndex m_pressed;
    bool m_pressedOnCheckBox = false;
    bool m_keyboardFocus = false;
    int m_anchorRow = -1;
    // widths the user has set by dragging; the other columns have their usual width
    QHash<int, int> m_columnWidths;
    QSet<int> m_hiddenColumns;
    bool m_applyingColumns = false;
};
