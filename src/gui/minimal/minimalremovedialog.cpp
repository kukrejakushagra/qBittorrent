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

#include "minimalremovedialog.h"

#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/widgets/checkrow.h"

namespace
{
    QList<BitTorrent::TorrentID> idsOf(const QList<BitTorrent::Torrent *> &torrents)
    {
        QList<BitTorrent::TorrentID> ids;
        ids.reserve(torrents.size());
        for (const BitTorrent::Torrent *torrent : torrents)
            ids.append(torrent->id());
        return ids;
    }
}

MinimalRemoveDialog::MinimalRemoveDialog(const QList<BitTorrent::Torrent *> &torrents, QWidget *parent)
    : MinimalRemoveDialog(idsOf(torrents), (torrents.isEmpty() ? QString() : torrents.first()->name()), parent)
{
}

MinimalRemoveDialog::MinimalRemoveDialog(const QList<BitTorrent::TorrentID> &ids, const QString &firstName, QWidget *parent)
    : MinimalDialog(MinimalUtils::removeTitle(ids.size()), parent)
    , m_ids {ids}
    , m_firstName {firstName}
    , m_deleteFilesRow {new CheckRow(tr("Also delete the downloaded files"), {}, this)}
{
    m_deleteFilesRow->setHelp(tr("Leave this off to keep the files on your disk."));
    setAttribute(Qt::WA_DeleteOnClose);

    addContent(m_deleteFilesRow);
    setConfirmStyle(ConfirmStyle::Destructive);
    setDefaultFocus(Button::Cancel);
    updateTexts();

    connect(m_deleteFilesRow, &CheckRow::toggled, this, &MinimalRemoveDialog::updateTexts);
}

void MinimalRemoveDialog::accept()
{
    const bool deleteFiles = m_deleteFilesRow->isChecked();
    const BitTorrent::TorrentRemoveOption option = deleteFiles
            ? BitTorrent::TorrentRemoveOption::RemoveContent : BitTorrent::TorrentRemoveOption::KeepContent;

    int count = 0;
    if (BitTorrent::Session *session = BitTorrent::Session::instance())
    {
        for (const BitTorrent::TorrentID &id : asConst(m_ids))
        {
            if (session->removeTorrent(id, option))
                ++count;
        }
    }

    if (count > 0)
        emit removed(count, deleteFiles);

    MinimalDialog::accept();
}

void MinimalRemoveDialog::updateTexts()
{
    const bool deleteFiles = m_deleteFilesRow->isChecked();
    setDescription(MinimalUtils::removeDescription(m_ids.size(), m_firstName, deleteFiles));
    setConfirmText(MinimalUtils::removeConfirmText(deleteFiles));
    // The text has a different length now, so the dialog needs a different height.
    if (isVisible())
        adjustSize();
}
