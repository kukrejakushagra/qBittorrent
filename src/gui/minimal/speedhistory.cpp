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

#include "speedhistory.h"

#include <chrono>

#include <QTimer>

#include "base/bittorrent/downloadpriority.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"

using namespace std::chrono_literals;

namespace
{
    const int SMOOTHING_WINDOW = 3;
}

SpeedHistory::SpeedHistory(QObject *parent)
    : QObject(parent)
    , m_timer {new QTimer(this)}
{
    if (const auto *session = BitTorrent::Session::instance())
    {
        connect(session, &BitTorrent::Session::torrentAboutToBeRemoved
                , this, &SpeedHistory::handleTorrentAboutToBeRemoved);
    }

    m_timer->setInterval(1s);
    connect(m_timer, &QTimer::timeout, this, &SpeedHistory::sample);
    m_timer->start();
}

QList<qint64> SpeedHistory::downloadHistory(const BitTorrent::TorrentID &id) const
{
    const auto iter = m_rates.constFind(id);
    return (iter != m_rates.cend()) ? iter->download.values() : QList<qint64>(LENGTH, 0);
}

QList<qint64> SpeedHistory::uploadHistory(const BitTorrent::TorrentID &id) const
{
    const auto iter = m_rates.constFind(id);
    return (iter != m_rates.cend()) ? iter->upload.values() : QList<qint64>(LENGTH, 0);
}

void SpeedHistory::setWatchedTorrent(const BitTorrent::TorrentID &id)
{
    if (id == m_watchedID)
        return;

    m_watchedID = id;
    resetWatchedData();
}

BitTorrent::TorrentID SpeedHistory::watchedTorrent() const
{
    return m_watchedID;
}

QList<qint64> SpeedHistory::fileSpeeds() const
{
    QList<qint64> speeds;
    speeds.reserve(m_fileHistory.size());
    for (const SpeedSamples::Ring &ring : m_fileHistory)
        speeds.append(ring.last());
    return speeds;
}

QList<qint64> SpeedHistory::fileHistory(const int fileIndex) const
{
    if ((fileIndex < 0) || (fileIndex >= m_fileHistory.size()))
        return QList<qint64>(LENGTH, 0);
    return m_fileHistory[fileIndex].values();
}

void SpeedHistory::sample()
{
    const auto *session = BitTorrent::Session::instance();
    if (!session)
        return;

    const QList<BitTorrent::Torrent *> torrents = session->torrents();
    for (const BitTorrent::Torrent *torrent : torrents)
    {
        Rates &rates = m_rates[torrent->id()];
        rates.download.push(torrent->downloadPayloadRate());
        rates.upload.push(torrent->uploadPayloadRate());
    }

    sampleWatchedTorrent();

    emit updated();
}

void SpeedHistory::handleTorrentAboutToBeRemoved(BitTorrent::Torrent *torrent)
{
    const BitTorrent::TorrentID id = torrent->id();
    m_rates.remove(id);
    if (id == m_watchedID)
    {
        m_watchedID = {};
        resetWatchedData();
    }
}

void SpeedHistory::sampleWatchedTorrent()
{
    if (!m_watchedID.isValid())
        return;

    const auto *session = BitTorrent::Session::instance();
    const BitTorrent::Torrent *torrent = session ? session->getTorrent(m_watchedID) : nullptr;
    if (!torrent || !torrent->hasMetadata())
    {
        resetWatchedData();
        return;
    }

    const QList<qreal> progress = torrent->filesProgress();
    const qsizetype count = progress.size();
    if (count != torrent->filesCount())
    {
        // the engine has no file progress right now
        resetWatchedData();
        return;
    }

    if ((m_previousProgress.size() != count) || !m_watchedClock.isValid())
    {
        // the first sample of this torrent: nothing to compare with yet
        m_previousProgress = progress;
        m_rawFileSpeeds = QList<QList<qint64>>(count);
        m_fileHistory = QList<SpeedSamples::Ring>(count, SpeedSamples::Ring(LENGTH));
        m_watchedClock.start();
        return;
    }

    const QList<BitTorrent::DownloadPriority> priorities = torrent->filePriorities();
    QList<qint64> sizes;
    QList<bool> skipped;
    sizes.reserve(count);
    skipped.reserve(count);
    for (qsizetype i = 0; i < count; ++i)
    {
        sizes.append(torrent->fileSize(static_cast<int>(i)));
        skipped.append((i < priorities.size()) && (priorities[i] == BitTorrent::DownloadPriority::Ignored));
    }

    const qint64 elapsed = m_watchedClock.restart();
    const QList<qint64> speeds = SpeedSamples::fileSpeeds(m_previousProgress, progress, sizes, skipped, elapsed);
    m_previousProgress = progress;

    for (qsizetype i = 0; i < count; ++i)
    {
        QList<qint64> &raw = m_rawFileSpeeds[i];
        raw.append(speeds[i]);
        if (raw.size() > SMOOTHING_WINDOW)
            raw.removeFirst();

        const bool isIdle = skipped[i] || (progress[i] >= 1);
        m_fileHistory[i].push(isIdle ? 0 : SpeedSamples::smoothed(raw, SMOOTHING_WINDOW));
    }
}

void SpeedHistory::resetWatchedData()
{
    m_watchedClock.invalidate();
    m_previousProgress.clear();
    m_rawFileSpeeds.clear();
    m_fileHistory.clear();
}
