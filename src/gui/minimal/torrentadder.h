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

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>

#include "base/3rdparty/expected.hpp"
#include "base/bittorrent/infohash.h"
#include "base/pathfwd.h"

class QWidget;

namespace BitTorrent
{
    class Torrent;
    class TorrentDescriptor;
    struct AddTorrentParams;
}

class MinimalAddTorrentDialog;

// Adds torrents for the minimal window: quick add, the Add torrent dialog,
// the system file picker, and sources that come from outside (command line, browser, drop).
// It reports results with signals; the window turns them into toasts and banners.
class TorrentAdder final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TorrentAdder)

public:
    explicit TorrentAdder(QWidget *dialogParent);

    // Adds every source at once with the default folder and all files. No dialog.
    void addNow(const QStringList &sources);
    // Opens the Add torrent dialog, optionally with a magnet link or a .torrent path filled in.
    void showAddDialog(const QString &source = {});
    // Opens the system file picker for one or more .torrent files.
    // One file opens the Add torrent dialog; several files are added at once.
    // Without the Add torrent screen, every file is added at once.
    void openFiles();
    // Sources from the command line, a second launch, the browser or a drop:
    // one source opens the dialog, several are added at once.
    // Without the Add torrent screen, every source is added at once.
    void addFromOutside(const QStringList &sources);

    // "Show the Add torrent screen" in Settings. When it is off, links and .torrent files
    // are added right away, with all files, to the download folder. It is on at first.
    static bool isAddScreenShown();
    static void setAddScreenShown(bool shown);

    // Reads a magnet link, or a .torrent file given by its path or by a file:// address.
    // The error is the raw text of the engine; put a plain sentence in front of it.
    static nonstd::expected<BitTorrent::TorrentDescriptor, QString> loadSource(const QString &source);
    // A short name for messages: the file name of a .torrent file, or "The magnet link".
    static QString sourceName(const QString &source);
    // The system file picker for .torrent files. It remembers the folder of the last choice.
    static QStringList pickTorrentFiles(QWidget *parent);

signals:
    // count torrents were accepted by the engine and are saved to savePath.
    void added(int count, const QString &savePath);
    // failedCount of totalCount sources could not be added; firstName and reason describe the first failure.
    void failed(int failedCount, int totalCount, const QString &firstName, const QString &reason);
    // The torrent is already in the list. Nothing was added twice.
    void duplicate(const BitTorrent::TorrentID &id);
    // There is not enough free space for the torrent; it was added paused.
    void notEnoughSpace(const BitTorrent::TorrentID &id, qint64 neededBytes, qint64 freeBytes, const QString &volume);

private:
    enum class AddResult
    {
        Added,
        AddedPaused,  // not enough free space
        Duplicate,
        Failed
    };

    struct SpaceProblem
    {
        qint64 neededBytes = 0;
        qint64 freeBytes = 0;
        QString volume;
    };

    // selectedBytes is the size of the files to download, or -1 when it is not known.
    AddResult addDescriptor(const BitTorrent::TorrentDescriptor &descriptor, BitTorrent::AddTorrentParams params
            , qint64 selectedBytes, const QString &name, QString *reason);
    void handleTorrentAdded(BitTorrent::Torrent *torrent);
    void handleAddTorrentFailed(const BitTorrent::InfoHash &infoHash, const QString &reason);

    QWidget *m_dialogParent = nullptr;
    QPointer<MinimalAddTorrentDialog> m_dialog;
    // Torrents the engine has accepted but not listed yet, with the name to use in messages.
    QHash<BitTorrent::TorrentID, QString> m_pendingNames;
    QHash<BitTorrent::TorrentID, SpaceProblem> m_spaceProblems;
};
