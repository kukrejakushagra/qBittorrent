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

#include "torrentsummary.h"

#include <QCoreApplication>

#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/path.h"

MinimalUtils::SimpleState MinimalUtils::simpleState(const BitTorrent::TorrentState state)
{
    using BitTorrent::TorrentState;

    switch (state)
    {
    case TorrentState::ForcedDownloading:
    case TorrentState::Downloading:
        return SimpleState::Downloading;
    case TorrentState::StalledDownloading:
        return SimpleState::Stalled;
    case TorrentState::ForcedDownloadingMetadata:
    case TorrentState::DownloadingMetadata:
        return SimpleState::FetchingMetadata;
    case TorrentState::ForcedUploading:
    case TorrentState::Uploading:
    case TorrentState::StalledUploading:
        return SimpleState::Seeding;
    case TorrentState::CheckingResumeData:
    case TorrentState::CheckingUploading:
    case TorrentState::CheckingDownloading:
    case TorrentState::Moving:
        return SimpleState::Checking;
    case TorrentState::QueuedDownloading:
    case TorrentState::QueuedUploading:
        return SimpleState::Queued;
    case TorrentState::MissingFiles:
    case TorrentState::Error:
        return SimpleState::Error;
    case TorrentState::StoppedDownloading:
    case TorrentState::StoppedUploading:
    case TorrentState::Unknown:
        break;
    }
    return SimpleState::Paused;
}

MinimalUtils::TorrentSummary MinimalUtils::summarize(const BitTorrent::Torrent *torrent)
{
    Q_ASSERT(torrent);

    const BitTorrent::TorrentState engineState = torrent->state();

    TorrentSummary summary;
    summary.name = torrent->name();
    summary.state = simpleState(engineState);
    summary.progress = torrent->progress();
    summary.wantedSize = torrent->wantedSize();
    summary.totalSize = torrent->totalSize();
    summary.downloadSpeed = torrent->downloadPayloadRate();
    summary.uploadSpeed = torrent->uploadPayloadRate();
    summary.etaSeconds = torrent->eta();
    summary.ratio = torrent->realRatio();
    summary.addedOn = torrent->addedTime();
    summary.savePath = torrent->savePath().toString();
    summary.seeds = torrent->seedsCount();
    summary.totalSeeds = torrent->totalSeedsCount();
    summary.peers = torrent->leechsCount();
    summary.totalPeers = torrent->totalLeechersCount();
    summary.isFinished = torrent->isFinished();
    // With every file unticked the engine counts nothing as wanted. The progress then tells how much of
    // the whole torrent is there.
    if ((summary.wantedSize <= 0) && (summary.totalSize > 0) && torrent->hasMetadata() && (torrent->piecesCount() > 0))
    {
        summary.progress = static_cast<qreal>(torrent->piecesHave()) / torrent->piecesCount();
        // The engine says "seeding" here even when data is missing.
        const bool hasAllData = (torrent->piecesHave() >= torrent->piecesCount());
        summary.state = stateWithNothingWanted(summary.state, true, hasAllData);
    }

    if (engineState == BitTorrent::TorrentState::MissingFiles)
    {
        summary.errorText = QCoreApplication::translate("MinimalUtils", "files are missing from %1").arg(summary.savePath);
    }
    else if (engineState == BitTorrent::TorrentState::Error)
    {
        const QString message = torrent->error().trimmed();
        summary.errorText = !message.isEmpty() ? message
                : QCoreApplication::translate("MinimalUtils", "something went wrong");
    }

    return summary;
}

QStringList MinimalUtils::fileNames(const BitTorrent::Torrent *torrent)
{
    Q_ASSERT(torrent);

    if (!torrent->hasMetadata())
        return {};

    const PathList paths = torrent->filePaths();
    QStringList names;
    names.reserve(paths.size());
    for (const Path &path : paths)
        names.append(path.filename());
    return names;
}

QStringList MinimalUtils::lowerCaseFileNames(const BitTorrent::Torrent *torrent)
{
    QStringList names = fileNames(torrent);
    for (QString &name : names)
        name = name.toLower();
    return names;
}

int MinimalUtils::askForPeers(BitTorrent::Torrent *torrent)
{
    if (!torrent || !canAskForPeers(simpleState(torrent->state())))
        return 0;

    torrent->forceReannounce();
    const BitTorrent::Session *session = BitTorrent::Session::instance();
    if (!torrent->isPrivate() && session && session->isDHTEnabled())
        torrent->forceDHTAnnounce();
    return static_cast<int>(torrent->trackers().size());
}
