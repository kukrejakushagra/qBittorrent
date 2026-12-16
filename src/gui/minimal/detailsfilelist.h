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

#include <functional>

#include <QtTypes>
#include <QHash>
#include <QList>
#include <QListView>
#include <QPointer>
#include <QStringList>

#include "base/bittorrent/downloadpriority.h"
#include "base/bittorrent/infohash.h"
#include "minimalutils.h"
#include "widgets/thinprogressbar.h"

namespace BitTorrent
{
    class Torrent;
}

class DetailsFileDelegate;
class DetailsFileModel;
class Sparkline;
class SpeedHistory;

// The list of the Files tab, as a tree of folders. A folder row has a checkbox (ticked, unticked or mixed),
// a folder picture, the name, a line such as "2 files · 415 MB · Done", a thin bar while it is partly there,
// and a chevron; a click opens or closes it in place. A file row has a checkbox, a small picture of the kind
// of file, the name, a line such as "1.1 GB · 28% · 1.9 MB/s" and a thin bar while the file is partly there.
// A "High", "First" or "Mixed" badge comes before the line when the priority is not Normal.
// A click on a file, the "More" button (shown while the row is hovered or has the keyboard focus) and a right
// click open a menu with the priority and more. A torrent without folders shows a plain list of its files.
// In the pick mode (the add dialog) the list has only the checkboxes: no menus, no badges, no progress.
// Rows are painted by a delegate, so a torrent with thousands of files costs no more than a small one.
class DetailsFileList final : public QListView
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsFileList)

public:
    // What the list shows when it has no torrent. The gallery uses it.
    struct SampleFile
    {
        QString name;  // the path inside the torrent, with "/"
        qint64 size = 0;
        qreal progress = 0;
        BitTorrent::DownloadPriority priority = BitTorrent::DownloadPriority::Normal;
        QList<qint64> history;
    };

    explicit DetailsFileList(SpeedHistory *speedHistory, QWidget *parent = nullptr);
    ~DetailsFileList() override;

    // Null clears the list.
    void setTorrent(BitTorrent::Torrent *torrent);
    // Reads the names and sizes again. Call it when the torrent details arrive or a file is renamed.
    void reloadFiles();
    // Reads progress, priorities and speeds again. Call it once per second while the list is visible.
    void refresh();

    void setSampleFiles(const QList<SampleFile> &files, bool showSpeed);
    // The pick mode, for a torrent that is not added yet: checkboxes only. Every file starts ticked.
    void setPickFiles(const QStringList &paths, const QList<qint64> &sizes);
    // The ticks, one per file.
    QList<bool> wantedFiles() const;

    int fileCount() const;
    int folderCount() const;
    int tickedCount() const;
    qint64 tickedSize() const;
    // How many files "Restore my N" brings back; 0 hides the button.
    int restorableCount() const;

    // "Select all" or "Select none", as the header of the list says.
    void selectAllOrNone();
    // "Restore my N": the user's own pick from before "Select all" comes back.
    void restoreSelection();
    // Opens or closes a folder, by its path inside the torrent ("Week 02/Exercises").
    void setFolderOpen(const QString &path, bool open);

    // The list asks for this height at most. It scrolls when its rows need more. The default is 356.
    void setPreferredMaximumHeight(int height);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void toastRequested(const QString &title, const QString &text);
    // A toast with an "Undo" button. `undo` puts the ticks back; it is safe to call after the list changed.
    void undoToastRequested(const QString &title, const std::function<void ()> &undo);
    // The ticks changed, or the list shows other files. The header above the list needs an update.
    void selectionChanged();
    // The rows need more or less room, e.g. a folder was opened.
    void contentHeightChanged();

protected:
    void updateGeometries() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    bool viewportEvent(QEvent *event) override;

