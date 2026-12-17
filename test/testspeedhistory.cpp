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

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTest>

#include "base/global.h"
#include "gui/minimal/speedsamples.h"
#include "gui/minimal/speedtimeline.h"

namespace
{
    // 2026-12-17 10:00:00 UTC, the start of an hour
    const qint64 T0 = 1797501600;

    using Range = SpeedTimeline::Range;

    // Adds one sample per second from `from` to `to` (not included) with the same speeds.
    void fill(SpeedTimeline &timeline, const qint64 from, const qint64 to, const qint64 download, const qint64 upload)
    {
        for (qint64 time = from; time < to; ++time)
            timeline.add(time, download, upload);
    }
}

class TestSpeedHistory final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestSpeedHistory)

public:
    TestSpeedHistory() = default;

private slots:
    void testRing() const
    {
        SpeedSamples::Ring ring {4};
        QCOMPARE(ring.capacity(), 4);
        QCOMPARE(ring.count(), 0);
        QCOMPARE(ring.last(), 0);
        QCOMPARE(ring.values(), (QList<qint64> {0, 0, 0, 0}));

        ring.push(10);
        ring.push(20);
        QCOMPARE(ring.count(), 2);
        QCOMPARE(ring.last(), 20);
        QCOMPARE(ring.values(), (QList<qint64> {0, 0, 10, 20}));

        ring.push(30);
        ring.push(40);
        ring.push(50);
        QCOMPARE(ring.count(), 4);
        QCOMPARE(ring.values(), (QList<qint64> {20, 30, 40, 50}));
        QCOMPARE(ring.last(), 50);

        ring.clear();
        QCOMPARE(ring.count(), 0);
        QCOMPARE(ring.values(), (QList<qint64> {0, 0, 0, 0}));

        const SpeedSamples::Ring defaultRing;
        QCOMPARE(defaultRing.values().size(), 60);

        // a capacity below 1 is raised to 1
        SpeedSamples::Ring tiny {0};
        tiny.push(1);
        tiny.push(2);
        QCOMPARE(tiny.values(), (QList<qint64> {2}));
    }

    void testSmoothed() const
    {
        QCOMPARE(SpeedSamples::smoothed({}), 0);
        QCOMPARE(SpeedSamples::smoothed({90}), 90);
        QCOMPARE(SpeedSamples::smoothed({90, 30}), 60);
        QCOMPARE(SpeedSamples::smoothed({90, 30, 60}), 60);
        QCOMPARE(SpeedSamples::smoothed({1000, 90, 30, 60}), 60);
        QCOMPARE(SpeedSamples::smoothed({1000, 90, 30, 60}, 4), 295);
        QCOMPARE(SpeedSamples::smoothed({10, 20}, 1), 20);
        QCOMPARE(SpeedSamples::smoothed({10, 20}, 0), 20);
    }

    void testFileSpeeds() const
    {
        const QList<qint64> sizes {1000000, 2000000, 500000, 800000};
        const QList<bool> skipped {false, false, false, true};
        const QList<qreal> before {0.10, 1.0, 0.50, 0.0};
        const QList<qreal> after {0.20, 1.0, 0.40, 0.5};

        // file 0: 10% of 1 000 000 bytes in one second
        // file 1: complete; file 2: went back (recheck); file 3: skipped
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, skipped, 1000), (QList<qint64> {100000, 0, 0, 0}));
        // the same progress in two seconds is half the speed
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, skipped, 2000), (QList<qint64> {50000, 0, 0, 0}));
        // and in half a second it is twice the speed
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, skipped, 500), (QList<qint64> {200000, 0, 0, 0}));

        // a file that completes in this sample still counts
        QCOMPARE(SpeedSamples::fileSpeeds({0.9}, {1.0}, {1000}, {false}, 1000), (QList<qint64> {100}));

        // no time passed
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, skipped, 0), (QList<qint64> {0, 0, 0, 0}));
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, skipped, -5), (QList<qint64> {0, 0, 0, 0}));
        // the file list changed between samples
        QCOMPARE(SpeedSamples::fileSpeeds({0.1}, after, sizes, skipped, 1000), (QList<qint64> {0, 0, 0, 0}));
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, {1000}, skipped, 1000), (QList<qint64> {0, 0, 0, 0}));
        QCOMPARE(SpeedSamples::fileSpeeds(before, after, sizes, {false}, 1000), (QList<qint64> {0, 0, 0, 0}));
        // nothing to sample
        QCOMPARE(SpeedSamples::fileSpeeds({}, {}, {}, {}, 1000), QList<qint64>());
    }

    void testSmoothedFileHistory() const
    {
        // what SpeedHistory does per file: keep three raw samples, store their mean
        QList<qint64> raw;
        SpeedSamples::Ring history {5};
        for (const qint64 speed : {300, 600, 900, 0, 0, 0})
        {
            raw.append(speed);
            if (raw.size() > 3)
                raw.removeFirst();
            history.push(SpeedSamples::smoothed(raw));
        }
        QCOMPARE(history.values(), (QList<qint64> {450, 600, 500, 300, 0}));
    }

    void testTimelineEmpty() const
    {
        const SpeedTimeline timeline {T0};
        QCOMPARE(timeline.startTime(), T0);
        QCOMPARE(timeline.lastTime(), -1);
        QCOMPARE(timeline.series(Range::LastMinute).download, QList<qint64>(60, 0));
        QCOMPARE(timeline.series(Range::LastHour).upload, QList<qint64>(60, 0));
        // nothing is known since it was added: only the minute so far, which is empty
        QCOMPARE(timeline.series(Range::SinceAdded).download, QList<qint64> {0});
        QVERIFY(!timeline.hasUnsavedSpeed());
    }

    void testTimelineSeconds() const
    {
        SpeedTimeline timeline {T0};
        timeline.add(T0, 100, 10);
        timeline.add((T0 + 1), 200, 20);
        // a second sample for the same second is ignored
        timeline.add((T0 + 1), 999, 999);
        // two seconds without a sample count as 0
        timeline.add((T0 + 4), 300, 30);

        const SpeedTimeline::Series minute = timeline.series(Range::LastMinute);
        QCOMPARE(minute.download.size(), 60);
        QCOMPARE(minute.download.mid(55), (QList<qint64> {100, 200, 0, 0, 300}));
        QCOMPARE(minute.upload.mid(55), (QList<qint64> {10, 20, 0, 0, 30}));
        QCOMPARE(minute.pointSeconds, 1);
        QCOMPARE(minute.firstTime, (T0 + 4 - 59));
        QCOMPARE(timeline.lastTime(), (T0 + 4));
        QVERIFY(timeline.hasUnsavedSpeed());
        timeline.markSaved();
        QVERIFY(!timeline.hasUnsavedSpeed());
        timeline.add((T0 + 5), 0, 0);
        QVERIFY(!timeline.hasUnsavedSpeed());

        // a pause of more than a minute empties the last minute
        timeline.add((T0 + 500), 7, 0);
        QCOMPARE(timeline.series(Range::LastMinute).download, (QList<qint64>(59, 0) << 7));
    }

    void testTimelineMinutes() const
    {
        SpeedTimeline timeline {T0};
        fill(timeline, T0, (T0 + 60), 600, 60);  // minute 0: 600 B/s
        fill(timeline, (T0 + 60), (T0 + 90), 300, 0);  // minute 1: half a minute of samples, 300 B/s
        // minute 2 has no samples at all; minute 3 is the minute so far
        timeline.add((T0 + 185), 900, 90);

        const SpeedTimeline::Series hour = timeline.series(Range::LastHour);
        QCOMPARE(hour.download.size(), 60);
        QCOMPARE(hour.download.mid(56), (QList<qint64> {600, 300, 0, 900}));
        QCOMPARE(hour.upload.mid(56), (QList<qint64> {60, 0, 0, 90}));
        QCOMPARE(hour.download.first(), 0);
        QCOMPARE(hour.pointSeconds, 60);
        QCOMPARE(hour.firstTime, (T0 + 180 - (59 * 60)));

        // younger than an hour: "since added" shows the minutes from the first sample on
        const SpeedTimeline::Series since = timeline.series(Range::SinceAdded);
        QCOMPARE(since.download, (QList<qint64> {600, 300, 0, 900}));
        QCOMPARE(since.firstTime, T0);
        QCOMPARE(since.pointSeconds, 60);
    }

    void testTimelineHours() const
    {
        SpeedTimeline timeline {T0};
        fill(timeline, T0, (T0 + 3600), 1000, 100);  // hour 0
        fill(timeline, (T0 + 3600), (T0 + 5400), 2000, 0);  // half of hour 1 ...
        fill(timeline, (T0 + 5400), (T0 + 7200), 0, 0);  // ... and nothing in the other half
        timeline.add((T0 + 7200), 500, 50);  // the first second of hour 2

        const SpeedTimeline::Series since = timeline.series(Range::SinceAdded);
        QCOMPARE(since.download, (QList<qint64> {1000, 1000, 500}));
        QCOMPARE(since.upload, (QList<qint64> {100, 0, 50}));
        QCOMPARE(since.firstTime, T0);
        QCOMPARE(since.pointSeconds, 3600);
        QCOMPARE(timeline.hoursPerPoint(), 1);

        // the last hour: 29 minutes of 0, the minute so far
        const SpeedTimeline::Series hour = timeline.series(Range::LastHour);
        QCOMPARE(hour.download.mid(28, 3), (QList<qint64> {2000, 0, 0}));
        QCOMPARE(hour.download.last(), 500);
    }

    void testTimelineIdleTime() const
    {
        SpeedTimeline timeline {T0};
        fill(timeline, T0, (T0 + 60), 600, 0);
        // sTorrent was closed for three days and a bit
        const qint64 back = T0 + (3 * 24 * 3600) + 600;
        timeline.add(back, 1200, 0);

        const SpeedTimeline::Series since = timeline.series(Range::SinceAdded);
        // hour 0 had one minute of 600 B/s and 59 minutes of nothing; 71 hours of nothing; the hour so far
        QCOMPARE(since.download.size(), 73);
        QCOMPARE(since.download.first(), 10);
        QCOMPARE(since.download.mid(1, 71), QList<qint64>(71, 0));
        QCOMPARE(since.download.last(), 1200 / 11);
        QCOMPARE(since.firstTime, T0);

        // nothing came in the last hour, except the minute so far
        QCOMPARE(timeline.series(Range::LastHour).download, (QList<qint64>(59, 0) << 1200));
        QCOMPARE(timeline.series(Range::LastMinute).download, (QList<qint64>(59, 0) << 1200));
    }

    void testTimelineCoarserWhenFull() const
    {
        SpeedTimeline timeline {T0};
        // one sample per hour: an hour with one minute of 6000 B/s has an average of 100 B/s
        const int hours = SpeedTimeline::MAX_LONG_POINTS + 1;
        for (int hour = 0; hour < hours; ++hour)
            timeline.add((T0 + (hour * 3600)), ((hour % 2) ? 18000 : 6000), 0);
        timeline.add((T0 + (hours * 3600)), 0, 0);

        // 721 hours do not fit: two hours became one point
        QCOMPARE(timeline.hoursPerPoint(), 2);
        const SpeedTimeline::Series since = timeline.series(Range::SinceAdded);
        QCOMPARE(since.pointSeconds, (2 * 3600));
        QCOMPARE(since.firstTime, T0);
        // 360 pairs, then the odd hour together with the hour so far
        QCOMPARE(since.download.size(), 361);
        QCOMPARE(since.download.first(), 200);
        QCOMPARE(since.download.at(359), 200);
        QCOMPARE(since.download.last(), (100 + 0) / 2);

        // a long pause keeps the number of points in bounds
        timeline.add((T0 + (5 * 365 * 24 * 3600)), 0, 0);
        QVERIFY(timeline.series(Range::SinceAdded).download.size() <= (SpeedTimeline::MAX_LONG_POINTS + 1));
        QVERIFY(timeline.hoursPerPoint() > 2);
        QCOMPARE(timeline.series(Range::SinceAdded).firstTime, T0);
    }

    void testTimelineClockGoesBack() const
    {
        SpeedTimeline timeline {T0};
        fill(timeline, T0, (T0 + 10), 100, 0);
        // a small step back is ignored
        timeline.add((T0 + 5), 999, 0);
        QCOMPARE(timeline.lastTime(), (T0 + 9));
        // a big one goes on from the new time
        timeline.add((T0 - 3600), 200, 0);
        QCOMPARE(timeline.lastTime(), (T0 - 3600));
        QCOMPARE(timeline.series(Range::LastMinute).download.last(), 200);
        timeline.add((T0 - 3599), 300, 0);
        QCOMPARE(timeline.series(Range::LastMinute).download.mid(58), (QList<qint64> {200, 300}));
    }

    void testTimelineSaveAndLoad() const
    {
        SpeedTimeline timeline {T0};
        fill(timeline, T0, (T0 + 3600 + 75), 1000, 100);
        fill(timeline, (T0 + 3600 + 75), (T0 + 3600 + 130), 50, 5);

        // through text, as on the disk
        const QByteArray text = QJsonDocument(timeline.toJson()).toJson(QJsonDocument::Compact);
        const SpeedTimeline loaded = SpeedTimeline::fromJson(QJsonDocument::fromJson(text).object(), 0);
        QCOMPARE(loaded.startTime(), T0);
        QCOMPARE(loaded.lastTime(), timeline.lastTime());
        for (const Range range : {Range::LastMinute, Range::LastHour, Range::SinceAdded})
        {
            const SpeedTimeline::Series expected = timeline.series(range);
            const SpeedTimeline::Series actual = loaded.series(range);
            QCOMPARE(actual.download, expected.download);
            QCOMPARE(actual.upload, expected.upload);
            QCOMPARE(actual.firstTime, expected.firstTime);
            QCOMPARE(actual.pointSeconds, expected.pointSeconds);
        }
        QVERIFY(!loaded.hasUnsavedSpeed());

        // both go on the same way
        SpeedTimeline continued = loaded;
        fill(timeline, (T0 + 7200), (T0 + 7260), 10, 1);
        fill(continued, (T0 + 7200), (T0 + 7260), 10, 1);
        QCOMPARE(continued.series(Range::SinceAdded).download, timeline.series(Range::SinceAdded).download);
        QCOMPARE(continued.series(Range::LastHour).upload, timeline.series(Range::LastHour).upload);

        // a damaged or unknown file gives an empty history from the given start
        QJsonObject damaged = timeline.toJson();
        damaged[u"secondsDown"_s] = QJsonArray {1, 2, 3};
        QCOMPARE(SpeedTimeline::fromJson(damaged, 42).startTime(), 42);
        QCOMPARE(SpeedTimeline::fromJson(damaged, 42).lastTime(), -1);
        QJsonObject newer = timeline.toJson();
        newer[u"version"_s] = 99;
        QCOMPARE(SpeedTimeline::fromJson(newer, 42).lastTime(), -1);
        QCOMPARE(SpeedTimeline::fromJson({}, 7).startTime(), 7);
    }
};

QTEST_APPLESS_MAIN(TestSpeedHistory)
#include "testspeedhistory.moc"
