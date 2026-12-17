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
#include <utility>

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QWidget>

#include "speedtimeline.h"

namespace BitTorrent
{
    class PeerInfo;
    class Torrent;
}

namespace MinimalUtils
{
    struct TorrentSummary;
}

class QScrollArea;
class QTimer;

class Badge;
class Banner;
class DetailsFileList;
class DetailsRowList;
class DetailsWrapLabel;
class KeyValueList;
class IconButton;
class PillButton;
class SegmentedControl;
class SpeedChart;
class SpeedHistory;
class ThemedLabel;
class ThinProgressBar;

// The right pane of the minimal window. At the top: the name, the state and the progress of one torrent.
// Under it, always on the page: the overview (problems, the facts in two columns and a small speed graph),
// then the tabs Files, Peers and Trackers. The pane paints its own border (24 px corners) and has its own
// padding, so put it into the window as it is, as high as the window allows. It is 360 to 420 px wide.
// When the pane is high enough, the overview stays and only the content of the tab scrolls. When it is low,
// the overview scrolls away and the tabs stop at the top, so the content of the tab gets the whole pane.
class DetailsPane final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsPane)

public:
    // Overview is no tab of its own any more; it stays for saved settings and means Files.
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
    // A toast with an "Undo" button, e.g. after "Select none" in the Files tab.
    void undoToastRequested(const QString &title, const std::function<void ()> &undo);
    // The user picked another tab. The window can remember it.
    void currentTabChanged(DetailsPane::Tab tab);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QWidget *createOverview();
    QWidget *createFilesPage();
    QWidget *createPeersPage();
    QWidget *createTrackersPage();

    void handleTick();
    void refresh();
    void refreshHeader(const MinimalUtils::TorrentSummary &summary);
    void refreshOverview(const MinimalUtils::TorrentSummary &summary);
    void refreshFiles();
    void refreshFilesHeader();
    void refreshTrackers();
    void fetchPeers();
    void showPeers(const QList<BitTorrent::PeerInfo> &peers);
    void updatePeerNote(int shownCount, int totalCount);
    void showCurrentPage();

    void openFolder();
    void toggleRunning();
    void askForPeers();
    void checkFilesAgain();

    SpeedHistory *m_speedHistory = nullptr;
    BitTorrent::Torrent *m_torrent = nullptr;
    Tab m_currentTab = Tab::Files;
    SpeedTimeline::Range m_range = SpeedTimeline::Range::LastMinute;

    // top part
    DetailsWrapLabel *m_nameLabel = nullptr;
    Badge *m_stateBadge = nullptr;
    DetailsWrapLabel *m_statusLabel = nullptr;
    ThinProgressBar *m_progressBar = nullptr;
    Banner *m_banner = nullptr;
    DetailsWrapLabel *m_errorDetailLabel = nullptr;
    IconButton *m_openFolderButton = nullptr;
    IconButton *m_toggleButton = nullptr;
    PillButton *m_recheckButton = nullptr;
    SegmentedControl *m_tabs = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QWidget *m_overview = nullptr;
    QList<QWidget *> m_pages;  // Files, Peers, Trackers

    // Overview
    KeyValueList *m_facts = nullptr;
    QList<std::pair<QString, QString>> m_shownFacts;
    SegmentedControl *m_rangeControl = nullptr;
    SpeedChart *m_chart = nullptr;
    DetailsWrapLabel *m_noChartLabel = nullptr;

    // Files
    QWidget *m_filesHeader = nullptr;
    DetailsWrapLabel *m_filesCountLabel = nullptr;
    PillButton *m_restoreButton = nullptr;
    PillButton *m_selectAllButton = nullptr;
    QWidget *m_noSelectionNotice = nullptr;
    DetailsWrapLabel *m_noSelectionText = nullptr;
    DetailsWrapLabel *m_filesHint = nullptr;
    DetailsFileList *m_fileList = nullptr;
    DetailsWrapLabel *m_noFilesLabel = nullptr;

    // Peers
    DetailsRowList *m_peerList = nullptr;
    DetailsWrapLabel *m_peerNote = nullptr;
    QTimer *m_peerTimer = nullptr;
    bool m_hasPeerData = false;

    // Trackers
    DetailsRowList *m_trackerList = nullptr;
    DetailsWrapLabel *m_trackerNote = nullptr;
    PillButton *m_askForPeersButton = nullptr;
    PillButton *m_addTrackersButton = nullptr;
    PillButton *m_addToAllButton = nullptr;
    QHash<QString, QDateTime> m_lastTrackerContact;  // key: torrent ID and tracker address

    QTimer *m_fallbackTimer = nullptr;
    int m_stalledSeconds = 0;
};
