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

#include "torrentadder.h"

#include <QtSystemDetection>
#include <QDir>
#include <QFileDialog>
#include <QStorageInfo>
#include <QUrl>
#include <QWidget>

#include "base/bittorrent/addtorrentparams.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/bittorrent/torrentdescriptor.h"
#include "base/global.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/settingvalue.h"
#include "base/utils/fs.h"
#include "gui/minimal/minimaladdtorrentdialog.h"
#include "gui/minimal/minimalutils.h"

namespace
{
    const QString SHOW_ADD_SCREEN_KEY = u"MinimalUI/ShowAddScreen"_s;

    Path toFilePath(const QString &source)
    {
        if (source.startsWith(u"file://", Qt::CaseInsensitive))
            return Path(QUrl::fromEncoded(source.toUtf8()).toLocalFile());
        return Path(source);
    }

    // The name of the drive or volume a folder is on: "D:" on Windows, the mount point elsewhere.
    QString volumeName(const Path &folder)
    {
        // The folder may not exist yet. Its first existing parent is on the same volume.
        Path existing = folder;
        while (!existing.isEmpty() && !existing.exists())
            existing = existing.parentPath();

        QString root = QDir::toNativeSeparators(QStorageInfo(existing.data()).rootPath());
#ifdef Q_OS_WIN
        while (root.endsWith(u'\\'))
            root.chop(1);
#endif
        return root.isEmpty() ? folder.toString() : root;
    }

    qint64 totalSize(const BitTorrent::TorrentDescriptor &descriptor)
    {
        return descriptor.info().has_value() ? descriptor.info()->totalSize() : -1;
    }
}

TorrentAdder::TorrentAdder(QWidget *dialogParent)
    : QObject(dialogParent)
    , m_dialogParent {dialogParent}
{
    const BitTorrent::Session *session = BitTorrent::Session::instance();
    connect(session, &BitTorrent::Session::torrentAdded, this, &TorrentAdder::handleTorrentAdded);
    connect(session, &BitTorrent::Session::addTorrentFailed, this, &TorrentAdder::handleAddTorrentFailed);
}

void TorrentAdder::addNow(const QStringList &sources)
{
    int addedCount = 0;
    int failedCount = 0;
    QString firstFailedName;
    QString firstReason;

    for (const QString &rawSource : sources)
    {
        const QString source = rawSource.trimmed();
        if (source.isEmpty())
            continue;

        const QString name = sourceName(source);
        QString reason;
        AddResult result = AddResult::Failed;
        if (const auto descriptor = loadSource(source))
            result = addDescriptor(descriptor.value(), {}, totalSize(descriptor.value()), name, &reason);
        else
            reason = descriptor.error();

        if (result == AddResult::Added)
        {
            ++addedCount;
        }
        else if (result == AddResult::Failed)
        {
            if (failedCount == 0)
            {
                firstFailedName = name;
                firstReason = reason;
            }
            ++failedCount;
        }
    }

    if (addedCount > 0)
        emit added(addedCount, BitTorrent::Session::instance()->savePath().toString());
    if (failedCount > 0)
        emit failed(failedCount, static_cast<int>(sources.size()), firstFailedName, firstReason);
}

void TorrentAdder::showAddDialog(const QString &source)
{
    if (!m_dialog)
    {
        m_dialog = new MinimalAddTorrentDialog(BitTorrent::Session::instance()->savePath(), m_dialogParent);
        connect(m_dialog, &MinimalAddTorrentDialog::addRequested, this
            , [this](const BitTorrent::TorrentDescriptor &descriptor, const BitTorrent::AddTorrentParams &params
                , const Path &savePath, const qint64 selectedBytes)
        {
            const QString name = descriptor.name().isEmpty() ? tr("The torrent") : descriptor.name();
            QString reason;
            const AddResult result = addDescriptor(descriptor, params, selectedBytes, name, &reason);
            if (result == AddResult::Added)
                emit added(1, savePath.toString());
            else if (result == AddResult::Failed)
                emit failed(1, 1, name, reason);
        });
        connect(m_dialog, &MinimalAddTorrentDialog::filesChosen, this, &TorrentAdder::addNow);
        m_dialog->open();
    }
    else
    {
        m_dialog->raise();
        m_dialog->activateWindow();
    }

    if (!source.trimmed().isEmpty())
        m_dialog->setSource(source);
}

void TorrentAdder::openFiles()
{
    const QStringList paths = pickTorrentFiles(m_dialogParent);
    if (!paths.isEmpty() && !isAddScreenShown())
        addNow(paths);
    else if (paths.size() == 1)
        showAddDialog(paths.first());
    else if (paths.size() > 1)
        addNow(paths);
}

void TorrentAdder::addFromOutside(const QStringList &sources)
{
    QStringList usable;
    for (const QString &source : sources)
    {
        if (!source.trimmed().isEmpty())
            usable.append(source.trimmed());
    }

    if (!usable.isEmpty() && !isAddScreenShown())
        addNow(usable);
    else if (usable.size() == 1)
        showAddDialog(usable.first());
    else if (usable.size() > 1)
        addNow(usable);
}

