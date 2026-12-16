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

#include <QStringList>

#include "minimalutils.h"

namespace BitTorrent
{
    enum class TorrentState;
    class Torrent;
}

// The bridge between the engine and the pure rules in minimalutils.h.
namespace MinimalUtils
{
    // Engine state -> the state the minimal interface shows:
    //   Downloading, ForcedDownloading                      -> Downloading
    //   StalledDownloading                                  -> Stalled
    //   DownloadingMetadata, ForcedDownloadingMetadata      -> FetchingMetadata
    //   Uploading, ForcedUploading, StalledUploading        -> Seeding
    //   StoppedDownloading, StoppedUploading, Unknown       -> Paused
    //   CheckingDownloading, CheckingUploading,
    //   CheckingResumeData, Moving                          -> Checking
    //   QueuedDownloading, QueuedUploading                  -> Queued
    //   MissingFiles, Error                                 -> Error
    SimpleState simpleState(BitTorrent::TorrentState state);

    // Reads everything a row needs from the torrent. The torrent must not be null.
    // When no file is wanted and data is missing, the state is Downloading, not Seeding (see stateWithNothingWanted()).
    TorrentSummary summarize(const BitTorrent::Torrent *torrent);

    // File names (last part of each path) in the torrent's file order. Empty while the file list is unknown.
    QStringList fileNames(const BitTorrent::Torrent *torrent);
    // The same names in lower case, for matchTorrent(). Cache the result; do not call it on every key press.
    QStringList lowerCaseFileNames(const BitTorrent::Torrent *torrent);

    // "Ask trackers for peers now": asks every tracker of the torrent for peers at once, and the DHT network too
    // when the torrent is public and DHT is on. Does nothing unless canAskForPeers() is true for its state.
    // Returns the number of trackers asked.
    int askForPeers(BitTorrent::Torrent *torrent);
}
