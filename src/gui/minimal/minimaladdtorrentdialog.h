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

#include <optional>

#include <QPoint>
#include <QStringList>

#include "base/bittorrent/addtorrentparams.h"
#include "base/bittorrent/torrentdescriptor.h"
#include "base/path.h"
#include "gui/minimal/widgets/minimaldialog.h"

class QAction;
class QLineEdit;

namespace BitTorrent
{
    class TorrentInfo;
}

class CheckRow;
class DetailsFileList;
class ElidedLabel;
class PillButton;
class ThemedLabel;

// "Add torrent": a box for a magnet link, a button for .torrent files, the folder and, once the source is
// known, the files to download. "Add right away next time" turns this screen off (see TorrentAdder).
// While it is ticked, a link or file chosen here is added at once, without waiting for the file list.
// The dialog adds nothing itself: it reports the choice with a signal.
// Use open(); it deletes itself when closed.
class MinimalAddTorrentDialog final : public MinimalDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalAddTorrentDialog)

public:
    explicit MinimalAddTorrentDialog(const Path &defaultSavePath, QWidget *parent = nullptr);
    ~MinimalAddTorrentDialog() override;

    // A magnet link or the path of a .torrent file.
    void setSource(const QString &source);

    void accept() override;
    void done(int result) override;

protected:
    void moveEvent(QMoveEvent *event) override;

signals:
    // The owner confirmed. savePath is the folder the torrent goes to; selectedBytes is the size of the ticked
    // files, or -1 when the file list is not known yet.
    void addRequested(const BitTorrent::TorrentDescriptor &descriptor, const BitTorrent::AddTorrentParams &params
            , const Path &savePath, qint64 selectedBytes);
    // The owner picked several .torrent files. They are added at once, without this dialog.
    void filesChosen(const QStringList &paths);

private:
    void handleMagnetTextChanged(const QString &text);
    void chooseFiles();
    void chooseSavePath();
    void loadFile(const QString &path);
    void setDescriptor(const BitTorrent::TorrentDescriptor &descriptor);
    void clearSource();
    void handleMetadataDownloaded(const BitTorrent::TorrentInfo &info);
    void cancelMetadataDownload();
    void showError(const QString &text, const QString &detail = {});
    void showFiles();
    void updateState();
    void scheduleFit();
    void fitToContent();
    void updateIcons();
    void addAtOnceIfWanted();
    int selectedFileCount() const;
    qint64 selectedBytes() const;

    Path m_defaultSavePath;
    Path m_savePath;
    std::optional<BitTorrent::TorrentDescriptor> m_descriptor;
    bool m_sourceIsFile = false;
    bool m_metadataRequested = false;
    bool m_alreadyInList = false;
    bool m_fitScheduled = false;
    bool m_fitting = false;
    // The source came from the owner of the dialog, not from what was typed or chosen here.
    bool m_sourceFromOutside = false;
    QPoint m_anchorCenter;

    QLineEdit *m_magnetEdit = nullptr;
    QAction *m_linkAction = nullptr;
    QAction *m_clearAction = nullptr;
    ThemedLabel *m_errorLabel = nullptr;
    ThemedLabel *m_errorDetailLabel = nullptr;
    PillButton *m_chooseButton = nullptr;
    ThemedLabel *m_fileNameLabel = nullptr;
    QWidget *m_details = nullptr;
    QWidget *m_saveRow = nullptr;
    ElidedLabel *m_savePathLabel = nullptr;
    ThemedLabel *m_freeSpaceLabel = nullptr;
    ThemedLabel *m_torrentNameLabel = nullptr;
    QWidget *m_filesHeader = nullptr;
    PillButton *m_selectAllButton = nullptr;
    DetailsFileList *m_fileList = nullptr;
    QWidget *m_waiting = nullptr;
    ThemedLabel *m_noteLabel = nullptr;
    CheckRow *m_skipRow = nullptr;
};
