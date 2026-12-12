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

#include <algorithm>

#include <QtTypes>
#include <QList>

// The arithmetic behind SpeedHistory. No engine types, so it can be unit-tested alone.
namespace SpeedSamples
{
    // Keeps the newest `capacity` values. values() is always `capacity` long, oldest first, padded with zeros in front.
    class Ring
    {
    public:
        explicit Ring(const int capacity = 60)
            : m_capacity {std::max(capacity, 1)}
        {
        }

        void push(const qint64 value)
        {
            if (m_values.size() == m_capacity)
                m_values.removeFirst();
            m_values.append(value);
        }

        QList<qint64> values() const
        {
            QList<qint64> result(m_capacity - m_values.size(), 0);
            result.append(m_values);
            return result;
        }

        qint64 last() const
        {
            return m_values.isEmpty() ? 0 : m_values.last();
        }

        int count() const
        {
            return static_cast<int>(m_values.size());
        }

        int capacity() const
        {
            return m_capacity;
        }

        void clear()
        {
            m_values.clear();
        }

    private:
        int m_capacity;
        QList<qint64> m_values;
    };

    // The mean of the last `window` values. Fewer values are averaged as they are. Empty input gives 0.
    inline qint64 smoothed(const QList<qint64> &values, const int window = 3)
    {
        const qsizetype count = std::min<qsizetype>(values.size(), std::max(window, 1));
        if (count == 0)
            return 0;

        qint64 sum = 0;
        for (qsizetype i = (values.size() - count); i < values.size(); ++i)
            sum += values[i];
        return sum / count;
    }

    // Bytes per second of each file between two samples of its progress (0..1).
    // A file gives 0 when it is skipped, when it is complete, when its progress went back
    // (a recheck), or when no time passed. The lists may differ in length after the
    // file list changed; then every file gives 0.
    inline QList<qint64> fileSpeeds(const QList<qreal> &previousProgress, const QList<qreal> &currentProgress
            , const QList<qint64> &fileSizes, const QList<bool> &skipped, const qint64 elapsedMilliseconds)
    {
        const qsizetype count = currentProgress.size();
        QList<qint64> speeds(count, 0);
        if ((elapsedMilliseconds <= 0) || (previousProgress.size() != count)
                || (fileSizes.size() != count) || (skipped.size() != count))
        {
            return speeds;
        }

        for (qsizetype i = 0; i < count; ++i)
        {
            if (skipped[i] || (previousProgress[i] >= 1))
                continue;

            const qreal delta = currentProgress[i] - previousProgress[i];
            if (delta <= 0)
                continue;

            const qreal bytes = delta * static_cast<qreal>(fileSizes[i]);
            speeds[i] = qRound64((bytes * 1000) / static_cast<qreal>(elapsedMilliseconds));
        }
        return speeds;
    }
}