bool TorrentAdder::isAddScreenShown()
{
    return SettingValue<bool> {SHOW_ADD_SCREEN_KEY}.get(true);
}

void TorrentAdder::setAddScreenShown(const bool shown)
{
    SettingValue<bool> {SHOW_ADD_SCREEN_KEY} = shown;
}

nonstd::expected<BitTorrent::TorrentDescriptor, QString> TorrentAdder::loadSource(const QString &source)
{
    const QString text = source.trimmed();
    if (MinimalUtils::looksLikeMagnet(text))
        return BitTorrent::TorrentDescriptor::parse(text);

    if (text.startsWith(u"http://", Qt::CaseInsensitive) || text.startsWith(u"https://", Qt::CaseInsensitive))
        return nonstd::make_unexpected(tr("Web addresses are not supported. Download the .torrent file and open it."));

    const Path path = toFilePath(text);
    if (!path.exists())
    {
        // A bare info hash is accepted like a magnet link.
        if (auto parsed = BitTorrent::TorrentDescriptor::parse(text))
            return parsed;
        return nonstd::make_unexpected(tr("The file does not exist."));
    }
    return BitTorrent::TorrentDescriptor::loadFromFile(path);
}

QString TorrentAdder::sourceName(const QString &source)
{
    const QString text = source.trimmed();
    if (MinimalUtils::looksLikeMagnet(text))
        return tr("The magnet link");

    const QString fileName = toFilePath(text).filename();
    return fileName.isEmpty() ? text : fileName;
}

QStringList TorrentAdder::pickTorrentFiles(QWidget *parent)
{
    Preferences *pref = Preferences::instance();
    const QStringList paths = QFileDialog::getOpenFileNames(parent, tr("Open torrent files")
        , pref->getMainLastDir().data(), tr("Torrent files (*%1)").arg(TORRENT_FILE_EXTENSION));
    if (!paths.isEmpty())
        pref->setMainLastDir(Path(paths.first()).parentPath());
    return paths;
}

TorrentAdder::AddResult TorrentAdder::addDescriptor(const BitTorrent::TorrentDescriptor &descriptor
        , BitTorrent::AddTorrentParams params, const qint64 selectedBytes, const QString &name, QString *reason)
{
    BitTorrent::Session *session = BitTorrent::Session::instance();
    const BitTorrent::InfoHash infoHash = descriptor.infoHash();

    if (const BitTorrent::Torrent *existing = session->findTorrent(infoHash))
    {
        const BitTorrent::TorrentID existingID = existing->id();
        // Nothing is added twice. This call only gives the existing torrent the trackers of the new source.
        session->addTorrent(descriptor, params);
        emit duplicate(existingID);
        return AddResult::Duplicate;
    }

    const auto id = BitTorrent::TorrentID::fromInfoHash(infoHash);
    const Path savePath = params.savePath.isEmpty() ? session->savePath() : params.savePath;

    // A torrent that does not fit on the disk is added paused, so that the owner can make room first.
    bool hasSpaceProblem = false;
    if (selectedBytes > 0)
    {
        const qint64 freeBytes = Utils::Fs::freeDiskSpaceOnPath(savePath);
        if ((freeBytes >= 0) && (selectedBytes > freeBytes))
        {
            hasSpaceProblem = true;
            params.addStopped = true;
            m_spaceProblems.insert(id, {.neededBytes = selectedBytes, .freeBytes = freeBytes, .volume = volumeName(savePath)});
        }
    }

    if (!session->addTorrent(descriptor, params))
    {
        m_spaceProblems.remove(id);
        *reason = session->isRestored() ? tr("The engine did not accept it.")
                : tr("sTorrent is still loading its list. Try again in a moment.");
        return AddResult::Failed;
    }

    m_pendingNames.insert(id, name);
    return hasSpaceProblem ? AddResult::AddedPaused : AddResult::Added;
}

void TorrentAdder::handleTorrentAdded(BitTorrent::Torrent *torrent)
{
    const BitTorrent::TorrentID id = torrent->id();
    m_pendingNames.remove(id);

    const auto problem = m_spaceProblems.constFind(id);
    if (problem == m_spaceProblems.cend())
        return;

    const SpaceProblem details = problem.value();
    m_spaceProblems.erase(problem);
    emit notEnoughSpace(id, details.neededBytes, details.freeBytes, details.volume);
}

void TorrentAdder::handleAddTorrentFailed(const BitTorrent::InfoHash &infoHash, const QString &reason)
{
    const auto id = BitTorrent::TorrentID::fromInfoHash(infoHash);
    m_spaceProblems.remove(id);

    const auto pending = m_pendingNames.constFind(id);
    if (pending == m_pendingNames.cend())
        return;

    const QString name = pending.value();
    m_pendingNames.erase(pending);
    emit failed(1, 1, name, reason);
}
