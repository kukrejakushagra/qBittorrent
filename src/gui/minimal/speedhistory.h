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
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>

#include "base/bittorrent/infohash.h"
#include "base/path.h"
#include "speedsamples.h"
#include "speedtimeline.h"

class QTimer;

namespace BitTorrent
{
    class Torrent;
}

// Remembers the download and upload speed of every torrent: every second of the last minute, one average
// per minute of the last hour, and one average per hour since the torrent was added (see SpeedTimeline).
// The history is saved with the torrent, one small file per torrent in the data folder of the profile,
// so it is kept when sTorrent restarts. It also remembers the last minute of speed of every file of ONE
// watched torrent. It takes one sample per second. Create it after the session has been restored.
class SpeedHistory final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SpeedHistory)

public:
    static const int LENGTH = 60;  // samples, one per second

    explicit SpeedHistory(QObject *parent = nullptr);
    ~SpeedHistory() override;

    // LENGTH values in bytes per second, oldest first, zeros where nothing is known yet.
    QList<qint64> downloadHistory(const BitTorrent::TorrentID &id) const;
    QList<qint64> uploadHistory(const BitTorrent::TorrentID &id) const;
    // The speed of one torrent over a range. See SpeedTimeline::series().
    SpeedTimeline::Series series(const BitTorrent::TorrentID &id, SpeedTimeline::Range range) const;

    // Writes the history of the torrents that had any speed since the last save. The window calls it before
    // sTorrent exits; it also runs every few minutes.
    void save();

    // The torrent whose files are sampled. An invalid (default) ID watches nothing.
    void setWatchedTorrent(const BitTorrent::TorrentID &id);
    BitTorrent::TorrentID watchedTorrent() const;

    // Current speed of each file of the watched torrent, smoothed over the last three samples.
    // Empty when nothing is watched or the file list is not known yet.
    QList<qint64> fileSpeeds() const;
    // LENGTH smoothed values of one file of the watched torrent, oldest first.
    QList<qint64> fileHistory(int fileIndex) const;

signals:
    // Emitted after each sample.
    void updated();

private slots:
    void sample();
    void handleTorrentAboutToBeRemoved(BitTorrent::Torrent *torrent);

private:
    Path filePath(const BitTorrent::TorrentID &id) const;
    SpeedTimeline &timelineOf(const BitTorrent::Torrent *torrent);
    void sampleWatchedTorrent();
    void resetWatchedData();

    QTimer *m_timer = nullptr;
    QTimer *m_saveTimer = nullptr;
    Path m_folder;
    QHash<BitTorrent::TorrentID, SpeedTimeline> m_timelines;

    BitTorrent::TorrentID m_watchedID;
    QElapsedTimer m_watchedClock;
    QList<qreal> m_previousProgress;
    QList<QList<qint64>> m_rawFileSpeeds;  // per file: the last three unsmoothed samples
    QList<SpeedSamples::Ring> m_fileHistory;  // per file: smoothed
};
