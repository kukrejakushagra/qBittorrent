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

#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QTime>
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

        QCOMPARE(formatTimeLeftShort(-1), QString());
        QCOMPARE(formatTimeLeftShort(20), u"1 min"_s);
        QCOMPARE(formatTimeLeftShort(7 * 60), u"7 min"_s);
        QCOMPARE(formatTimeLeftShort(3 * 3600), u"3 h"_s);
    }

    void testFormatCount() const
    {
        QCOMPARE(formatFreeSpace(-1), QString());
        QCOMPARE(formatFreeSpace(static_cast<qint64>(5.8 * GB)), u"5.8 GB free"_s);

        QCOMPARE(formatCount(9, 40), u"9 of 40"_s);
        QCOMPARE(formatCount(0, 12), u"0 of 12"_s);
        QCOMPARE(formatCount(5, 0), u"5"_s);
        // more connected than the trackers know of: the total is not known
        QCOMPARE(formatCount(5, 3), u"5"_s);
    }

    void testFormatDateTime() const
    {
        const QDate today {2026, 12, 17};
        const QTime time {10, 15};
        const QString clock = QLocale().toString(time, QLocale::ShortFormat);
        QCOMPARE(formatDateTime(QDateTime(today, time), today), u"Today, "_s + clock);
        QCOMPARE(formatDateTime(QDateTime(today.addDays(-1), time), today), u"Yesterday, "_s + clock);
        QCOMPARE(formatDateTime(QDateTime(QDate(2026, 3, 4), time), today)
                , (QLocale().toString(QDate(2026, 3, 4), u"d MMM"_s) + u", "_s + clock));
        QCOMPARE(formatDateTime(QDateTime(QDate(2025, 3, 4), time), today)
                , (QLocale().toString(QDate(2025, 3, 4), u"d MMM yyyy"_s) + u", "_s + clock));
        QCOMPARE(formatDateTime(QDateTime(), today), QString());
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
        QCOMPARE(addConfirmText(false, 0, 0), u"Paste a link or choose files"_s);
        QCOMPARE(addConfirmText(false, 3, GB), u"Paste a link or choose files"_s);
        QCOMPARE(addConfirmText(true, 0, 0), u"Tick at least one file"_s);
        QCOMPARE(addConfirmText(true, 1, (702 * MB)), u"Download 1 file, 702 MB"_s);
        QCOMPARE(addConfirmText(true, 3, static_cast<qint64>(6.1 * GB)), u"Download 3 files, 6.1 GB"_s);
        QVERIFY(!isAddConfirmEnabled(false, 3));
        QVERIFY(!isAddConfirmEnabled(true, 0));
        QVERIFY(isAddConfirmEnabled(true, 1));
        QCOMPARE(addConfirmTextWithoutFileList(), u"Add now"_s);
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

    void testCompareNames() const
    {
        QVERIFY(compareNames(u"Week 2"_s, u"Week 10"_s) < 0);
        QVERIFY(compareNames(u"Week 10"_s, u"Week 2"_s) > 0);
        QVERIFY(compareNames(u"week 02"_s, u"Week 2"_s) != 0);
        QVERIFY(compareNames(u"apple"_s, u"Banana"_s) < 0);
        QVERIFY(compareNames(u"file-9.bin"_s, u"file-10.bin"_s) < 0);
        QVERIFY(compareNames(u"a"_s, u"ab"_s) < 0);
        QCOMPARE(compareNames(u"same"_s, u"same"_s), 0);
    }

    void testBuildFileTree() const
    {
        const QStringList paths
        {
            u"Week 10/Notes.txt"_s,
            u"Week 2/Exercises/exercise-2.py"_s,
            u"README.md"_s,
            u"Week 2/Lecture 02.mp4"_s,
            u"Week 2/Exercises/exercise-1.py"_s,
            u"Week 2/Exercises/Deep/x.bin"_s,
            u"About.txt"_s
        };
        const FileTree tree = buildFileTree(paths);

        QCOMPARE(tree.folderCount(), 4);
        QVERIFY(tree.hasFolders());
        QCOMPARE(tree.fileNames.at(1), u"exercise-2.py"_s);
        QCOMPARE(tree.folders.at(0).fileCount, 7);

        // the root: folders sorted by name ("Week 2" before "Week 10"), then the files sorted by name
        const FileTree::Folder &root = tree.folders.at(0);
        QCOMPARE(root.folders.size(), 2);
        QCOMPARE(tree.folders.at(root.folders.at(0)).name, u"Week 2"_s);
        QCOMPARE(tree.folders.at(root.folders.at(1)).name, u"Week 10"_s);
        QCOMPARE(root.files, (QList<int> {6, 2}));

        const int week2 = tree.folderByPath(u"Week 2"_s);
        const int exercises = tree.folderByPath(u"Week 2/Exercises"_s);
        const int deep = tree.folderByPath(u"Week 2/Exercises/Deep"_s);
        QVERIFY(week2 > 0);
        QVERIFY(exercises > 0);
        QCOMPARE(tree.folderByPath(u"nothing"_s), -1);
        QCOMPARE(tree.folders.at(week2).depth, 0);
        QCOMPARE(tree.folders.at(exercises).depth, 1);
        QCOMPARE(tree.folders.at(deep).depth, 2);
        QCOMPARE(tree.folders.at(deep).parent, exercises);
        QCOMPARE(tree.folders.at(exercises).name, u"Exercises"_s);
        QCOMPARE(tree.folders.at(week2).fileCount, 4);
        QCOMPARE(tree.folders.at(exercises).fileCount, 3);
        QCOMPARE(tree.folders.at(exercises).files, (QList<int> {4, 1}));
        QCOMPARE(tree.fileFolder.at(5), deep);
        // in the order of the tree: sub-folders first
        QCOMPARE(tree.filesIn(week2), (QList<int> {5, 4, 1, 3}));
        QCOMPARE(tree.filesIn(0).size(), 7);
        QVERIFY(tree.filesIn(99).isEmpty());

        // a torrent without folders
        const FileTree flat = buildFileTree({u"b.iso"_s, u"a.txt"_s});
        QVERIFY(!flat.hasFolders());
        QCOMPARE(flat.folderCount(), 0);
        QCOMPARE(treeRows(flat, {}), (QList<FileTreeRow> {{false, 1, 0}, {false, 0, 0}}));
    }

    void testTreeRows() const
    {
        const FileTree tree = buildFileTree({u"A/a1.txt"_s, u"A/Sub/s1.txt"_s, u"B/b1.txt"_s, u"top.txt"_s});
        const int a = tree.folderByPath(u"A"_s);
        const int sub = tree.folderByPath(u"A/Sub"_s);
        const int b = tree.folderByPath(u"B"_s);

        // top-level folders start open, deeper ones closed
        QVERIFY(startsOpen(tree, a));
        QVERIFY(!startsOpen(tree, sub));
        QVERIFY(!startsOpen(tree, 0));
        QCOMPARE(treeRows(tree, {}), (QList<FileTreeRow> {
            {true, a, 0}, {true, sub, 1}, {false, 0, 1},
            {true, b, 0}, {false, 2, 1},
            {false, 3, 0}}));

        // what the user opened and closed wins
        const QHash<QString, bool> state {{u"A"_s, false}, {u"A/Sub"_s, true}};
        QCOMPARE(treeRows(tree, state), (QList<FileTreeRow> {
            {true, a, 0},
            {true, b, 0}, {false, 2, 1},
            {false, 3, 0}}));
        const QHash<QString, bool> subOpen {{u"A/Sub"_s, true}};
        QCOMPARE(treeRows(tree, subOpen).at(2), (FileTreeRow {false, 1, 2}));

        // a big top-level folder starts closed
        QStringList many;
        for (int i = 0; i < 21; ++i)
            many.append(u"Big/f%1.bin"_s.arg(i));
        const FileTree bigTree = buildFileTree(many);
        QVERIFY(!startsOpen(bigTree, 1));
        QCOMPARE(treeRows(bigTree, {}).size(), 1);
    }

    void testTickState() const
    {
        using P = FilePriority;
        const QList<P> priorities {P::Normal, P::Skipped, P::High, P::Skipped};
        QCOMPARE(tickState({0, 2}, priorities), TickState::On);
        QCOMPARE(tickState({1, 3}, priorities), TickState::Off);
        QCOMPARE(tickState({0, 1}, priorities), TickState::Mixed);
        QCOMPARE(tickState({}, priorities), TickState::Off);
    }

    void testCommonPriority() const
    {
        using P = FilePriority;
        const QList<P> priorities {P::High, P::High, P::Skipped, P::First, P::Normal};
        QCOMPARE(commonPriority({0, 1}, priorities), PriorityBadge::High);
        // skipped files do not count
        QCOMPARE(commonPriority({0, 1, 2}, priorities), PriorityBadge::High);
        QCOMPARE(commonPriority({3}, priorities), PriorityBadge::First);
        QCOMPARE(commonPriority({4}, priorities), PriorityBadge::None);
        QCOMPARE(commonPriority({2}, priorities), PriorityBadge::None);
        QCOMPARE(commonPriority({0, 3}, priorities), PriorityBadge::Mixed);
        QCOMPARE(commonPriority({0, 4}, priorities), PriorityBadge::Mixed);

        QCOMPARE(priorityBadgeText(PriorityBadge::High), u"High"_s);
        QCOMPARE(priorityBadgeText(PriorityBadge::First), u"First"_s);
        QCOMPARE(priorityBadgeText(PriorityBadge::Mixed), u"Mixed"_s);
        QVERIFY(priorityBadgeText(PriorityBadge::None).isEmpty());
        QCOMPARE(priorityBadgeToolTip(PriorityBadge::High), u"High priority"_s);
        QCOMPARE(priorityBadgeToolTip(PriorityBadge::First), u"Downloads before the other files"_s);
        QCOMPARE(priorityBadgeToolTip(PriorityBadge::Mixed), u"Files in this folder have different priorities"_s);

        QCOMPARE(priorityMenuText(P::Normal), u"Normal priority"_s);
        QCOMPARE(priorityMenuText(P::High), u"High priority"_s);
        QCOMPARE(priorityMenuText(P::First), u"Download first"_s);
        QCOMPARE(folderPriorityToastTitle(P::High, 5), u"High priority for 5 files"_s);
        QCOMPARE(folderPriorityToastTitle(P::First, 5), u"Download first for 5 files"_s);
        QCOMPARE(folderPriorityToastTitle(P::Normal, 1), u"Normal priority for 1 file"_s);

        QCOMPARE(folderPriorityNote(5, 5), u"Priority for all 5 files in it"_s);
        QCOMPARE(folderPriorityNote(1, 1), u"Priority for the file in it"_s);
        QCOMPARE(folderPriorityNote(3, 5), u"Priority for the 3 selected files in it"_s);
        QCOMPARE(folderPriorityNote(0, 5), u"Select files in this folder to set a priority"_s);
    }

    void testFolderSummary() const
    {
        using P = FilePriority;
        const QList<qint64> sizes {100 * MB, 300 * MB, 15 * MB, 0};
        const QList<P> priorities {P::Normal, P::High, P::Skipped, P::Normal};

        // half of the ticked bytes are there
        const FolderSummary partly = summarizeFolder({0, 1, 2}, sizes, priorities, {1, (1.0 / 3), 0.2});
        QCOMPARE(partly.fileCount, 3);
        QCOMPARE(partly.tickedCount, 2);
        QCOMPARE(partly.size, (415 * MB));
        QCOMPARE(partly.tickedSize, (400 * MB));
        QCOMPARE(partly.tick, TickState::Mixed);
        QVERIFY(!partly.isDone);
        QVERIFY(qAbs(partly.progress - 0.5) < 0.001);
        QCOMPARE(folderLine(partly), u"3 files · 415 MB"_s);
        QCOMPARE(folderStatus(partly), u"50%"_s);

        const FolderSummary done = summarizeFolder({0, 2}, sizes, priorities, {1, 0, 0.2});
        QVERIFY(done.isDone);
        QCOMPARE(done.progress, 1.0);
        QCOMPARE(folderStatus(done), u"Done"_s);

        // almost complete is not done
        const FolderSummary almost = summarizeFolder({0}, sizes, priorities, {0.9999});
        QVERIFY(!almost.isDone);
        QCOMPARE(folderStatus(almost), u"99%"_s);

        const FolderSummary skipped = summarizeFolder({2}, sizes, priorities, {1, 1, 1});
        QCOMPARE(skipped.tick, TickState::Off);
        QCOMPARE(folderStatus(skipped), u"Skipped"_s);
        QCOMPARE(folderLine(skipped), u"1 file · 15 MB"_s);

        // a file of size 0 does not make a folder look unfinished
        const FolderSummary empty = summarizeFolder({3}, sizes, priorities, {0, 0, 0, 1});
        QVERIFY(empty.isDone);

        // no progress yet: a torrent that is not added
        const FolderSummary picked = summarizeFolder({0, 1}, sizes, priorities, {});
        QCOMPARE(picked.tick, TickState::On);
        QVERIFY(!picked.isDone);
        QCOMPARE(picked.progress, 0.0);
    }

    void testFilesHeader() const
    {
        QCOMPARE(filesHeaderText(13, 5, 13, static_cast<qint64>(1.2 * GB)), u"13 files in 5 folders · all selected, 1.2 GB"_s);
        QCOMPARE(filesHeaderText(13, 5, 8, (640 * MB)), u"13 files in 5 folders · 8 selected, 640 MB"_s);
        QCOMPARE(filesHeaderText(13, 5, 0, 0), u"13 files in 5 folders · none selected"_s);
        QCOMPARE(filesHeaderText(3, 0, 3, (2 * MB)), u"3 files · all selected, 2 MB"_s);
        QCOMPARE(filesHeaderText(1, 1, 1, (2 * MB)), u"1 file in 1 folder · all selected, 2 MB"_s);
        QCOMPARE(selectAllText(13, 13), u"Select none"_s);
        QCOMPARE(selectAllText(13, 12), u"Select all"_s);
        QCOMPARE(selectAllText(13, 0), u"Select all"_s);

        QCOMPARE(filesHelpText(true), u"Click a folder to show or hide what is in it. Untick a file or a folder to skip it."
            " Click a file, ⋯ or right-click for priority and more."_s);
        QCOMPARE(filesHelpText(false), u"Untick a file or a folder to skip it. Click a file, ⋯ or right-click for priority and more."_s);
    }

    void testSavedSelection() const
    {
        const QList<bool> all {true, true, true};
        const QList<bool> some {true, false, true};
        const QList<bool> none {false, false, false};

        // Select none: nothing to keep, but Undo
        const SelectAllResult fromAll = selectAllOrNone(all);
        QCOMPARE(fromAll.wanted, none);
        QVERIFY(!fromAll.rememberBefore);
        QCOMPARE(fromAll.toast, u"No files selected. Nothing downloads now."_s);

        // Select all from the user's own pick: the pick is kept
        const SelectAllResult fromSome = selectAllOrNone(some);
        QCOMPARE(fromSome.wanted, all);
        QVERIFY(fromSome.rememberBefore);
        QCOMPARE(fromSome.toast, u"All 3 files selected."_s);

        // Select all from nothing: no toast
        const SelectAllResult fromNone = selectAllOrNone(none);
        QCOMPARE(fromNone.wanted, all);
        QVERIFY(!fromNone.rememberBefore);
        QVERIFY(fromNone.toast.isEmpty());

        QVERIFY(selectAllOrNone({}).wanted.isEmpty());

        // "Restore my N" shows while the ticks differ from the kept pick
        QCOMPARE(restorableCount(some, all), 2);
        QCOMPARE(restorableCount(some, none), 2);
        QCOMPARE(restorableCount(some, some), 0);
        QCOMPARE(restorableCount({}, all), 0);
        QCOMPARE(restorableCount({true, false}, all), 0);

        QCOMPARE(restoreButtonText(12), u"Restore my 12"_s);
        QCOMPARE(restoreButtonToolTip(12), u"Go back to the 12 files you picked before"_s);
        QCOMPARE(restoredToastTitle(12), u"Your 12 picked files are back."_s);
        QCOMPARE(noFilesSelectedNotice(0), u"No files are selected, so nothing downloads. The torrent is not paused."_s);
        QCOMPARE(noFilesSelectedNotice(12), u"No files are selected, so nothing downloads. The torrent is not paused."
            " Click “Restore my 12” to get your last picks back."_s);
    }

    void testNothingSelectedStatusLine() const
    {
        TorrentSummary summary = makeSummary(SimpleState::Downloading, 0.46, 0);
        summary.totalSize = static_cast<qint64>(1.2 * GB);
        QCOMPARE(statusLine(summary), u"46% of 1.2 GB · no files selected, nothing to download"_s);
        summary.state = SimpleState::Seeding;
        QCOMPARE(statusLine(summary), u"46% of 1.2 GB · no files selected, nothing to download"_s);
        summary.state = SimpleState::Paused;
        summary.isFinished = true;
        QCOMPARE(statusLine(summary), u"Paused at 46% of 1.2 GB"_s);
    }

    void testStateWithNothingWanted() const
    {
        // No file wanted and data missing: the engine says seeding, the interface shows Downloading.
        QCOMPARE(stateWithNothingWanted(SimpleState::Seeding, true, false), SimpleState::Downloading);
        QCOMPARE(filterGroup(stateWithNothingWanted(SimpleState::Seeding, true, false)), FilterGroup::Downloading);
        // All data is there: really seeding.
        QCOMPARE(stateWithNothingWanted(SimpleState::Seeding, true, true), SimpleState::Seeding);
        // Some files are wanted: the engine state stays.
        QCOMPARE(stateWithNothingWanted(SimpleState::Seeding, false, false), SimpleState::Seeding);
        // Other states do not change.
        for (const SimpleState state : {SimpleState::Downloading, SimpleState::Paused, SimpleState::Stalled
                , SimpleState::Error, SimpleState::Checking, SimpleState::FetchingMetadata, SimpleState::Queued})
        {
            QCOMPARE(stateWithNothingWanted(state, true, false), state);
            QCOMPARE(stateWithNothingWanted(state, true, true), state);
        }
    }
};

QTEST_APPLESS_MAIN(TestMinimalUtils)
#include "testminimalutils.moc"
