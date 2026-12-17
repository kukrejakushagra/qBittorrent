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

#include <QCheckBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QVBoxLayout>

#include "base/bittorrent/infohash.h"
#include "base/global.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/settingsstorage.h"
#include "gui/minimal/detailsfilelist.h"
#include "gui/minimal/minimaladdtorrentdialog.h"
#include "gui/minimal/minimaladdtrackersdialog.h"
#include "gui/minimal/minimalremovedialog.h"
#include "gui/minimal/minimalsettingsdialog.h"
#include "gui/minimal/minimalshutdowndialog.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/miniwindow.h"
#include "gui/minimal/widgets/checkrow.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/segmentedcontrol.h"
#include "gallery.h"

// Pages for the dialogs and the mini view. There is no session in the gallery, so the dialogs show
// their own defaults and the mini view shows sample torrents.
namespace
{
    QVBoxLayout *layoutOf(QWidget *page)
    {
        return static_cast<QVBoxLayout *>(page->layout());
    }

    void useGreySurface(QWidget *page)
    {
        // A grey surface, so that the edges of the dialogs are visible.
        QPalette surface = page->palette();
        surface.setColor(QPalette::Window, MinimalTheme::color(MinimalTheme::Secondary));
        page->setPalette(surface);
    }

    // Reading a .torrent file asks the preferences for its size limit, so the gallery needs an (empty) profile.
    void ensureProfile()
    {
        static QTemporaryDir dir;
        if (Preferences::instance())
            return;

        Profile::initInstance(Path(dir.path()), {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
    }

    QByteArray bencodeText(const QByteArray &text)
    {
        return QByteArray::number(text.size()) + ':' + text;
    }

    // A file with the right name that is not a torrent, written to a temporary folder.
    QString damagedTorrentFile()
    {
        static QTemporaryDir dir;
        const QString path = dir.filePath(u"holiday-video.torrent"_s);
        if (QFile file {path}; !file.exists() && file.open(QIODevice::WriteOnly))
            file.write("this is not a torrent file\n");
        return path;
    }

    // A small but valid .torrent file with three files, written to a temporary folder.
    QString sampleTorrentFile()
    {
        static QTemporaryDir dir;
        const QString path = dir.filePath(u"Big Buck Bunny (2008) 4K.torrent"_s);
        if (QFile::exists(path))
            return path;

        struct SampleFile
        {
            QByteArray name;
            qint64 size;
        };
        const QList<SampleFile> files =
        {
            {"bbb_sunflower_2160p_60fps.mp4", 6012954214},
            {"bbb_soundtrack.flac", 59768832},
            {"readme.txt", 10240}
        };
        const qint64 pieceLength = 4 * 1024 * 1024;

        qint64 totalSize = 0;
        QByteArray fileList;
        for (const SampleFile &file : files)
        {
            totalSize += file.size;
            fileList += "d6:lengthi" + QByteArray::number(file.size) + "e4:pathl" + bencodeText(file.name) + "ee";
        }
        const qint64 pieceCount = (totalSize + pieceLength - 1) / pieceLength;

        const QByteArray data = "d4:infod5:filesl" + fileList + "e4:name" + bencodeText("Big Buck Bunny (2008) 4K")
            + "12:piece lengthi" + QByteArray::number(pieceLength) + "e6:pieces"
            + bencodeText(QByteArray((pieceCount * 20), 'x')) + "ee";

        QFile file {path};
        if (file.open(QIODevice::WriteOnly))
            file.write(data);
        return path;
    }

    MinimalAddTorrentDialog *addDialog(const QString &source = {})
    {
        ensureProfile();
        auto *dialog = new MinimalAddTorrentDialog(Path(u"D:/Downloads"_s));
        if (!source.isEmpty())
            dialog->setSource(source);
        return dialog;
    }

    BitTorrent::TorrentID sampleID(const int number)
    {
        const QByteArray hash = QCryptographicHash::hash(QByteArray::number(number), QCryptographicHash::Sha1).toHex();
        return BitTorrent::TorrentID::fromString(QString::fromLatin1(hash));
    }

    MinimalUtils::TorrentSummary sampleTorrent(const QString &name, const MinimalUtils::SimpleState state, const qreal progress
            , const qint64 downloadSpeed, const int minutesAgo)
    {
        MinimalUtils::TorrentSummary summary;
        summary.name = name;
        summary.state = state;
        summary.progress = progress;
        summary.downloadSpeed = downloadSpeed;
        summary.addedOn = QDateTime(QDate(2026, 12, 12), QTime(12, 0)).addSecs(-60 * minutesAgo);
        return summary;
    }

    // A picture of a window at a fixed size. `window` is deleted.
    QLabel *snapshotAt(QWidget *window, const QSize &size, QWidget *parent)
    {
        window->setAttribute(Qt::WA_DontShowOnScreen);
        window->ensurePolished();
        window->resize(size);
        auto *label = new QLabel(parent);
        label->setPixmap(window->grab());
        label->setFixedSize(window->size());
        delete window;
        return label;
    }

    const GalleryPage ADD_DIALOG_PAGE {u"dialogs-add"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(1640);
        QVBoxLayout *layout = layoutOf(page);
        useGreySurface(page);

        layout->addWidget(Gallery::heading(u"Add torrent: empty, a text that is not a full magnet link, a magnet link that waits for its file list"_s, page));
        layout->addWidget(Gallery::row({Gallery::snapshot(addDialog(), page)
            , Gallery::snapshot(addDialog(u"magnet:?xt=urn:bt"_s), page)
            , Gallery::snapshot(addDialog(u"magnet:?xt=urn:btih:c9e15763f722f23e98a29decdfae341b98d53056&dn=ubuntu-26.04-desktop-amd64.iso"_s), page)}, page));

        layout->addWidget(Gallery::heading(u"Add torrent: a .torrent file with all files ticked, with one file cleared, with nothing ticked, a damaged file"_s, page));
        MinimalAddTorrentDialog *partDialog = addDialog(sampleTorrentFile());
        if (auto *list = partDialog->findChild<QListWidget *>(); list && (list->count() > 2))
            list->item(1)->setCheckState(Qt::Unchecked);
        MinimalAddTorrentDialog *noneDialog = addDialog(sampleTorrentFile());
        if (auto *list = noneDialog->findChild<DetailsFileList *>())
            list->selectAllOrNone();
        layout->addWidget(Gallery::row({Gallery::snapshot(addDialog(sampleTorrentFile()), page), Gallery::snapshot(partDialog, page)
            , Gallery::snapshot(noneDialog, page)}, page));
        layout->addWidget(Gallery::row({Gallery::snapshot(addDialog(damagedTorrentFile()), page)}, page));
        return page;
    }};

    const GalleryPage DIALOGS_PAGE {u"dialogs"_s, []() -> QWidget *
    {
        // Settings reads its values from the settings file.
        ensureProfile();
        QWidget *page = Gallery::createPage(1640);
        QVBoxLayout *layout = layoutOf(page);
        useGreySurface(page);

        layout->addWidget(Gallery::heading(u"Remove: one torrent, three torrents with the files deleted too"_s, page));
        auto *removeOne = new MinimalRemoveDialog(QList<BitTorrent::TorrentID> {sampleID(1)}, u"ubuntu-26.04-desktop-amd64.iso"_s);
        auto *removeMany = new MinimalRemoveDialog({sampleID(1), sampleID(2), sampleID(3)}, u"ubuntu-26.04-desktop-amd64.iso"_s);
        if (auto *row = removeMany->findChild<CheckRow *>())
            row->setChecked(true);
        layout->addWidget(Gallery::row({Gallery::focusSnapshot(removeOne, page, removeOne->cancelButton()), Gallery::snapshot(removeMany, page)}, page));

        layout->addWidget(Gallery::heading(u"Add trackers (to every torrent): empty, two addresses, a line that is not an address"_s, page));
        auto *trackersEmpty = new MinimalAddTrackersDialog({}, true);
        auto *trackersValid = new MinimalAddTrackersDialog({}, true);
        if (auto *edit = trackersValid->findChild<QPlainTextEdit *>())
            edit->setPlainText(u"udp://tracker.example.org:6969/announce\nhttps://tracker.example.com/announce"_s);
        auto *trackersInvalid = new MinimalAddTrackersDialog({}, true);
        if (auto *edit = trackersInvalid->findChild<QPlainTextEdit *>())
            edit->setPlainText(u"udp://tracker.example.org:6969/announce\ntracker.example.com"_s);
        layout->addWidget(Gallery::row({Gallery::snapshot(trackersEmpty, page), Gallery::snapshot(trackersValid, page)
            , Gallery::snapshot(trackersInvalid, page)}, page));

        layout->addWidget(Gallery::heading(u"Settings: as opened, and with the per-torrent limit lowered and \"Shut down\" chosen"_s, page));
        auto *settingsChanged = new MinimalSettingsDialog;
        const QList<QSpinBox *> numberFields = settingsChanged->findChildren<QSpinBox *>();
        if (numberFields.size() == 2)
            numberFields.first()->setValue(60);
        if (const QList<SegmentedControl *> choices = settingsChanged->findChildren<SegmentedControl *>(); choices.size() == 2)
            choices.last()->setCurrentValue(static_cast<int>(MinimalSettingsDialog::FinishAction::ShutDown));
        layout->addWidget(Gallery::row({Gallery::snapshot(new MinimalSettingsDialog, page), Gallery::snapshot(settingsChanged, page)}, page));

        layout->addWidget(Gallery::heading(u"The countdown after all downloads have finished: shut down, sleep"_s, page));
        auto *shutdown = new MinimalShutdownDialog(ShutdownDialogAction::Shutdown);
        auto *sleep = new MinimalShutdownDialog(ShutdownDialogAction::Suspend);
        layout->addWidget(Gallery::row({Gallery::focusSnapshot(shutdown, page, shutdown->cancelButton()), Gallery::snapshot(sleep, page)}, page));
        return page;
    }};

    const GalleryPage MINI_PAGE {u"mini"_s, []() -> QWidget *
    {
        using MinimalUtils::SimpleState;

        QWidget *page = Gallery::createPage(1240);
        QVBoxLayout *layout = layoutOf(page);
        useGreySurface(page);

        const QList<MinimalUtils::TorrentSummary> torrents =
        {
            sampleTorrent(u"ubuntu-26.04-desktop-amd64.iso"_s, SimpleState::Downloading, 0.64, 3355443, 5),
            sampleTorrent(u"Big Buck Bunny (2008) 4K"_s, SimpleState::Downloading, 0.31, 2202009, 9),
            sampleTorrent(u"openSUSE-Leap-16.0-DVD-x86_64.iso"_s, SimpleState::Stalled, 0.12, 0, 20),
            sampleTorrent(u"Tears of Steel (2012) 1080p"_s, SimpleState::Error, 1, 0, 30),
            sampleTorrent(u"debian-13.2.0-amd64-netinst.iso"_s, SimpleState::Seeding, 1, 0, 60),
            sampleTorrent(u"Fedora-Workstation-Live-43-1.6.x86_64.iso"_s, SimpleState::Seeding, 1, 0, 90),
            sampleTorrent(u"archlinux-2026.12.01-x86_64.iso"_s, SimpleState::Paused, 0.3, 0, 120),
            sampleTorrent(u"LibreOffice_25.8.3_Win_x86-64.msi"_s, SimpleState::Paused, 1, 0, 240)
        };

        layout->addWidget(Gallery::heading(u"Mini view: eight torrents at 380 by 360, three torrents, no torrents, offline at 380 by 520"_s, page));
        auto *full = new MiniWindow;
        full->setContent(torrents, 5557452, 688128);
        auto *few = new MiniWindow;
        few->setContent(torrents.mid(3, 3), 0, 524288);
        auto *empty = new MiniWindow;
        auto *offline = new MiniWindow;
        offline->setOffline(true);
        offline->setContent(torrents, 0, 0);
        layout->addWidget(Gallery::row({snapshotAt(full, {380, 360}, page), snapshotAt(few, {380, 360}, page)
            , snapshotAt(empty, {380, 360}, page)}, page));
        layout->addWidget(Gallery::row({snapshotAt(offline, {380, 520}, page)}, page));
        return page;
    }};
}
