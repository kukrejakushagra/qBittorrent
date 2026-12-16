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

#include <QDateTime>
#include <QObject>
#include <QTest>

#include "base/global.h"
#include "gui/minimal/minimalutils.h"

using namespace MinimalUtils;

namespace
{
    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;

    TorrentSummary makeSummary(const SimpleState state, const qreal progress, const qint64 wantedSize)
    {
        TorrentSummary summary;
        summary.name = u"sample"_s;
        summary.state = state;
        summary.progress = progress;
        summary.wantedSize = wantedSize;
        summary.totalSize = wantedSize;
        summary.addedOn = QDateTime::fromSecsSinceEpoch(1000);
        return summary;
    }
}

class TestMinimalUtils final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestMinimalUtils)

public:
    TestMinimalUtils() = default;

private slots:
    void testFormatSize() const
    {
        QCOMPARE(formatSize(0), u"1 KB"_s);
        QCOMPARE(formatSize(-5), u"1 KB"_s);
        QCOMPARE(formatSize(1023), u"1 KB"_s);
        QCOMPARE(formatSize(1024), u"1 KB"_s);
        QCOMPARE(formatSize(10 * KB), u"10 KB"_s);
        QCOMPARE(formatSize(MB - 1), u"1 MB"_s);
        QCOMPARE(formatSize(MB), u"1 MB"_s);
        QCOMPARE(formatSize(static_cast<qint64>(1.2 * MB)), u"1.2 MB"_s);
        QCOMPARE(formatSize(57 * MB), u"57 MB"_s);
        QCOMPARE(formatSize(static_cast<qint64>(57.5 * MB)), u"57.5 MB"_s);
        QCOMPARE(formatSize(362 * MB), u"362 MB"_s);
        QCOMPARE(formatSize(702 * MB), u"702 MB"_s);
        QCOMPARE(formatSize(GB - 1), u"1.0 GB"_s);
        QCOMPARE(formatSize(GB), u"1.0 GB"_s);
        QCOMPARE(formatSize(1331 * MB), u"1.3 GB"_s);
        QCOMPARE(formatSize(5939 * MB), u"5.8 GB"_s);
        QCOMPARE(formatSize(4480 * MB), u"4.4 GB"_s);
    }

    void testFormatSpeed() const
    {
        QCOMPARE(formatSpeed(0), u"0 KB/s"_s);
        QCOMPARE(formatSpeed(-1), u"0 KB/s"_s);
        QCOMPARE(formatSpeed(672 * KB), u"672 KB/s"_s);
        QCOMPARE(formatSpeed(420 * KB), u"420 KB/s"_s);
        QCOMPARE(formatSpeed(MB - 1), u"1.0 MB/s"_s);
        QCOMPARE(formatSpeed(MB), u"1.0 MB/s"_s);
        QCOMPARE(formatSpeed(static_cast<qint64>(3.2 * MB)), u"3.2 MB/s"_s);
        QCOMPARE(formatSpeed(static_cast<qint64>(5.3 * MB)), u"5.3 MB/s"_s);
    }

    void testFormatTimeLeft() const
    {
        QCOMPARE(formatTimeLeft(-1), QString());
        QCOMPARE(formatTimeLeft(8640000), QString());
        QCOMPARE(formatTimeLeft(0), u"1 min left"_s);
        QCOMPARE(formatTimeLeft(20), u"1 min left"_s);
        QCOMPARE(formatTimeLeft(16 * 60), u"16 min left"_s);
        QCOMPARE(formatTimeLeft(59 * 60), u"59 min left"_s);
        QCOMPARE(formatTimeLeft(60 * 60), u"1 h left"_s);
        QCOMPARE(formatTimeLeft(3 * 3600), u"3 h left"_s);
        QCOMPARE(formatTimeLeft(100 * 60), u"2 h left"_s);
    }

    void testFormatRatioAndPercent() const
    {
        QCOMPARE(formatRatio(1.42), u"1.42"_s);
        QCOMPARE(formatRatio(0), u"0.00"_s);
        QCOMPARE(formatRatio(2.049), u"2.05"_s);
        QCOMPARE(formatRatio(-1), u"∞"_s);
        QCOMPARE(formatRatio(9999), u"∞"_s);

        QCOMPARE(formatPercent(0), u"0%"_s);
        QCOMPARE(formatPercent(0.64), u"64%"_s);
        QCOMPARE(formatPercent(0.29), u"29%"_s);
        QCOMPARE(formatPercent(0.999), u"99%"_s);
        QCOMPARE(formatPercent(1), u"100%"_s);
        QCOMPARE(formatPercent(1.5), u"100%"_s);
        QCOMPARE(formatPercent(-0.2), u"0%"_s);
    }

    void testStatusLine() const
    {
        TorrentSummary downloading = makeSummary(SimpleState::Downloading, 0.64, (5939 * MB));
        downloading.downloadSpeed = static_cast<qint64>(3.2 * MB);
        downloading.etaSeconds = 16 * 60;
        QCOMPARE(statusLine(downloading), u"64% of 5.8 GB · ↓3.2 MB/s · 16 min left"_s);
        downloading.etaSeconds = -1;
        QCOMPARE(statusLine(downloading), u"64% of 5.8 GB · ↓3.2 MB/s"_s);
        QCOMPARE(statusLine(downloading, true), u"Waiting for a connection · 64% of 5.8 GB"_s);

        TorrentSummary seeding = makeSummary(SimpleState::Seeding, 1, (702 * MB));
        seeding.ratio = 1.42;
        seeding.uploadSpeed = 420 * KB;
        seeding.isFinished = true;
        QCOMPARE(statusLine(seeding), u"Seeding, 702 MB · ratio 1.42 · ↑420 KB/s"_s);
        QCOMPARE(statusLine(seeding, true), u"Waiting for a connection · 100% of 702 MB"_s);

        const TorrentSummary paused = makeSummary(SimpleState::Paused, 0.3, (1331 * MB));
        QCOMPARE(statusLine(paused), u"Paused at 30% of 1.3 GB"_s);
        QCOMPARE(statusLine(paused, true), u"Paused at 30% of 1.3 GB"_s);

        TorrentSummary pausedFinished = makeSummary(SimpleState::Paused, 1, (362 * MB));
        pausedFinished.isFinished = true;
        QCOMPARE(statusLine(pausedFinished), u"Paused, finished · 362 MB"_s);

        const TorrentSummary stalled = makeSummary(SimpleState::Stalled, 0.12, (4480 * MB));
        QCOMPARE(statusLine(stalled), u"Stalled at 12% of 4.4 GB · no seeds right now"_s);
        QCOMPARE(statusLine(stalled, true), u"Waiting for a connection · 12% of 4.4 GB"_s);

        TorrentSummary error = makeSummary(SimpleState::Error, 1, (545 * MB));
        error.errorText = u"files are missing from E:\\Media"_s;
        QCOMPARE(statusLine(error), u"Error: files are missing from E:\\Media"_s);
        QCOMPARE(statusLine(error, true), u"Error: files are missing from E:\\Media"_s);

        const TorrentSummary checking = makeSummary(SimpleState::Checking, 0.4, GB);
        QCOMPARE(statusLine(checking), u"Checking files · 40%"_s);

        const TorrentSummary metadata = makeSummary(SimpleState::FetchingMetadata, 0, 0);
        QCOMPARE(statusLine(metadata), u"Getting torrent details"_s);

        const TorrentSummary queued = makeSummary(SimpleState::Queued, 0, (1331 * MB));
        QCOMPARE(statusLine(queued), u"Waiting for its turn · 0% of 1.3 GB"_s);
    }

    void testStateWordsAndTones() const
    {
        QCOMPARE(stateWord(SimpleState::Downloading), u"Downloading"_s);
        QCOMPARE(stateWord(SimpleState::Seeding), u"Seeding"_s);
        QCOMPARE(stateWord(SimpleState::Paused), u"Paused"_s);
        QCOMPARE(stateWord(SimpleState::Stalled), u"Stalled"_s);
        QCOMPARE(stateWord(SimpleState::Error), u"Error"_s);
        QCOMPARE(stateWord(SimpleState::Checking), u"Checking"_s);
        QCOMPARE(stateWord(SimpleState::FetchingMetadata), u"Getting details"_s);
        QCOMPARE(stateWord(SimpleState::Queued), u"Queued"_s);

        QCOMPARE(progressTone(SimpleState::Downloading), ProgressTone::Brand);
        QCOMPARE(progressTone(SimpleState::Seeding), ProgressTone::Success);
        QCOMPARE(progressTone(SimpleState::Stalled), ProgressTone::Warning);
        QCOMPARE(progressTone(SimpleState::Error), ProgressTone::Danger);
        QCOMPARE(progressTone(SimpleState::Paused), ProgressTone::Muted);
        QCOMPARE(progressTone(SimpleState::Checking), ProgressTone::Brand);

        QVERIFY(isRunning(SimpleState::Downloading));
        QVERIFY(isRunning(SimpleState::Stalled));
        QVERIFY(isRunning(SimpleState::Seeding));
        QVERIFY(!isRunning(SimpleState::Paused));
        QVERIFY(!isRunning(SimpleState::Error));

        QVERIFY(canAskForPeers(SimpleState::Downloading));
        QVERIFY(canAskForPeers(SimpleState::Stalled));
        QVERIFY(canAskForPeers(SimpleState::Seeding));
        QVERIFY(!canAskForPeers(SimpleState::Paused));
        QVERIFY(!canAskForPeers(SimpleState::Error));
        QVERIFY(!canAskForPeers(SimpleState::Checking));
    }

    void testMiniStateText() const
    {
        TorrentSummary downloading = makeSummary(SimpleState::Downloading, 0.5, GB);
        downloading.downloadSpeed = static_cast<qint64>(3.2 * MB);
        QCOMPARE(miniStateText(downloading), u"3.2 MB/s"_s);
        QCOMPARE(miniStateText(downloading, true), u"Waiting"_s);
        QCOMPARE(miniStateText(makeSummary(SimpleState::Seeding, 1, GB)), u"Seeding"_s);
        QCOMPARE(miniStateText(makeSummary(SimpleState::Paused, 0.1, GB)), u"Paused"_s);
        QCOMPARE(miniStateText(makeSummary(SimpleState::Stalled, 0.1, GB)), u"Stalled"_s);
        QCOMPARE(miniStateText(makeSummary(SimpleState::Error, 0.1, GB)), u"Error"_s);
        QCOMPARE(miniStateText(makeSummary(SimpleState::Error, 0.1, GB), true), u"Error"_s);
    }

    void testFileTexts() const
    {
        QCOMPARE(selectedSizeText((1228 * MB), (1228 * MB)), u"1.2 GB of 1.2 GB selected"_s);
        QCOMPARE(fileLine((1170 * MB), 0.28, false, static_cast<qint64>(1.9 * MB), true), u"1.1 GB · 28% · 1.9 MB/s"_s);
        QCOMPARE(fileLine((1170 * MB), 0.28, false, 0, false), u"1.1 GB · 28%"_s);
        QCOMPARE(fileLine((57 * MB), 1, false, 0, true), u"57 MB · Done"_s);
        QCOMPARE(fileLine((10 * KB), 0, true, 0, true), u"10 KB · Skipped"_s);
    }

    void testFileKind() const
    {
        QCOMPARE(fileKind(u"Lecture 01.MP4"_s), FileKind::Video);
        QCOMPARE(fileKind(u"cover.jpeg"_s), FileKind::Image);
        QCOMPARE(fileKind(u"track.flac"_s), FileKind::Audio);
        QCOMPARE(fileKind(u"Slides 01.pdf"_s), FileKind::Document);
        QCOMPARE(fileKind(u"setup.sh"_s), FileKind::Code);
        QCOMPARE(fileKind(u"ubuntu-24.04-desktop-amd64.iso"_s), FileKind::Archive);
        QCOMPARE(fileKind(u"SHA256SUMS"_s), FileKind::Other);
        QCOMPARE(fileKind(u"file-0001.bin"_s), FileKind::Other);
        QCOMPARE(fileKind(u"ends with a dot."_s), FileKind::Other);
    }

    void testFilterGroups() const
    {
        QCOMPARE(filterGroup(SimpleState::Downloading), FilterGroup::Downloading);
        QCOMPARE(filterGroup(SimpleState::Stalled), FilterGroup::Downloading);
        QCOMPARE(filterGroup(SimpleState::Checking), FilterGroup::Downloading);
        QCOMPARE(filterGroup(SimpleState::FetchingMetadata), FilterGroup::Downloading);
        QCOMPARE(filterGroup(SimpleState::Queued), FilterGroup::Downloading);
        QCOMPARE(filterGroup(SimpleState::Seeding), FilterGroup::Seeding);
        QCOMPARE(filterGroup(SimpleState::Paused), FilterGroup::Paused);
        QCOMPARE(filterGroup(SimpleState::Error), FilterGroup::Errors);

        QVERIFY(matchesFilter(SimpleState::Error, FilterGroup::All));
        QVERIFY(matchesFilter(SimpleState::Stalled, FilterGroup::Downloading));
        QVERIFY(!matchesFilter(SimpleState::Stalled, FilterGroup::Seeding));

        // the sample list of the prototype: 2 downloading + 1 stalled, 2 seeding, 2 paused, 1 error
        const QList<SimpleState> states {SimpleState::Downloading, SimpleState::Downloading, SimpleState::Seeding
            , SimpleState::Seeding, SimpleState::Stalled, SimpleState::Error, SimpleState::Paused, SimpleState::Paused};
        const QList<FilterChip> chips = filterChips(states, FilterGroup::All);
        const QList<FilterChip> expected {
            {FilterGroup::All, u"All"_s, 8, true},
            {FilterGroup::Downloading, u"Downloading"_s, 3, false},
            {FilterGroup::Seeding, u"Seeding"_s, 2, false},
            {FilterGroup::Paused, u"Paused"_s, 2, false},
            {FilterGroup::Errors, u"Errors"_s, 1, false}};
        QCOMPARE(chips, expected);

        // chips without torrents are hidden, except "All" and the selected one
        const QList<SimpleState> onlySeeding {SimpleState::Seeding};
        const QList<FilterChip> few = filterChips(onlySeeding, FilterGroup::Errors);
        const QList<FilterChip> expectedFew {
            {FilterGroup::All, u"All"_s, 1, false},
            {FilterGroup::Seeding, u"Seeding"_s, 1, false},
            {FilterGroup::Errors, u"Errors"_s, 0, true}};
        QCOMPARE(few, expectedFew);

        const QList<FilterChip> none = filterChips({}, FilterGroup::All);
        QCOMPARE(none.size(), 1);
        QCOMPARE(none[0].count, 0);
    }

    void testTotals() const
    {
        QCOMPARE(speedLine(static_cast<qint64>(5.3 * MB), (672 * KB)), u"↓5.3 MB/s · ↑672 KB/s"_s);
        QCOMPARE(speedLine(0, 0), u"↓0 KB/s · ↑0 KB/s"_s);
        QCOMPARE(speedLine((5 * MB), KB, true), u"Offline"_s);
        QCOMPARE(spokenText(speedLine(0, 0)), u"download speed 0 KB/s · upload speed 0 KB/s"_s);
        QCOMPARE(spokenText(u"Paused at 30% of 1.3 GB"_s), u"Paused at 30% of 1.3 GB"_s);

        QCOMPARE(askedForPeersToastTitle(0), u"Asked the network for more peers"_s);
        QCOMPARE(askedForPeersToastTitle(1), u"Asked 1 tracker for more peers"_s);
        QCOMPARE(askedForPeersToastTitle(3), u"Asked 3 trackers for more peers"_s);

        QCOMPARE(selectionLabel(1), u"1 torrent selected"_s);
        QCOMPARE(selectionLabel(3), u"3 torrents selected"_s);

        const QList<SimpleState> states {SimpleState::Downloading, SimpleState::Stalled, SimpleState::Seeding
            , SimpleState::Seeding, SimpleState::Error};
        const StateCounts counts = countStates(states);
        QCOMPARE(counts, (StateCounts {2, 2, 0, 1}));
        QCOMPARE(miniSummaryLine(counts), u"2 downloading · 2 seeding · 1 error"_s);
        QCOMPARE(miniSummaryLine({1, 0, 3, 2}), u"1 downloading · 3 paused · 2 errors"_s);
        QCOMPARE(miniSummaryLine({}), u"No torrents"_s);
    }

    void testMagnet() const
    {
        QVERIFY(looksLikeMagnet(u"magnet"_s));
        QVERIFY(looksLikeMagnet(u"  MAGNET:?xt"_s));
        QVERIFY(!looksLikeMagnet(u"ubuntu magnet"_s));
        QVERIFY(!looksLikeMagnet(QString()));

        QVERIFY(isFullMagnetLink(u"magnet:?xt=urn:btih:0123456789abcdef"_s));
        QVERIFY(isFullMagnetLink(u"  Magnet:?XT=urn:btih:C12FE1C06BBA254A9DC9F519B335AA7C1367A88A&dn=name  "_s));
        QVERIFY(isFullMagnetLink(u"magnet:?xt=urn:btmh:1220caf1e1c30e81cb361b9ee167c4aa64228a7fa4fa9f6105232b28ad099f3a302e"_s));
        QVERIFY(isFullMagnetLink(u"magnet:?dn=name&xt=urn:btih:0123456789abcdef"_s));
        QVERIFY(!isFullMagnetLink(u"magnet:?xt=urn:btih:abc"_s));
        QVERIFY(!isFullMagnetLink(u"magnet:?xt=urn:btih:"_s));
        QVERIFY(!isFullMagnetLink(u"magnet:"_s));
        QVERIFY(!isFullMagnetLink(u"http://example.org/a.torrent"_s));
        QVERIFY(!isFullMagnetLink(u"see magnet:?xt=urn:btih:0123456789abcdef"_s));

        QVERIFY(!isIncompleteMagnetLink(u"magnet"_s));
        QVERIFY(!isIncompleteMagnetLink(u"magnet:"_s));
        QVERIFY(isIncompleteMagnetLink(u"magnet:?"_s));
        QVERIFY(isIncompleteMagnetLink(u"magnet:?xt=urn:btih:abc"_s));
        QVERIFY(!isIncompleteMagnetLink(u"magnet:?xt=urn:btih:0123456789abcdef"_s));
        QVERIFY(!isIncompleteMagnetLink(u"ubuntu iso"_s));
    }

    void testTrackers() const
    {
        QVERIFY(isTrackerAddress(u"udp://tracker.example.org:6969/announce"_s));
        QVERIFY(isTrackerAddress(u"http://tracker.example.org/announce"_s));
        QVERIFY(isTrackerAddress(u"https://tracker.example.org/announce"_s));
        QVERIFY(isTrackerAddress(u"wss://tracker.example.org"_s));
        QVERIFY(!isTrackerAddress(u"ftp://tracker.example.org"_s));
        QVERIFY(!isTrackerAddress(u"tracker.example.org:6969"_s));
        QVERIFY(!isTrackerAddress(u"udp://"_s));
        QVERIFY(!isTrackerAddress(u"udp://a b"_s));

        const TrackerLines empty = parseTrackerLines(u"  \n\n"_s);
        QVERIFY(empty.lines.isEmpty());
        QCOMPARE(empty.firstInvalidLine, 0);
        QVERIFY(!empty.isValid());

        const TrackerLines good = parseTrackerLines(u"  udp://a.example:1/announce  \n\nhttps://b.example/announce\n"_s);
        QCOMPARE(good.lines, (QStringList {u"udp://a.example:1/announce"_s, u"https://b.example/announce"_s}));
        QCOMPARE(good.firstInvalidLine, 0);
        QVERIFY(good.isValid());

        const TrackerLines bad = parseTrackerLines(u"udp://a.example:1/announce\n\nbad\nalso bad"_s);
        QCOMPARE(bad.lines.size(), 3);
        QCOMPARE(bad.firstInvalidLine, 2);
        QVERIFY(!bad.isValid());

        const TrackerLines windowsLines = parseTrackerLines(u"udp://a.example:1/announce\r\nudp://b.example:1/announce\r\n"_s);
        QCOMPARE(windowsLines.lines.size(), 2);
        QVERIFY(windowsLines.isValid());

        QCOMPARE(trackerErrorText(2), u"Line 2 is not a tracker address."_s);
        QCOMPARE(trackerConfirmText(0), u"Type an address to start"_s);
        QCOMPARE(trackerConfirmText(1), u"Add 1 tracker"_s);
        QCOMPARE(trackerConfirmText(2), u"Add 2 trackers"_s);
        QCOMPARE(trackersAddedToastTitle(1), u"1 tracker added"_s);
        QCOMPARE(trackersAddedToastTitle(2), u"2 trackers added"_s);
        QCOMPARE(trackersAddedToastText(true, u"x"_s), u"To every torrent, and to new ones"_s);
        QCOMPARE(trackersAddedToastText(false, u"Big Buck Bunny"_s), u"To Big Buck Bunny"_s);
    }

    void testSearch() const
    {
        const QString name = u"Big Buck Bunny (2008) 4K"_s;
        const QStringList files {u"bbb_sunflower_2160p_60fps.mp4"_s, u"BBB_Soundtrack.flac"_s, u"poster.png"_s, u"license.txt"_s};
        QStringList lower;
        for (const QString &file : files)
            lower.append(file.toLower());

        QCOMPARE(matchTorrent(QString(), name, lower, files), (SearchMatch {true, {}}));
        QCOMPARE(matchTorrent(u"   "_s, name, lower, files), (SearchMatch {true, {}}));
        QCOMPARE(matchTorrent(u"bunny"_s, name, lower, files), (SearchMatch {true, {}}));
        QCOMPARE(matchTorrent(u" BUCK "_s, name, lower, files), (SearchMatch {true, {}}));
        QCOMPARE(matchTorrent(u"Soundtrack"_s, name, lower, files), (SearchMatch {true, u"File match: BBB_Soundtrack.flac"_s}));
        QCOMPARE(matchTorrent(u"bbb"_s, name, lower, files), (SearchMatch {true, u"File match: bbb_sunflower_2160p_60fps.mp4 and 1 more"_s}));
        QCOMPARE(matchTorrent(u"."_s, name, lower, files), (SearchMatch {true, u"File match: bbb_sunflower_2160p_60fps.mp4 and 3 more"_s}));
        QCOMPARE(matchTorrent(u"ubuntu"_s, name, lower, files), (SearchMatch {false, {}}));
        QCOMPARE(matchTorrent(u"ubuntu"_s, name, {}, {}), (SearchMatch {false, {}}));
        // a magnet link in the box never filters
        QCOMPARE(matchTorrent(u"magnet:?xt=urn:btih:0123456789abcdef"_s, name, lower, files), (SearchMatch {true, {}}));
        // without the original names the note shows what was searched
        QCOMPARE(matchTorrent(u"poster"_s, name, lower, {}), (SearchMatch {true, u"File match: poster.png"_s}));
    }

    void testSortTexts() const
    {
        QCOMPARE(sortFields().size(), 8);
        QCOMPARE(sortFields().first(), SortField::DateAdded);

        QCOMPARE(fieldLabel(SortField::DateAdded), u"Date added"_s);
        QCOMPARE(fieldLabel(SortField::Name), u"Name"_s);
        QCOMPARE(fieldLabel(SortField::Size), u"Size"_s);
        QCOMPARE(fieldLabel(SortField::Progress), u"Progress"_s);
        QCOMPARE(fieldLabel(SortField::Status), u"Status"_s);
        QCOMPARE(fieldLabel(SortField::DownloadSpeed), u"Download speed"_s);
        QCOMPARE(fieldLabel(SortField::UploadSpeed), u"Upload speed"_s);
        QCOMPARE(fieldLabel(SortField::Ratio), u"Ratio"_s);

        QCOMPARE(defaultOrder(SortField::DateAdded), Qt::DescendingOrder);
        QCOMPARE(defaultOrder(SortField::Name), Qt::AscendingOrder);
        QCOMPARE(defaultOrder(SortField::Status), Qt::AscendingOrder);
        QCOMPARE(defaultOrder(SortField::Size), Qt::DescendingOrder);
        QCOMPARE(defaultOrder(SortField::Ratio), Qt::DescendingOrder);

        QCOMPARE(orderButtonText(SortField::DateAdded, Qt::DescendingOrder), u"Newest first"_s);
        QCOMPARE(orderButtonText(SortField::DateAdded, Qt::AscendingOrder), u"Oldest first"_s);
        QCOMPARE(orderButtonText(SortField::Name, Qt::AscendingOrder), u"A to Z"_s);
        QCOMPARE(orderButtonText(SortField::Name, Qt::DescendingOrder), u"Z to A"_s);
        QCOMPARE(orderButtonText(SortField::Status, Qt::AscendingOrder), u"A to Z"_s);
        QCOMPARE(orderButtonText(SortField::Size, Qt::DescendingOrder), u"Largest first"_s);
        QCOMPARE(orderButtonText(SortField::Size, Qt::AscendingOrder), u"Smallest first"_s);
        QCOMPARE(orderButtonText(SortField::Progress, Qt::DescendingOrder), u"Highest first"_s);
        QCOMPARE(orderButtonText(SortField::DownloadSpeed, Qt::AscendingOrder), u"Lowest first"_s);
        QCOMPARE(orderButtonText(SortField::UploadSpeed, Qt::DescendingOrder), u"Highest first"_s);
        QCOMPARE(orderButtonText(SortField::Ratio, Qt::AscendingOrder), u"Lowest first"_s);
    }

    void testSortOrder() const
    {
        TorrentSummary older = makeSummary(SimpleState::Seeding, 1, (700 * MB));
        older.name = u"debian"_s;
        older.addedOn = QDateTime::fromSecsSinceEpoch(1000);
        older.ratio = 1.4;
        older.uploadSpeed = 400 * KB;

        TorrentSummary newer = makeSummary(SimpleState::Downloading, 0.5, (5 * GB));
        newer.name = u"Ubuntu"_s;
        newer.addedOn = QDateTime::fromSecsSinceEpoch(2000);
        newer.downloadSpeed = 3 * MB;

        // date added
        QVERIFY(sortsBefore(newer, older, SortField::DateAdded, Qt::DescendingOrder));
        QVERIFY(!sortsBefore(older, newer, SortField::DateAdded, Qt::DescendingOrder));
        QVERIFY(sortsBefore(older, newer, SortField::DateAdded, Qt::AscendingOrder));
        // name, ignoring case
        QVERIFY(sortsBefore(older, newer, SortField::Name, Qt::AscendingOrder));
        QVERIFY(sortsBefore(newer, older, SortField::Name, Qt::DescendingOrder));
        QVERIFY(compare(older, newer, SortField::Name) < 0);
        // size, progress, speeds, ratio
        QVERIFY(sortsBefore(newer, older, SortField::Size, Qt::DescendingOrder));
        QVERIFY(sortsBefore(older, newer, SortField::Progress, Qt::DescendingOrder));
        QVERIFY(sortsBefore(newer, older, SortField::DownloadSpeed, Qt::DescendingOrder));
        QVERIFY(sortsBefore(older, newer, SortField::UploadSpeed, Qt::DescendingOrder));
        QVERIFY(sortsBefore(older, newer, SortField::Ratio, Qt::DescendingOrder));
        QVERIFY(sortsBefore(newer, older, SortField::Ratio, Qt::AscendingOrder));
        // status: "Downloading" before "Seeding"
        QVERIFY(sortsBefore(newer, older, SortField::Status, Qt::AscendingOrder));
        QVERIFY(sortsBefore(older, newer, SortField::Status, Qt::DescendingOrder));

        // equal values: newest first, in both orders
        TorrentSummary sameSize = older;
        sameSize.addedOn = QDateTime::fromSecsSinceEpoch(3000);
        QCOMPARE(compare(older, sameSize, SortField::Size), 0);
        QVERIFY(sortsBefore(sameSize, older, SortField::Size, Qt::DescendingOrder));
        QVERIFY(sortsBefore(sameSize, older, SortField::Size, Qt::AscendingOrder));
        QVERIFY(!sortsBefore(older, sameSize, SortField::Size, Qt::AscendingOrder));
        // an element never sorts before itself
        QVERIFY(!sortsBefore(older, older, SortField::Size, Qt::AscendingOrder));
        QVERIFY(!sortsBefore(older, older, SortField::DateAdded, Qt::DescendingOrder));
    }

    void testMiniOrder() const
    {
        TorrentSummary error = makeSummary(SimpleState::Error, 1, GB);
        TorrentSummary downloading = makeSummary(SimpleState::Downloading, 0.1, GB);
        TorrentSummary stalled = makeSummary(SimpleState::Stalled, 0.1, GB);
        TorrentSummary seeding = makeSummary(SimpleState::Seeding, 1, GB);
        TorrentSummary paused = makeSummary(SimpleState::Paused, 0.1, GB);
        stalled.addedOn = QDateTime::fromSecsSinceEpoch(5000);

        QVERIFY(miniSortsBefore(error, downloading));
        QVERIFY(miniSortsBefore(downloading, seeding));
        QVERIFY(miniSortsBefore(seeding, paused));
        QVERIFY(!miniSortsBefore(paused, error));
        // stalled is in the downloading group; newest first inside the group
        QVERIFY(miniSortsBefore(stalled, downloading));
        QVERIFY(miniSortsBefore(stalled, seeding));
        QVERIFY(!miniSortsBefore(downloading, downloading));
    }

    void testAddTexts() const
    {
        QCOMPARE(addConfirmText(false, 0, 0), u"Paste a link to start"_s);
        QCOMPARE(addConfirmText(false, 3, GB), u"Paste a link to start"_s);
        QCOMPARE(addConfirmText(true, 0, 0), u"Select something"_s);
        QCOMPARE(addConfirmText(true, 1, (702 * MB)), u"Download 1 file, 702 MB"_s);
        QCOMPARE(addConfirmText(true, 3, static_cast<qint64>(6.1 * GB)), u"Download 3 files, 6.1 GB"_s);
        QVERIFY(!isAddConfirmEnabled(false, 3));
        QVERIFY(!isAddConfirmEnabled(true, 0));
        QVERIFY(isAddConfirmEnabled(true, 1));
        QCOMPARE(addConfirmTextWithoutFileList(), u"Download all files"_s);
        QCOMPARE(addedToastTitle(1), u"Torrent added"_s);
        QCOMPARE(addedToastTitle(3), u"3 torrents added"_s);
        QCOMPARE(addedToastText(u"D:\\Downloads"_s), u"Saving to D:\\Downloads"_s);
    }

    void testRemoveTexts() const
    {
        QCOMPARE(removeTitle(1), u"Remove this torrent?"_s);
        QCOMPARE(removeTitle(3), u"Remove 3 torrents?"_s);
        QCOMPARE(removeDescription(1, u"debian.iso"_s, false)
            , u"debian.iso leaves the list. The downloaded files stay on your disk."_s);
        QCOMPARE(removeDescription(1, u"debian.iso"_s, true)
            , u"debian.iso leaves the list. The downloaded files are deleted from your disk. This cannot be undone."_s);
        QCOMPARE(removeDescription(3, u"debian.iso"_s, false)
            , u"They leave the list. The downloaded files stay on your disk."_s);
        QCOMPARE(removeDescription(3, u"debian.iso"_s, true)
            , u"They leave the list. The downloaded files are deleted from your disk. This cannot be undone."_s);
        QCOMPARE(removeConfirmText(false), u"Remove"_s);
        QCOMPARE(removeConfirmText(true), u"Remove and delete files"_s);
        QCOMPARE(removedToastTitle(1), u"Torrent removed"_s);
        QCOMPARE(removedToastTitle(3), u"3 torrents removed"_s);
        QCOMPARE(removedToastText(false), u"Files kept on disk"_s);
        QCOMPARE(removedToastText(true), u"Files deleted"_s);
    }

    void testBulkTexts() const
    {
        QCOMPARE(pausedToastTitle(3), u"3 paused"_s);
        QCOMPARE(resumedToastTitle(3), u"3 resumed"_s);
        QCOMPARE(pauseManyText(3), u"Pause 3 torrents"_s);
        QCOMPARE(resumeManyText(3), u"Resume 3 torrents"_s);
        QCOMPARE(removeManyText(3), u"Remove 3 torrents"_s);
    }
};

QTEST_APPLESS_MAIN(TestMinimalUtils)
#include "testminimalutils.moc"
