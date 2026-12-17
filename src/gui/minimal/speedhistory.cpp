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
#include <tuple>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "base/bittorrent/downloadpriority.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/profile.h"
#include "base/utils/fs.h"
#include "base/utils/io.h"

using namespace std::chrono_literals;

namespace
{
    const int SMOOTHING_WINDOW = 3;
    // A history file is small: about 15 KB at most.
    const qint64 MAX_FILE_SIZE = 1024 * 1024;

    qint64 currentTime()
    {
        return QDateTime::currentSecsSinceEpoch();
    }
}

SpeedHistory::SpeedHistory(QObject *parent)
    : QObject(parent)
    , m_timer {new QTimer(this)}
    , m_saveTimer {new QTimer(this)}
{
    if (Profile::instance())
        m_folder = specialFolderLocation(SpecialFolder::Data) / Path(u"speed-history"_s);

    if (const auto *session = BitTorrent::Session::instance())
    {
        connect(session, &BitTorrent::Session::torrentAboutToBeRemoved
                , this, &SpeedHistory::handleTorrentAboutToBeRemoved);

        // the history that was saved before sTorrent was closed
        for (const BitTorrent::Torrent *torrent : asConst(session->torrents()))
            timelineOf(torrent);
    }

    m_timer->setInterval(1s);
    connect(m_timer, &QTimer::timeout, this, &SpeedHistory::sample);
    m_timer->start();

    m_saveTimer->setInterval(5min);
    connect(m_saveTimer, &QTimer::timeout, this, &SpeedHistory::save);
    m_saveTimer->start();
}

SpeedHistory::~SpeedHistory()
{
    save();
}

QList<qint64> SpeedHistory::downloadHistory(const BitTorrent::TorrentID &id) const
{
    return series(id, SpeedTimeline::Range::LastMinute).download;
}

QList<qint64> SpeedHistory::uploadHistory(const BitTorrent::TorrentID &id) const
{
    return series(id, SpeedTimeline::Range::LastMinute).upload;
}

SpeedTimeline::Series SpeedHistory::series(const BitTorrent::TorrentID &id, const SpeedTimeline::Range range) const
{
    const auto iter = m_timelines.constFind(id);
    return (iter != m_timelines.cend()) ? iter->series(range) : SpeedTimeline(currentTime()).series(range);
}

void SpeedHistory::save()
{
    if (m_folder.isEmpty())
        return;

    bool hasFolder = false;
    for (auto iter = m_timelines.begin(); iter != m_timelines.end(); ++iter)
    {
        SpeedTimeline &timeline = iter.value();
        if (!timeline.hasUnsavedSpeed())
            continue;

        // A torrent that had no speed needs no save: the time without a sample counts as 0 B/s anyway.
        if (!hasFolder)
        {
            if (!Utils::Fs::mkpath(m_folder))
                return;
            hasFolder = true;
        }
        const QByteArray data = QJsonDocument(timeline.toJson()).toJson(QJsonDocument::Compact);
        if (Utils::IO::saveToFile(filePath(iter.key()), data))
            timeline.markSaved();
    }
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

    const qint64 now = currentTime();
    const QList<BitTorrent::Torrent *> torrents = session->torrents();
    for (const BitTorrent::Torrent *torrent : torrents)
        timelineOf(torrent).add(now, torrent->downloadPayloadRate(), torrent->uploadPayloadRate());

    sampleWatchedTorrent();

    emit updated();
}

void SpeedHistory::handleTorrentAboutToBeRemoved(BitTorrent::Torrent *torrent)
{
    const BitTorrent::TorrentID id = torrent->id();
    m_timelines.remove(id);
    if (!m_folder.isEmpty())
        std::ignore = Utils::Fs::removeFile(filePath(id));
    if (id == m_watchedID)
    {
        m_watchedID = {};
        resetWatchedData();
    }
}

Path SpeedHistory::filePath(const BitTorrent::TorrentID &id) const
{
    return m_folder / Path(id.toString() + u".json");
}

SpeedTimeline &SpeedHistory::timelineOf(const BitTorrent::Torrent *torrent)
{
    const BitTorrent::TorrentID id = torrent->id();
    auto iter = m_timelines.find(id);
    if (iter != m_timelines.end())
        return iter.value();

    const QDateTime added = torrent->addedTime();
    const qint64 start = added.isValid() ? std::min(added.toSecsSinceEpoch(), currentTime()) : currentTime();
    SpeedTimeline timeline {start};
    if (!m_folder.isEmpty())
    {
        if (const auto data = Utils::IO::readFile(filePath(id), MAX_FILE_SIZE))
            timeline = SpeedTimeline::fromJson(QJsonDocument::fromJson(data.value()).object(), start);
    }
    return m_timelines.insert(id, timeline).value();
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
