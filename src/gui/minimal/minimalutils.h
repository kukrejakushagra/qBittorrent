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
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

// Text, formatting, validation, search and sort rules of the minimal interface.
// Everything here is pure: it depends on QtCore only and never touches the engine.
namespace MinimalUtils
{
    // The few states the minimal interface shows. See summarize() in torrentsummary.h for the mapping.
    enum class SimpleState
    {
        Downloading,
        Seeding,
        Paused,
        Stalled,
        Error,
        Checking,
        FetchingMetadata,
        Queued
    };

    enum class ProgressTone
    {
        Brand,
        Success,
        Warning,
        Danger,
        Muted
    };

    enum class FilterGroup
    {
        All,
        Downloading,
        Seeding,
        Paused,
        Errors
    };

    enum class SortField
    {
        DateAdded,
        Name,
        Size,
        Progress,
        Status,
        DownloadSpeed,
        UploadSpeed,
        Ratio
    };

    // Everything a row, a badge or a sort needs to know about one torrent. No engine types.
    struct TorrentSummary
    {
        QString name;
        SimpleState state = SimpleState::Paused;
        qreal progress = 0;  // 0..1
        qint64 wantedSize = 0;  // bytes of the files that are not skipped
        qint64 totalSize = 0;  // bytes of all files
        qint64 downloadSpeed = 0;  // bytes per second
        qint64 uploadSpeed = 0;  // bytes per second
        qint64 etaSeconds = -1;  // negative or very large = unknown
        qreal ratio = 0;
        QDateTime addedOn;
        QString savePath;  // native separators
        QString errorText;  // plain sentence part, e.g. "files are missing from E:\Media"
        int seeds = 0;  // connected seeds
        int totalSeeds = 0;  // seeds in the swarm, as far as known
        int peers = 0;  // connected peers that are not seeds
        int totalPeers = 0;  // peers in the swarm, as far as known
        bool isFinished = false;
    };

    // --- Formatting -----------------------------------------------------------------------

    // A speed shows its direction with an arrow right before the number, without a space: "↓1.6 MB/s", "↑420 KB/s".
    // MinimalTheme::paintSpeedText() paints the arrows as icons. Plain text (tool tips) keeps the characters.
    inline constexpr QChar DOWN_ARROW {u'\u2193'};
    inline constexpr QChar UP_ARROW {u'\u2191'};
    // The text for screen readers: "↓1.6 MB/s" becomes "download speed 1.6 MB/s".
    QString spokenText(const QString &text);

    // "5.8 GB", "702 MB", "57 MB", "1.2 MB", "10 KB". 1024-based. Never less than "1 KB".
    QString formatSize(qint64 bytes);
    // "3.2 MB/s", "672 KB/s", "0 KB/s". 1024-based.
    QString formatSpeed(qint64 bytesPerSecond);
    // "16 min left", "3 h left". At least "1 min left". Empty when the time is unknown.
    QString formatTimeLeft(qint64 seconds);
    // "1.42". An unknown or endless ratio gives "∞".
    QString formatRatio(qreal ratio);
    // "64%" for 0.64. Rounds down, so 100% shows only when really complete.
    QString formatPercent(qreal progress);

    // --- One torrent ----------------------------------------------------------------------

    // The second line of a row, e.g. "64% of 5.8 GB · ↓3.2 MB/s · 16 min left".
    QString statusLine(const TorrentSummary &summary, bool offline = false);
    // The badge word: "Downloading", "Seeding", "Paused", "Stalled", "Error", "Checking", "Getting details", "Queued".
    QString stateWord(SimpleState state);
    // The short state of the mini view: "3.2 MB/s", "Seeding", "Paused", "Stalled", "Error", ...
    QString miniStateText(const TorrentSummary &summary, bool offline = false);
    ProgressTone progressTone(SimpleState state);
    // True for the states that keep running until the user pauses them (everything except Paused and Error).
    bool isRunning(SimpleState state);
    // True while asking the trackers for peers makes sense: downloading, seeding or stalled.
    bool canAskForPeers(SimpleState state);
    // "1.2 GB of 1.2 GB selected"
    QString selectedSizeText(qint64 wantedSize, qint64 totalSize);
    // The line under a file name: "1.1 GB · 28% · 1.9 MB/s", "57 MB · Done", "10 KB · Skipped".
    // The speed is shown only when showSpeed is true (the torrent is downloading).
    QString fileLine(qint64 size, qreal progress, bool skipped, qint64 speed, bool showSpeed);

    // The kind of a file, for the small picture before its name. Decided by the extension.
    enum class FileKind
    {
        Other,
        Video,
        Image,
        Audio,
        Document,
        Code,
        Archive
    };
    FileKind fileKind(const QString &fileName);

    // --- Filter chips ---------------------------------------------------------------------

    // Stalled, checking, getting details and queued torrents count as Downloading.
    FilterGroup filterGroup(SimpleState state);
    bool matchesFilter(SimpleState state, FilterGroup filter);
    // "All", "Downloading", "Seeding", "Paused", "Errors"
    QString filterLabel(FilterGroup group);

    struct FilterChip
    {
        FilterGroup group = FilterGroup::All;
        QString label;
        int count = 0;
        bool selected = false;

        friend bool operator==(const FilterChip &, const FilterChip &) = default;
    };

    // The chips to show, in order. A chip with no torrents is hidden, except "All" and the selected one.
    QList<FilterChip> filterChips(const QList<SimpleState> &states, FilterGroup selected);

    // --- Totals ---------------------------------------------------------------------------

    // "↓5.3 MB/s · ↑672 KB/s", or "Offline".
    QString speedLine(qint64 totalDownloadSpeed, qint64 totalUploadSpeed, bool offline = false);
    // "1 torrent selected", "3 torrents selected"
    QString selectionLabel(int count);

