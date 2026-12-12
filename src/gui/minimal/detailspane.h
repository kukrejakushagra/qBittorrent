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

namespace BitTorrent
{
    class Torrent;
}

class SpeedHistory;

// The right pane of the minimal window: Overview, Files, Peers and Trackers of one torrent.
class DetailsPane final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsPane)

public:
    enum class Tab
    {
        Overview,
        Files,
        Peers,
        Trackers
    };

    explicit DetailsPane(SpeedHistory *speedHistory, QWidget *parent = nullptr);
    ~DetailsPane() override;

    // Shows the given torrent. Null clears the pane. The pane also clears itself
    // when the shown torrent is removed from the session, and then emits closeRequested().
    void setTorrent(BitTorrent::Torrent *torrent);
    BitTorrent::Torrent *torrent() const;

    void setCurrentTab(Tab tab);
    Tab currentTab() const;

signals:
    void closeRequested();
    // The user wants to add trackers; the window opens the dialog.
    void addTrackersRequested(BitTorrent::Torrent *torrent, bool toAllTorrents);
    // The pane did something worth a toast, e.g. "Folder opened, file selected".
    void toastRequested(const QString &title, const QString &text);

private:
    SpeedHistory *m_speedHistory = nullptr;
    BitTorrent::Torrent *m_torrent = nullptr;
    Tab m_currentTab = Tab::Overview;
};
