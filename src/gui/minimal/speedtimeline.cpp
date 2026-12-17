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

#include "speedtimeline.h"

#include <algorithm>

#include <QJsonArray>

#include "base/global.h"

namespace
{
    const int VERSION = 1;
    const qint64 MINUTE = 60;
    const qint64 HOUR = 3600;
    // A clock that jumps back by more than this starts the minute and the hour anew.
    const qint64 CLOCK_JUMP = 120;

    qint64 floorTo(const qint64 time, const qint64 step)
    {
        const qint64 rest = time % step;
        return time - ((rest < 0) ? (rest + step) : rest);
    }

    qint64 average(const qint64 sum, const qint64 count)
    {
        return (count > 0) ? (sum / count) : 0;
    }

    QJsonArray toArray(const QList<qint64> &values)
    {
        QJsonArray array;
        for (const qint64 value : values)
            array.append(value);
        return array;
    }

    QList<qint64> toList(const QJsonValue &value)
    {
        QList<qint64> list;
        const QJsonArray array = value.toArray();
        list.reserve(array.size());
        for (const QJsonValue &item : array)
            list.append(std::max<qint64>(0, item.toInteger()));
        return list;
    }
}

SpeedTimeline::SpeedTimeline(const qint64 startTime)
    : m_startTime {startTime}
{
}

void SpeedTimeline::add(const qint64 time, const qint64 download, const qint64 upload)
{
    if (m_lastTime >= 0)
    {
        if (time == m_lastTime)
            return;

        if (time < m_lastTime)
        {
            // The clock went back. A small step is ignored; after a big one the history goes on from the new time.
            if ((m_lastTime - time) < CLOCK_JUMP)
                return;
            m_lastTime = time - 1;
            m_minuteStart = floorTo(time, MINUTE);
            m_hourStart = floorTo(m_minuteStart, HOUR);
        }

        // seconds without a sample
        const qint64 missing = std::min<qint64>((time - m_lastTime - 1), SECONDS);
        for (qint64 i = 0; i < missing; ++i)
        {
            m_secondsDown.push(0);
            m_secondsUp.push(0);
        }
    }

    if (m_minuteStart < 0)
    {
        m_minuteStart = floorTo(time, MINUTE);
        m_hourStart = floorTo(m_minuteStart, HOUR);
    }

    const qint64 downloadValue = std::max<qint64>(0, download);
    const qint64 uploadValue = std::max<qint64>(0, upload);
    m_secondsDown.push(downloadValue);
    m_secondsUp.push(uploadValue);

    advanceTo(floorTo(time, MINUTE));
    m_minute.download += downloadValue;
    m_minute.upload += uploadValue;
    ++m_minute.count;

    m_lastTime = time;
    if ((downloadValue > 0) || (uploadValue > 0))
        m_unsavedSpeed = true;
}

SpeedTimeline::Series SpeedTimeline::series(const Range range) const
{
    Series result;
    switch (range)
    {
    case Range::LastMinute:
        result.download = m_secondsDown.values();
        result.upload = m_secondsUp.values();
        result.pointSeconds = 1;
        result.firstTime = ((m_lastTime >= 0) ? m_lastTime : m_startTime) - (SECONDS - 1);
        break;

    case Range::LastHour:
    case Range::SinceAdded:
        {
            const bool byMinute = (range == Range::LastHour) || (m_longDown.isEmpty() && (m_longPartial.count == 0));
            const qint64 currentMinuteStart = (m_minuteStart >= 0) ? m_minuteStart : floorTo(m_startTime, MINUTE);
            if (byMinute)
            {
                // the minutes before this one, and the minute so far
                const int shown = (range == Range::LastHour) ? (MINUTES - 1) : std::min(m_minuteCount, (MINUTES - 1));
                result.download = m_minutesDown.values().mid(MINUTES - shown);
                result.upload = m_minutesUp.values().mid(MINUTES - shown);
                result.download.append(average(m_minute.download, m_minute.count));
                result.upload.append(average(m_minute.upload, m_minute.count));
                result.pointSeconds = MINUTE;
                result.firstTime = currentMinuteStart - (shown * MINUTE);
                break;
            }

            result.download = m_longDown;
            result.upload = m_longUp;
            // the hours that do not fill a point yet, and the hour so far, are the last point
            qint64 hourDown = m_hour.download;
            qint64 hourUp = m_hour.upload;
            qint64 hourCount = m_hour.count;
            if (m_minute.count > 0)
            {
                hourDown += average(m_minute.download, m_minute.count);
                hourUp += average(m_minute.upload, m_minute.count);
                ++hourCount;
            }
            const qint64 lastCount = m_longPartial.count + ((hourCount > 0) ? 1 : 0);
            if (lastCount > 0)
            {
                result.download.append(average((m_longPartial.download + average(hourDown, hourCount)), lastCount));
                result.upload.append(average((m_longPartial.upload + average(hourUp, hourCount)), lastCount));
            }
            result.pointSeconds = m_hoursPerPoint * HOUR;
            result.firstTime = m_hourStart - (((m_longDown.size() * m_hoursPerPoint) + m_longPartial.count) * HOUR);
        }
        break;
    }
    return result;
}