    struct StateCounts
    {
        int downloading = 0;  // includes stalled, checking, getting details and queued
        int seeding = 0;
        int paused = 0;
        int errors = 0;

        friend bool operator==(const StateCounts &, const StateCounts &) = default;
    };

    StateCounts countStates(const QList<SimpleState> &states);
    // "2 downloading · 2 seeding · 1 paused · 1 error". Parts with zero are left out. "No torrents" when empty.
    QString miniSummaryLine(const StateCounts &counts);

    // --- Magnet links ---------------------------------------------------------------------

    // True when the text starts with "magnet" (any case, surrounding spaces ignored).
    bool looksLikeMagnet(const QString &text);
    // True for "magnet:?xt=urn:btih:<8 or more letters or digits>" and for the v2 form "urn:btmh:".
    bool isFullMagnetLink(const QString &text);
    // True when the "This magnet link is incomplete" error should show.
    bool isIncompleteMagnetLink(const QString &text);

    // --- Trackers -------------------------------------------------------------------------

    struct TrackerLines
    {
        QStringList lines;  // trimmed, without empty lines
        int firstInvalidLine = 0;  // 1-based position in `lines`; 0 when every line is valid

        bool isValid() const
        {
            return !lines.isEmpty() && (firstInvalidLine == 0);
        }
    };

    // A valid line starts with udp://, http://, https:// or wss:// and has no spaces.
    bool isTrackerAddress(const QString &line);
    TrackerLines parseTrackerLines(const QString &text);
    // "Line 2 is not a tracker address."
    QString trackerErrorText(int line);
    // "Type an address to start", "Add 1 tracker", "Add 2 trackers"
    QString trackerConfirmText(int count);
    // "1 tracker added", "2 trackers added"
    QString trackersAddedToastTitle(int count);
    // "To every torrent, and to new ones", or "To <name>"
    QString trackersAddedToastText(bool toAllTorrents, const QString &torrentName);

    // --- Search ---------------------------------------------------------------------------

    struct SearchMatch
    {
        bool matches = false;
        QString fileNote;  // "File match: a.flac and 2 more"; empty when the torrent name itself matches

        friend bool operator==(const SearchMatch &, const SearchMatch &) = default;
    };

    // Case-insensitive "contains" on the torrent name, then on the file names.
    // lowerCaseFileNames is what is searched; originalFileNames (same order) is what the note shows.
    // An empty query and a query that looks like a magnet link match everything.
    SearchMatch matchTorrent(const QString &query, const QString &torrentName
            , const QStringList &lowerCaseFileNames, const QStringList &originalFileNames);

    // --- Sorting --------------------------------------------------------------------------

    // All fields, in the order of the "Sort by" list.
    QList<SortField> sortFields();
    // "Date added", "Name", "Size", "Progress", "Status", "Download speed", "Upload speed", "Ratio"
    QString fieldLabel(SortField field);
    // Name and Status start ascending (A to Z); the rest start descending.
    Qt::SortOrder defaultOrder(SortField field);
    // "Newest first"/"Oldest first", "A to Z"/"Z to A", "Largest first"/"Smallest first", "Highest first"/"Lowest first"
    QString orderButtonText(SortField field, Qt::SortOrder order);
    // Negative, zero or positive, like strcmp, for the plain ascending order of the field.
    int compare(const TorrentSummary &left, const TorrentSummary &right, SortField field);
    // True when left belongs above right. Equal values fall back to date added, newest first, in both orders.
    bool sortsBefore(const TorrentSummary &left, const TorrentSummary &right, SortField field, Qt::SortOrder order);
    // Order of the mini view: errors, then downloading, then seeding, then paused; newest first inside a group.
    bool miniSortsBefore(const TorrentSummary &left, const TorrentSummary &right);

    // --- Dialog, menu and toast texts with rules ---------------------------------------------

    // "Paste a link to start", "Select something", "Download 1 file, 702 MB", "Download 3 files, 6.1 GB"
    QString addConfirmText(bool sourceReady, int selectedFiles, qint64 selectedBytes);
    // The Add button is enabled when a source is there and at least one file is ticked.
    bool isAddConfirmEnabled(bool sourceReady, int selectedFiles);
    // For a magnet link whose file list has not arrived yet: "Download all files"
    QString addConfirmTextWithoutFileList();
    // "Torrent added", "3 torrents added"
    QString addedToastTitle(int count);
    // "Saving to D:\Downloads"
    QString addedToastText(const QString &savePath);

    // "Remove this torrent?", "Remove 3 torrents?"
    QString removeTitle(int count);
    // "<name> leaves the list. The downloaded files stay on your disk." and the other three forms.
    QString removeDescription(int count, const QString &firstName, bool deleteFiles);
    // "Remove", "Remove and delete files"
    QString removeConfirmText(bool deleteFiles);
    // "Torrent removed", "3 torrents removed"
    QString removedToastTitle(int count);
    // "Files kept on disk", "Files deleted"
    QString removedToastText(bool filesDeleted);

    // After "Ask trackers for peers now": "Asked 1 tracker for more peers", "Asked 3 trackers for more peers",
    // and "Asked the network for more peers" when there are no trackers.
    QString askedForPeersToastTitle(int trackerCount);

    // "3 paused", "3 resumed"
    QString pausedToastTitle(int count);
    QString resumedToastTitle(int count);
    // Menu of several selected torrents: "Pause 3 torrents", "Resume 3 torrents", "Remove 3 torrents"
    QString pauseManyText(int count);
    QString resumeManyText(int count);
    QString removeManyText(int count);
}
