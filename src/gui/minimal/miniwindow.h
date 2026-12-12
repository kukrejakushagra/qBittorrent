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
#include <QPoint>
#include <QWidget>

#include "gui/minimal/minimalutils.h"

class QScrollArea;
class QTimer;

class ThemedLabel;

// The mini view: a small always-on-top window with one line per torrent.
// It has no controls except scroll, "Back to the full window" and "Close to the tray".
class MiniWindow final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MiniWindow)

public:
    explicit MiniWindow(QWidget *parent = nullptr);

    // Saves the position. Called once before the application exits.
    void cleanup();

    // Shows these torrents and speeds. The window calls it itself once per second with the torrents of the
    // session; the gallery and tests call it with sample data.
    void setContent(const QList<MinimalUtils::TorrentSummary> &summaries, qint64 downloadSpeed, qint64 uploadSpeed);
    // Rows and totals read "Waiting for a connection" and "Offline" while there is no connection.
    void setOffline(bool offline);

signals:
    void backToFullRequested();
    void closeToTrayRequested();

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    class RowList;

    enum class DragMode
    {
        None,
        Move,
        Resize
    };

    void refresh();
    void restoreGeometry();
    void saveGeometry() const;
    bool isOnResizeEdge(const QPoint &pos) const;

    ThemedLabel *m_summaryLabel = nullptr;
    ThemedLabel *m_speedLabel = nullptr;
    QWidget *m_header = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    RowList *m_rowList = nullptr;
    QTimer *m_refreshTimer = nullptr;
    bool m_offline = false;
    bool m_placed = false;
    DragMode m_dragMode = DragMode::None;
    QPoint m_dragStartGlobal;
    QPoint m_dragStartWindowPos;
    int m_dragStartHeight = 0;
};
