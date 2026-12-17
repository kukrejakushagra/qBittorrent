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
#include <QJsonObject>
#include <QList>

#include "speedsamples.h"

// The speed history of one torrent, in three resolutions: every second for the last minute,
// one average per minute for the last hour, and one average per hour since the torrent was added.
// Very old history is kept at a coarser resolution: when there are too many hours, two neighbours
// become one point. The times are seconds since the epoch; the class has no clock of its own,
// so that it can be unit-tested. Time where no sample came (sTorrent was closed) counts as 0 B/s.
class SpeedTimeline
{
public:
    static constexpr int SECONDS = 60;
    static constexpr int MINUTES = 60;
    // The most points kept for "since added". At one per hour this is 30 days.
    static constexpr int MAX_LONG_POINTS = 720;

    enum class Range
    {
        LastMinute,
        LastHour,
        SinceAdded
    };

    struct Series
    {
        QList<qint64> download;
        QList<qint64> upload;
        // The time the first point starts and the time one point covers, in seconds.
        qint64 firstTime = 0;
        qint64 pointSeconds = 1;
    };

    // `startTime` is when the history starts, normally the time the torrent was added.
    explicit SpeedTimeline(qint64 startTime = 0);

    // One sample, normally once per second. A sample for a second that already has one is ignored.
    void add(qint64 time, qint64 download, qint64 upload);

    // Last minute: SECONDS values. Last hour: MINUTES values, the last one is the minute so far.
    // Both start with zeros where nothing is known. Since added: from the first sample on, one point
    // per hour (or more hours, see hoursPerPoint()), the last one is the hour so far. While the history
    // is younger than one hour, one point per minute.
    Series series(Range range) const;

    qint64 startTime() const;
    // The time of the newest sample, or -1.
    qint64 lastTime() const;
    int hoursPerPoint() const;
    // True when a sample other than 0 came since the last call of markSaved().
    bool hasUnsavedSpeed() const;
    void markSaved();

    QJsonObject toJson() const;
    // An invalid or unknown object gives an empty history that starts at `fallbackStart`.
    static SpeedTimeline fromJson(const QJsonObject &json, qint64 fallbackStart);

private:
    struct Sum
    {
        qint64 download = 0;
        qint64 upload = 0;
        qint64 count = 0;
    };

    void advanceTo(qint64 minute);
    void closeMinute();
    void closeHour();
    void appendHour(qint64 download, qint64 upload);
    void appendIdleHours(qint64 count);

    qint64 m_startTime = 0;
    qint64 m_lastTime = -1;
    qint64 m_minuteStart = -1;
    qint64 m_hourStart = -1;
    bool m_unsavedSpeed = false;

    SpeedSamples::Ring m_secondsDown {SECONDS};
    SpeedSamples::Ring m_secondsUp {SECONDS};
    SpeedSamples::Ring m_minutesDown {MINUTES};
    SpeedSamples::Ring m_minutesUp {MINUTES};
    // minutes of the history so far, at most MINUTES; tells how many of the minute values are real
    int m_minuteCount = 0;
    Sum m_minute;  // the samples of the current minute
    Sum m_hour;  // the minute averages of the current hour

    int m_hoursPerPoint = 1;
    QList<qint64> m_longDown;
    QList<qint64> m_longUp;
    Sum m_longPartial;  // hour averages that do not fill a point yet
};