qint64 SpeedTimeline::startTime() const
{
    return m_startTime;
}

qint64 SpeedTimeline::lastTime() const
{
    return m_lastTime;
}

int SpeedTimeline::hoursPerPoint() const
{
    return m_hoursPerPoint;
}

bool SpeedTimeline::hasUnsavedSpeed() const
{
    return m_unsavedSpeed;
}

void SpeedTimeline::markSaved()
{
    m_unsavedSpeed = false;
}

QJsonObject SpeedTimeline::toJson() const
{
    const auto sum = [](const Sum &value) { return QJsonArray {value.download, value.upload, value.count}; };
    return {
        {u"version"_s, VERSION},
        {u"start"_s, m_startTime},
        {u"last"_s, m_lastTime},
        {u"minuteStart"_s, m_minuteStart},
        {u"hourStart"_s, m_hourStart},
        {u"secondsDown"_s, toArray(m_secondsDown.values())},
        {u"secondsUp"_s, toArray(m_secondsUp.values())},
        {u"minutesDown"_s, toArray(m_minutesDown.values())},
        {u"minutesUp"_s, toArray(m_minutesUp.values())},
        {u"minuteCount"_s, m_minuteCount},
        {u"minute"_s, sum(m_minute)},
        {u"hour"_s, sum(m_hour)},
        {u"hoursPerPoint"_s, m_hoursPerPoint},
        {u"longDown"_s, toArray(m_longDown)},
        {u"longUp"_s, toArray(m_longUp)},
        {u"partial"_s, sum(m_longPartial)}
    };
}

SpeedTimeline SpeedTimeline::fromJson(const QJsonObject &json, const qint64 fallbackStart)
{
    const auto toSum = [](const QJsonValue &value, Sum &sum) -> bool
    {
        const QList<qint64> list = toList(value);
        if (list.size() != 3)
            return false;
        sum = {list[0], list[1], list[2]};
        return true;
    };

    if (json.value(u"version"_s).toInt() != VERSION)
        return SpeedTimeline(fallbackStart);

    SpeedTimeline timeline {json.value(u"start"_s).toInteger(fallbackStart)};
    timeline.m_lastTime = json.value(u"last"_s).toInteger(-1);
    timeline.m_minuteStart = json.value(u"minuteStart"_s).toInteger(-1);
    timeline.m_hourStart = json.value(u"hourStart"_s).toInteger(-1);
    timeline.m_minuteCount = std::clamp(json.value(u"minuteCount"_s).toInt(), 0, MINUTES);
    timeline.m_hoursPerPoint = json.value(u"hoursPerPoint"_s).toInt(1);
    timeline.m_longDown = toList(json.value(u"longDown"_s));
    timeline.m_longUp = toList(json.value(u"longUp"_s));

    const QList<qint64> secondsDown = toList(json.value(u"secondsDown"_s));
    const QList<qint64> secondsUp = toList(json.value(u"secondsUp"_s));
    const QList<qint64> minutesDown = toList(json.value(u"minutesDown"_s));
    const QList<qint64> minutesUp = toList(json.value(u"minutesUp"_s));

    const bool timesAgree = (timeline.m_lastTime < 0)
            ? ((timeline.m_minuteStart < 0) && (timeline.m_hourStart < 0))
            : ((timeline.m_minuteStart == floorTo(timeline.m_lastTime, MINUTE)) && (timeline.m_hourStart == floorTo(timeline.m_minuteStart, HOUR)));
    const bool isPowerOfTwo = (timeline.m_hoursPerPoint > 0) && ((timeline.m_hoursPerPoint & (timeline.m_hoursPerPoint - 1)) == 0);
    const bool isValid = timesAgree && isPowerOfTwo
            && (secondsDown.size() == SECONDS) && (secondsUp.size() == SECONDS)
            && (minutesDown.size() == MINUTES) && (minutesUp.size() == MINUTES)
            && (timeline.m_longDown.size() == timeline.m_longUp.size()) && (timeline.m_longDown.size() <= MAX_LONG_POINTS)
            && toSum(json.value(u"minute"_s), timeline.m_minute)
            && toSum(json.value(u"hour"_s), timeline.m_hour)
            && toSum(json.value(u"partial"_s), timeline.m_longPartial)
            && (timeline.m_longPartial.count < timeline.m_hoursPerPoint);
    if (!isValid)
        return SpeedTimeline(fallbackStart);

    for (int i = 0; i < SECONDS; ++i)
    {
        timeline.m_secondsDown.push(secondsDown[i]);
        timeline.m_secondsUp.push(secondsUp[i]);
    }
    for (int i = 0; i < MINUTES; ++i)
    {
        timeline.m_minutesDown.push(minutesDown[i]);
        timeline.m_minutesUp.push(minutesUp[i]);
    }
    return timeline;
}

