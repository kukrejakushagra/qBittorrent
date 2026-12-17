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
#include <QHash>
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
    // The same without "left", for the column "Time left": "16 min", "3 h".
    QString formatTimeLeftShort(qint64 seconds);
    // "412 GB free". Empty when the free space is not known (negative).
    QString formatFreeSpace(qint64 bytes);
    // "9 of 40" connected seeds or peers of those in the swarm, or "9" when the swarm is not known.
    QString formatCount(int connected, int total);
    // "Today, 10:15", "Yesterday, 18:12", "12 Dec, 21:05" or "12 Dec 2025, 21:05" for another year.
    QString formatDateTime(const QDateTime &value, const QDate &today);
    // "1.42". An unknown or endless ratio gives "∞".
    QString formatRatio(qreal ratio);
    // "64%" for 0.64. Rounds down, so 100% shows only when really complete.
    QString formatPercent(qreal progress);

    // --- One torrent ----------------------------------------------------------------------

    // The second line of a row, e.g. "64% of 5.8 GB · ↓3.2 MB/s · 16 min left".
    // A running torrent whose files are all unticked: "46% of 1.2 GB · no files selected, nothing to download".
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
    // With every file unticked the engine says "seeding", even when data is still missing. Such a torrent is shown
    // as Downloading. A torrent that has all its data (all pieces) stays Seeding. Other states do not change.
    SimpleState stateWithNothingWanted(SimpleState state, bool nothingWanted, bool hasAllData);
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

    // --- Files and folders of one torrent ---------------------------------------------------

    // Compares two names the way people sort them: case does not matter and numbers count as numbers,
    // so "Week 2" comes before "Week 10". Negative, zero or positive, like strcmp.
    int compareNames(const QString &left, const QString &right);

    // The folders of a torrent, built from the paths of its files ("Week 02/Exercises/exercise-1.py").
    // The paths are split on "/". Strip the folder that all files share before (Path::stripRootFolder):
    // the tree does not show it. Folder 0 is that root; it is not shown as a row.
    struct FileTree
    {
        struct Folder
        {
            QString name;  // empty for the root
            QString path;  // "Week 02/Exercises"; empty for the root
            int parent = -1;
            int depth = -1;  // -1 for the root, 0 for the folders right under it
            QList<int> folders;  // sorted by name
            QList<int> files;  // indexes of the files right in this folder, sorted by name
            int fileCount = 0;  // all files inside, also those in sub-folders
        };

        QList<Folder> folders;  // never empty: folders[0] is the root
        QStringList fileNames;  // the last part of each path
        QList<int> fileFolder;  // the folder of each file

        int folderCount() const;  // without the root
        bool hasFolders() const;
        // Every file inside the folder, also in sub-folders, in the order of the tree.
        QList<int> filesIn(int folder) const;
        // -1 when there is no such folder.
        int folderByPath(const QString &path) const;
    };

    FileTree buildFileTree(const QStringList &paths);

    // One line of the tree view: a folder or a file.
    struct FileTreeRow
    {
        bool isFolder = false;
        int index = 0;  // folder index or file index
        int depth = 0;  // 0 for the top level

        friend bool operator==(const FileTreeRow &, const FileTreeRow &) = default;
    };

    // A folder that the user did not open or close yet: the top-level folders with up to 20 files start open,
    // the others start closed.
    bool startsOpen(const FileTree &tree, int folder);
    // The lines to show: folders first, then files, each sorted by name; the content of an open folder follows it.
    // `openState` holds the folders that the user opened (true) or closed (false), by path.
    QList<FileTreeRow> treeRows(const FileTree &tree, const QHash<QString, bool> &openState);

    // What the user chose for a file. The engine knows more priorities; they show as Normal.
    enum class FilePriority
    {
        Skipped,
        Normal,
        High,
        First  // the highest priority: downloads before the other files
    };

    // The checkbox of a folder.
    enum class TickState
    {
        Off,  // no file inside is ticked
        On,  // every file inside is ticked
        Mixed  // some files are ticked
    };

    TickState tickState(const QList<int> &files, const QList<FilePriority> &priorities);

    // The priority badge of a file or a folder.
    enum class PriorityBadge
    {
        None,  // Normal, or nothing is ticked
        High,
        First,
        Mixed  // the ticked files have different priorities
    };

    // The priority that all ticked files of `files` share. None when it is Normal or when nothing is ticked.
    PriorityBadge commonPriority(const QList<int> &files, const QList<FilePriority> &priorities);
    // "High", "First", "Mixed"; empty for None.
    QString priorityBadgeText(PriorityBadge badge);
    // "High priority", "Downloads before the other files", "Files in this folder have different priorities"
    QString priorityBadgeToolTip(PriorityBadge badge);
    // The menu items: "Normal priority", "High priority", "Download first"
    QString priorityMenuText(FilePriority priority);
    // After a priority was chosen for a folder: "High priority for 5 files", "Download first for 5 files", ...
    QString folderPriorityToastTitle(FilePriority priority, int fileCount);
    // The muted line above the priorities in the menu of a folder: "Priority for all 5 files in it",
    // "Priority for the file in it", "Priority for the 3 selected files in it",
    // "Select files in this folder to set a priority".
    QString folderPriorityNote(int tickedCount, int fileCount);
    // "1 file", "5 files"
    QString fileCountText(int count);

    // How far a folder is.
    struct FolderSummary
    {
        int fileCount = 0;
        int tickedCount = 0;
        qint64 size = 0;  // bytes of all files inside
        qint64 tickedSize = 0;  // bytes of the ticked files
        qreal progress = 0;  // 0..1, of the ticked bytes
        bool isDone = false;  // something is ticked and every ticked file is complete
        TickState tick = TickState::Off;
    };

    // `progress` may be empty (a torrent that is not added yet); then the folder has no progress.
    FolderSummary summarizeFolder(const QList<int> &files, const QList<qint64> &sizes
            , const QList<FilePriority> &priorities, const QList<qreal> &progress);
    // The start of the line under a folder name: "2 files · 415 MB"
    QString folderLine(const FolderSummary &summary);
    // The state at the end of the line: "Done" (painted with a check), "Skipped", or the percent, e.g. "33%".
    QString folderStatus(const FolderSummary &summary);

    // The line above the list: "13 files in 5 folders · all selected, 1.2 GB", "13 files · 8 selected, 640 MB",
    // "13 files in 5 folders · none selected".
    QString filesHeaderText(int fileCount, int folderCount, int tickedCount, qint64 tickedSize);
    // "Select none" when every file is ticked, otherwise "Select all".
    QString selectAllText(int fileCount, int tickedCount);

    // What "Select all" or "Select none" does with the ticks.
    struct SelectAllResult
    {
        QList<bool> wanted;  // the new ticks
        bool rememberBefore = false;  // the ticks before were the user's own pick of some files: keep them
        QString toast;  // the message with Undo; empty for none
    };

    // Every file ticked: all are unticked. Otherwise all are ticked.
    SelectAllResult selectAllOrNone(const QList<bool> &wanted);
    // The number of files that "Restore my N" brings back: the ticked files of `saved`. 0 when there is
    // nothing to restore (no saved pick, it does not fit the torrent, or it is what is ticked now).
    int restorableCount(const QList<bool> &saved, const QList<bool> &wanted);
    // "Restore my 12", and its tool tip "Go back to the 12 files you picked before"
    QString restoreButtonText(int count);
    QString restoreButtonToolTip(int count);
    // "Your 12 picked files are back."
    QString restoredToastTitle(int count);
    // The box above the list when no file is ticked. With restoreCount > 0 it says how to get the pick back.
    QString noFilesSelectedNotice(int restoreCount);
    // The help under the list of the Files tab; it tells about folders only when there are some.
    QString filesHelpText(bool hasFolders);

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

    // "Paste a link or choose files", "Tick at least one file", "Download 1 file, 702 MB", "Download 3 files, 6.1 GB"
    QString addConfirmText(bool sourceReady, int selectedFiles, qint64 selectedBytes);
    // The Add button is enabled when a source is there and at least one file is ticked.
    bool isAddConfirmEnabled(bool sourceReady, int selectedFiles);
    // For a magnet link whose file list has not arrived yet: "Add now". All files are downloaded.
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
