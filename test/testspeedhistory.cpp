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

#include <QList>
#include <QObject>
#include <QTest>

#include "base/global.h"
#include "gui/minimal/speedsamples.h"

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
};

QTEST_APPLESS_MAIN(TestSpeedHistory)
#include "testspeedhistory.moc"
