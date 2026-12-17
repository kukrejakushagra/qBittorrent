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

#include <QElapsedTimer>
#include <QList>
#include <QStringList>
#include <QWidget>

#include "base/bittorrent/infohash.h"
#include "base/path.h"
#include "base/settingvalue.h"
#include "gui/guiapplicationcomponent.h"
#include "gui/windowstate.h"
#include "minimalutils.h"

class QHBoxLayout;
class QLabel;
class QMimeData;
class QSplitter;
class QTimer;

namespace BitTorrent
{
    class Torrent;
}

class Banner;
class CardFrame;
class DetailsPane;
class EmptyState;
class FilterChip;
class FloatingActionButton;
class IconButton;
class MinimalFilterModel;
class MinimalShareDialog;
class MinimalTray;
class MiniWindow;
class PillButton;
class SearchField;
class SegmentedControl;
class SpeedDial;
class SpeedHistory;
class ThemedLabel;
class ToastWidget;
class TorrentAdder;
class TorrentListView;
class TorrentTableView;

// The main window of the minimal interface.
class MinimalWindow final : public GUIApplicationComponent<QWidget>
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalWindow)

public:
    explicit MinimalWindow(IGUIApplication *app, WindowState initialState = WindowState::Normal);
    ~MinimalWindow() override;

    // Shows the window and brings it to the front. It leaves the mini view.
    void activate();
    // Saves the window state and stops timers. Called once before the application exits.
    void cleanup();
    // Handles magnet links and .torrent files that come from the command line,
    // from a second launch, or from the browser.
    void addTorrentSources(const QStringList &sources);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    enum class NoticeKind
    {
        None,
        AddFailed,
        Duplicate,
        NotEnoughSpace
    };

    class ChipStrip;
    class DropOverlay;

    // building
    QWidget *createHeader();
    QWidget *createMagnetStrip();
    QWidget *createFilterRow();
    QWidget *createSelectionBar();
    QWidget *createMainArea();
    void createFloatingButton();
    void createShortcuts();
    void connectViews();
    void connectHelpers();

    // state
    void loadState();
    void saveState();
    void scheduleRefresh();
    void refresh();
    void refreshSpeedLine();
    void arrangeRows();
    void updateListPadding();
    void setView(const QString &view);
    void setSorting(MinimalUtils::SortField field, Qt::SortOrder order);
    void showSortMenu();
    void handleSearchTextChanged(const QString &text);
    void clearSearchAndFilters();
    void showToast(const QString &title, const QString &text = {});

    // details pane
    void openDetails(BitTorrent::Torrent *torrent);
    void toggleDetails(BitTorrent::Torrent *torrent);
    void closeDetails();
    void revealTorrent(BitTorrent::Torrent *torrent);

    // actions on torrents
    QList<BitTorrent::Torrent *> selectionOr(BitTorrent::Torrent *focusedTorrent) const;
    void pauseTorrents(const QList<BitTorrent::Torrent *> &torrents, bool withToast);
    void resumeTorrents(const QList<BitTorrent::Torrent *> &torrents, bool withToast);
    void toggleTorrents(const QList<BitTorrent::Torrent *> &torrents);
    void removeTorrents(const QList<BitTorrent::Torrent *> &torrents);
    void openTorrentFolder(BitTorrent::Torrent *torrent);
    void moveTorrents(const QList<BitTorrent::Torrent *> &torrents, bool startAfterwards = false);
    void addTrackers(const QList<BitTorrent::Torrent *> &torrents, bool toAllTorrents);
    void recheckTorrents(const QList<BitTorrent::Torrent *> &torrents);
    void askForPeers(const QList<BitTorrent::Torrent *> &torrents);
    void showTorrentMenu(BitTorrent::Torrent *torrent, const QPoint &globalPos, bool alignEnd);

    // window level actions
    void showMoreMenu();
    void showSettings();
    void shareFile();
    void shareFolder();
    void shareSource(const Path &path);
    void shareTorrent(const BitTorrent::Torrent *torrent);
    void connectShareDialog(MinimalShareDialog *dialog);
    void showAbout();
    void openDefaultFolder();
    void showMiniView();
    void leaveMiniView();
    void exitApplication();
    void pasteFromClipboard();
    void handleEscape();

    // notices above the list
    void showNotice(NoticeKind kind, const QString &title, const QString &text
            , const QString &primaryAction, const QString &secondaryAction);
    void hideNotice();
    void handleNoticePrimaryAction();
    void handleNoticeSecondaryAction();

    // drag and drop
    static QStringList sourcesFromMimeData(const QMimeData *mimeData);
    // One local file or folder that is not a .torrent file: it can be shared.
    static Path shareableFromMimeData(const QMimeData *mimeData);

    MinimalFilterModel *m_model = nullptr;
    SpeedHistory *m_speedHistory = nullptr;
    TorrentAdder *m_adder = nullptr;
    MinimalTray *m_tray = nullptr;
    MiniWindow *m_miniWindow = nullptr;

    // header
    QHBoxLayout *m_headerTopRow = nullptr;
    QHBoxLayout *m_headerSecondRow = nullptr;
    QLabel *m_logoLabel = nullptr;
    ThemedLabel *m_titleLabel = nullptr;
    SearchField *m_searchField = nullptr;
    SegmentedControl *m_viewSwitch = nullptr;
    IconButton *m_moreButton = nullptr;
    bool m_headerIsNarrow = false;

    // strips under the header
    Banner *m_offlineBanner = nullptr;
    QWidget *m_magnetStrip = nullptr;
    QWidget *m_magnetError = nullptr;

    // filter row
    QHBoxLayout *m_filterTopRow = nullptr;
    QHBoxLayout *m_filterSecondRow = nullptr;
    ChipStrip *m_chipStrip = nullptr;
    QList<FilterChip *> m_chips;
    ThemedLabel *m_speedLabel = nullptr;
    IconButton *m_sortButton = nullptr;
    bool m_filterIsNarrow = false;

    // selection bar
    QWidget *m_selectionBar = nullptr;
    ThemedLabel *m_selectionLabel = nullptr;

    // main area
    QSplitter *m_splitter = nullptr;
    QWidget *m_listColumn = nullptr;
    Banner *m_notice = nullptr;
    CardFrame *m_card = nullptr;
    TorrentListView *m_listView = nullptr;
    TorrentTableView *m_tableView = nullptr;
    EmptyState *m_noTorrentsState = nullptr;
    EmptyState *m_noMatchState = nullptr;
    QWidget *m_detailsHolder = nullptr;
    DetailsPane *m_details = nullptr;

    // the "+" button over the list and the actions it opens
    FloatingActionButton *m_addButton = nullptr;
    SpeedDial *m_speedDial = nullptr;

    ToastWidget *m_toast = nullptr;
    DropOverlay *m_dropOverlay = nullptr;

    QTimer *m_refreshTimer = nullptr;
    QTimer *m_noticeTimer = nullptr;
    NoticeKind m_noticeKind = NoticeKind::None;
    BitTorrent::TorrentID m_noticeTorrentID;

    QString m_view;
    bool m_offline = false;
    int m_notListeningCount = 0;
    bool m_forceExit = false;
    bool m_isCleanedUp = false;
    bool m_openNextAdded = false;
    QElapsedTimer m_openNextAddedClock;
    BitTorrent::TorrentID m_lastAddedID;
    QElapsedTimer m_lastAddedClock;

    SettingValue<QByteArray> m_storeGeometry;
    SettingValue<QString> m_storeView;
    SettingValue<int> m_storeSortField;
    SettingValue<int> m_storeSortOrder;
    SettingValue<int> m_storeDetailsTab;
    SettingValue<int> m_storeDetailsWidth;
};
