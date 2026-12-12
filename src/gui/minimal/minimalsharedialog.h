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

#include <memory>

#include <QPointer>

#include "base/bittorrent/infohash.h"
#include "base/path.h"
#include "gui/minimal/widgets/minimaldialog.h"

class QLineEdit;
class QPlainTextEdit;
class QTemporaryDir;
class QThreadPool;
class QWidget;

class Banner;
class MinimalIconWidget;
class ThemedLabel;
class ThinProgressBar;

namespace BitTorrent
{
    class Torrent;
    class TorrentCreator;
    struct TorrentCreatorResult;
}

// Shares a file or a folder: sTorrent makes a torrent of it, starts sharing (seeding) it,
// and shows the magnet link and a button to save the .torrent file.
// Opened for a torrent that is already in the list, it shows only the last step.
// Use open(); it deletes itself when closed.
class MinimalShareDialog final : public MinimalDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalShareDialog)

public:
    explicit MinimalShareDialog(const Path &sourcePath, QWidget *parent = nullptr);
    explicit MinimalShareDialog(const BitTorrent::Torrent *torrent, QWidget *parent = nullptr);
    ~MinimalShareDialog() override;

    void accept() override;
    void reject() override;

    // Asks for one file or one folder. Returns an empty path when the owner cancels.
    static Path chooseFile(QWidget *parent);
    static Path chooseFolder(QWidget *parent);

    // A magnet link with both hashes of a hybrid torrent, the name, the size and the trackers.
    static QString magnetLink(const BitTorrent::InfoHash &infoHash, const QString &name, qint64 totalSize, const QStringList &trackers);

signals:
    // Emitted when sTorrent has started to share a new torrent.
    void sharingStarted(const QString &name);
    // Emitted after a successful copy or save, for a short message in the main window.
    void notify(const QString &title);

private:
    enum class Step
    {
        Choose,
        Working,
        Ready
    };

    explicit MinimalShareDialog(QWidget *parent);
    void showStep(Step step);
    void fitToContent();
    void showSource();
    void startCreating();
    void handleCreated(const BitTorrent::TorrentCreatorResult &result);
    void handleFailed(const QString &message);
    void showError(const QString &title, const QString &text);
    void copyMagnetLink();
    void saveTorrentFile();

    Step m_step = Step::Choose;
    Path m_sourcePath;
    QString m_name;
    BitTorrent::InfoHash m_infoHash;
    QString m_magnetLink;
    QByteArray m_torrentData;
    bool m_sourceUsable = false;

    std::unique_ptr<QTemporaryDir> m_tempDir;
    QThreadPool *m_threadPool = nullptr;
    QPointer<BitTorrent::TorrentCreator> m_creator;

    QWidget *m_chooseStep = nullptr;
    MinimalIconWidget *m_sourceIcon = nullptr;
    ThemedLabel *m_sourceName = nullptr;
    ThemedLabel *m_sourceDetails = nullptr;
    QPlainTextEdit *m_trackersEdit = nullptr;
    ThemedLabel *m_trackersHint = nullptr;

    QWidget *m_workingStep = nullptr;
    ThinProgressBar *m_progressBar = nullptr;
    ThemedLabel *m_progressLabel = nullptr;

    QWidget *m_readyStep = nullptr;
    QLineEdit *m_magnetEdit = nullptr;

    Banner *m_errorBanner = nullptr;
};
