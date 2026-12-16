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

#include <QtTypes>
#include <QHash>
#include <QList>
#include <QListView>
#include <QStringList>

#include "base/bittorrent/downloadpriority.h"
#include "widgets/thinprogressbar.h"

namespace BitTorrent
{
    class Torrent;
}

class DetailsFileDelegate;
class DetailsFileModel;
class DetailsFilePanel;
class SpeedHistory;

// The list of the Files tab. One row per file: a checkbox (ticked means download), a small picture of the kind
// of file, the name, a line such as "1.1 GB · 28% · 1.9 MB/s", a thin bar while the file is partly there,
// and a "More" button that shows while the row is hovered or has the keyboard focus (a right click opens
// the same menu). A click on a row opens it in place and shows the speed of the last minute, the full path,
// the priority and the buttons "Open folder" and "Open file".
// Rows are painted by a delegate, so a torrent with thousands of files costs no more than a small one.
class DetailsFileList final : public QListView
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsFileList)

public:
    // What the list shows when it has no torrent. The gallery uses it.
    struct SampleFile
    {
        QString name;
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
    int fileCount() const;

    void setSampleFiles(const QList<SampleFile> &files, bool showSpeed);
    // Opens the given row in place; -1 closes the open row.
    void setExpandedRow(int row);
    int expandedRow() const;

    // The list asks for this height at most. It scrolls when its rows need more. The default is 356.
    void setPreferredMaximumHeight(int height);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void toastRequested(const QString &title, const QString &text);

protected:
    void updateGeometries() override;
    void scrollContentsBy(int dx, int dy) override;
    void resizeEvent(QResizeEvent *event) override;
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

    int rowWidth() const;
    int nameWidth() const;
    int nameLines(int row) const;
    bool hasBar(int row) const;
    int headHeight(int row) const;
    QRect moreRect(const QRect &headRect) const;
    bool isOnMore(int row, const QPoint &pos) const;
    int panelHeight() const;
    int rowHeight(int row) const;
    bool isSkipped(int row) const;
    bool isComplete(int row) const;
    QString fullPath(int row) const;
    QList<qint64> history(int row) const;

    void toggleSkipped(int row);
    void setPriority(int row, BitTorrent::DownloadPriority priority);
    void openFolder(int row);
    void openFile(int row);
    // With alignEnd the menu ends at globalPos instead of starting there.
    void showMenu(int row, const QPoint &globalPos, bool alignEnd = false);
    void relayout();
    void placePanel();
    void updatePanel();
    void setHoveredRow(int row);

    SpeedHistory *m_speedHistory = nullptr;
    BitTorrent::Torrent *m_torrent = nullptr;
    DetailsFileModel *m_model = nullptr;
    DetailsFilePanel *m_panel = nullptr;
    QHash<int, BitTorrent::DownloadPriority> m_priorityBeforeSkip;
    int m_expandedRow = -1;
    int m_hoveredRow = -1;
    int m_pressedRow = -1;
    bool m_moreHovered = false;
    ProgressTone m_barTone = ProgressTone::Brand;
    int m_contentHeight = 0;
    int m_preferredMaximumHeight = 356;
    bool m_showSpeed = false;
    bool m_focusVisible = false;
};