private:
    friend class DetailsFileDelegate;
    friend class DetailsFileModel;

    // The parts of one row, in viewport coordinates.
    struct RowParts
    {
        QRectF head;  // the row without the gap under it, from its indent to the right end
        QRectF box;
        QRectF tile;
        QRectF name;
        QRectF note;
        QRectF badge;  // empty when there is no badge
        QRectF bar;  // empty when there is no bar
        QRectF more;  // empty in the pick mode
        QRectF chevron;  // empty for a file
    };

    // What the list keeps for each torrent while the app runs.
    struct Memory
    {
        QHash<QString, bool> openState;  // folders the user opened or closed, by path
        QList<bool> savedPick;  // the user's own pick before "Select all"
        QHash<int, BitTorrent::DownloadPriority> priorityBeforeSkip;  // by file index
    };

    bool isPickMode() const;
    bool isRowValid(int row) const;
    MinimalUtils::FileTreeRow treeRow(int row) const;
    int rowWidth() const;
    int nameWidth(int row) const;
    int nameLines(int row) const;
    bool hasBar(int row) const;
    int headHeight(int row) const;
    int rowHeight(int row) const;
    RowParts rowParts(int row) const;
    RowParts rowParts(int row, const QRect &rowRect) const;
    // The row under `pos` when `pos` is on its head; -1 otherwise.
    int headRowAt(const QPoint &pos) const;
    bool isOnBox(int row, const QPoint &pos) const;
    bool isOnMore(int row, const QPoint &pos) const;
    bool isFolderOpen(int folder) const;
    MinimalUtils::FolderSummary folderSummary(int folder) const;
    MinimalUtils::PriorityBadge rowBadge(int row) const;
    QString rowName(int row) const;
    QString rowNote(int row, bool *isDone) const;
    bool isSkipped(int file) const;
    bool isComplete(int file) const;
    QString filePath(int file) const;
    QString folderPath(int folder) const;
    QList<qint64> history(int file) const;
    Memory &memory();
    const Memory &memory() const;

    void rebuildRows();
    void updateSummaries();
    // Writes new priorities for all files, to the torrent or to the sample.
    void applyPriorities(const QList<BitTorrent::DownloadPriority> &priorities);
    // The priorities with the given ticks; a file that is ticked again gets back the priority it had.
    QList<BitTorrent::DownloadPriority> withTicks(const QList<int> &files, bool ticked);
    void setWanted(const QList<bool> &wanted);
    void applyUndo(const BitTorrent::TorrentID &torrentId, const QList<bool> &wanted);
    void requestUndoToast(const QString &title, const QList<bool> &before);

    void toggleRow(int row);
    void toggleFolderOpen(int folder);
    void setFilePriority(int file, BitTorrent::DownloadPriority priority);
    void setFolderPriority(int folder, BitTorrent::DownloadPriority priority);
    void openFolderOf(int file);
    void showFolder(int folder);
    void openFile(int file);
    void activateRow(int row, const QPoint &globalPos);
    // With alignEnd the menu ends at globalPos instead of starting there.
    void showMenu(int row, const QPoint &globalPos, bool alignEnd = false);
    void showFileMenu(int file, const QPoint &globalPos, bool alignEnd);
    void showFolderMenu(int folder, const QPoint &globalPos, bool alignEnd);
    void updateMenuGraph();
    void relayout();
    void setHoveredRow(int row);

    SpeedHistory *m_speedHistory = nullptr;
    BitTorrent::Torrent *m_torrent = nullptr;
    DetailsFileModel *m_model = nullptr;
    QHash<BitTorrent::TorrentID, Memory> m_memories;
    Memory m_sampleMemory;
    QPointer<Sparkline> m_menuGraph;
    int m_menuGraphFile = -1;
    int m_hoveredRow = -1;
    int m_pressedRow = -1;
    bool m_moreHovered = false;
    bool m_pickMode = false;
    ProgressTone m_barTone = ProgressTone::Brand;
    int m_contentHeight = 0;
    int m_preferredMaximumHeight = 356;
    bool m_showSpeed = false;
    bool m_focusVisible = false;
};