void SpeedTimeline::advanceTo(const qint64 minute)
{
    while (m_minuteStart < minute)
    {
        closeMinute();
        m_minuteStart += MINUTE;
        if (m_minuteStart < (m_hourStart + HOUR))
            continue;

        closeHour();
        m_hourStart += HOUR;

        // Whole hours without a sample (sTorrent was closed) are added at once.
        const qint64 idleHours = (minute - m_hourStart) / HOUR;
        if (idleHours > 0)
        {
            appendIdleHours(idleHours);
            m_hourStart += idleHours * HOUR;
            m_minuteStart = m_hourStart;
            // nothing came in the last hour
            for (int i = 0; i < MINUTES; ++i)
            {
                m_minutesDown.push(0);
                m_minutesUp.push(0);
            }
            m_minuteCount = MINUTES;
        }
    }
}

void SpeedTimeline::closeMinute()
{
    const qint64 download = average(m_minute.download, m_minute.count);
    const qint64 upload = average(m_minute.upload, m_minute.count);
    m_minute = {};

    m_minutesDown.push(download);
    m_minutesUp.push(upload);
    m_minuteCount = std::min((m_minuteCount + 1), MINUTES);

    m_hour.download += download;
    m_hour.upload += upload;
    ++m_hour.count;
}

void SpeedTimeline::closeHour()
{
    appendHour(average(m_hour.download, m_hour.count), average(m_hour.upload, m_hour.count));
    m_hour = {};
}

void SpeedTimeline::appendHour(const qint64 download, const qint64 upload)
{
    m_longPartial.download += download;
    m_longPartial.upload += upload;
    ++m_longPartial.count;
    if (m_longPartial.count < m_hoursPerPoint)
        return;

    m_longDown.append(average(m_longPartial.download, m_longPartial.count));
    m_longUp.append(average(m_longPartial.upload, m_longPartial.count));
    m_longPartial = {};
    if (m_longDown.size() <= MAX_LONG_POINTS)
        return;

    // Too many points: two neighbours become one, and a point covers twice the time from now on.
    QList<qint64> down;
    QList<qint64> up;
    const qsizetype pairs = m_longDown.size() / 2;
    down.reserve(pairs);
    up.reserve(pairs);
    for (qsizetype i = 0; i < pairs; ++i)
    {
        down.append((m_longDown[2 * i] + m_longDown[(2 * i) + 1]) / 2);
        up.append((m_longUp[2 * i] + m_longUp[(2 * i) + 1]) / 2);
    }
    if ((m_longDown.size() % 2) != 0)
    {
        // the odd point is the start of the next one
        m_longPartial = {(m_longDown.last() * m_hoursPerPoint), (m_longUp.last() * m_hoursPerPoint), m_hoursPerPoint};
    }
    m_longDown = down;
    m_longUp = up;
    m_hoursPerPoint *= 2;
}

void SpeedTimeline::appendIdleHours(qint64 count)
{
    while (count > 0)
    {
        if ((m_longPartial.count == 0) && (count >= m_hoursPerPoint) && (m_longDown.size() < MAX_LONG_POINTS))
        {
            // a whole point of nothing
            m_longDown.append(0);
            m_longUp.append(0);
            count -= m_hoursPerPoint;
            continue;
        }

        appendHour(0, 0);
        --count;
    }
}
