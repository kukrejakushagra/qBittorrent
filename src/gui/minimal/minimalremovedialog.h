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

#include <QList>
#include <QString>

#include "base/bittorrent/infohash.h"
#include "gui/minimal/widgets/minimaldialog.h"

namespace BitTorrent
{
    class Torrent;
}

class CheckRow;

// "Remove this torrent?" / "Remove 3 torrents?" with the optional deletion of the downloaded files.
// The dialog removes the torrents itself when confirmed. Use open(); it deletes itself when closed.
class MinimalRemoveDialog final : public MinimalDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalRemoveDialog)

public:
    explicit MinimalRemoveDialog(const QList<BitTorrent::Torrent *> &torrents, QWidget *parent = nullptr);
    // The same dialog for torrents that are known by ID. firstName is the name of the first torrent.
    MinimalRemoveDialog(const QList<BitTorrent::TorrentID> &ids, const QString &firstName, QWidget *parent = nullptr);

    void accept() override;

signals:
    void removed(int count, bool filesDeleted);

private:
    void updateTexts();

    QList<BitTorrent::TorrentID> m_ids;
    QString m_firstName;
    CheckRow *m_deleteFilesRow = nullptr;
};
