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


#include "minimalsharedialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>

#include "base/bittorrent/addtorrentparams.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/sharelimits.h"
#include "base/bittorrent/torrent.h"
#include "base/bittorrent/torrentcontentlayout.h"
#include "base/bittorrent/torrentcreator.h"
#include "base/bittorrent/torrentdescriptor.h"
#include "base/bittorrent/torrentinfo.h"
#include "base/bittorrent/trackerentry.h"
#include "base/global.h"
#include "base/utils/fs.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/widgets/banner.h"
#include "gui/minimal/widgets/cardframe.h"
#include "gui/minimal/widgets/iconwidget.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/themedlabel.h"
#include "gui/minimal/widgets/thinprogressbar.h"

namespace
{
    const int TRACKER_LINES = 3;
    // Counting stops here, so that a huge folder does not hold up the dialog.
    const int MAX_COUNTED_FILES = 100000;

    struct SourceSize
    {
        qint64 bytes = 0;
        int files = 0;
        bool exists = false;
        bool isFolder = false;
        bool countIsPartial = false;
    };

    // Hidden files are skipped, as the torrent leaves them out too.
    SourceSize measure(const Path &path)
    {
        SourceSize result;
        const QFileInfo info {path.data()};
        result.exists = info.exists();
        result.isFolder = info.isDir();
        if (!result.exists)
            return result;

        if (!result.isFolder)
        {
            result.bytes = info.size();
            result.files = 1;
            return result;
        }

        QDirIterator it {path.data(), (QDir::Files | QDir::NoDotAndDotDot), QDirIterator::Subdirectories};
        while (it.hasNext())
        {
            it.next();
            result.bytes += it.fileInfo().size();
            ++result.files;
            if (result.files >= MAX_COUNTED_FILES)
            {
                result.countIsPartial = true;
                break;
            }
        }
        return result;
    }

    QWidget *createStep(QWidget *parent)
    {
        auto *step = new QWidget(parent);
        auto *layout = new QVBoxLayout(step);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        return step;
    }
}

MinimalShareDialog::MinimalShareDialog(QWidget *parent)
    : MinimalDialog(tr("Share"), parent)
    , m_threadPool {new QThreadPool(this)}
{
    setAttribute(Qt::WA_DeleteOnClose);
    setDialogSize(Size::Large);
    contentLayout()->setSpacing(12);

    m_errorBanner = new Banner(Banner::Tone::Danger, Banner::Variant::Soft, this);
    m_errorBanner->hide();
    addContent(m_errorBanner);

    // --- step 1: what is shared, and optional trackers
    m_chooseStep = createStep(this);
    auto *sourceCard = new CardFrame(12, m_chooseStep);
    auto *sourceLayout = new QHBoxLayout(sourceCard);
    sourceLayout->setContentsMargins(14, 12, 14, 12);
    sourceLayout->setSpacing(12);
    m_sourceIcon = new MinimalIconWidget(MinimalTheme::Icon::Folder, MinimalTheme::MutedForeground, 20, sourceCard);
    sourceLayout->addWidget(m_sourceIcon, 0, Qt::AlignTop);
    auto *sourceTextLayout = new QVBoxLayout;
    sourceTextLayout->setSpacing(2);
    m_sourceName = new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, sourceCard);
    m_sourceName->setWordWrap(true);
    m_sourceDetails = new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, sourceCard);
    m_sourceDetails->setWordWrap(true);
    sourceTextLayout->addWidget(m_sourceName);
    sourceTextLayout->addWidget(m_sourceDetails);
    sourceLayout->addLayout(sourceTextLayout, 1);
    m_chooseStep->layout()->addWidget(sourceCard);

    auto *trackersLabel = new ThemedLabel(tr("Trackers (optional)"), MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, m_chooseStep);
    m_trackersEdit = new QPlainTextEdit(m_chooseStep);
    trackersLabel->setBuddy(m_trackersEdit);
    m_trackersEdit->setAccessibleName(tr("Trackers"));
    m_trackersEdit->setPlaceholderText(u"udp://tracker.example.org:6969/announce"_s);
    m_trackersEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_trackersEdit->setTabChangesFocus(true);
    m_trackersEdit->setFont(MinimalTheme::font(MinimalTheme::FontRole::Mono));
    const int lineHeight = m_trackersEdit->fontMetrics().lineSpacing();
    m_trackersEdit->setFixedHeight((TRACKER_LINES * lineHeight) + 24);
    m_trackersHint = new ThemedLabel(tr("One address per line. You can leave this empty: the magnet link works without trackers.")
            , MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, m_chooseStep);
    m_trackersHint->setWordWrap(true);
    auto *chooseLayout = static_cast<QVBoxLayout *>(m_chooseStep->layout());
    chooseLayout->addSpacing(4);
    chooseLayout->addWidget(trackersLabel);
    chooseLayout->addWidget(m_trackersEdit);
    chooseLayout->addWidget(m_trackersHint);
    addContent(m_chooseStep);

    // --- step 2: progress
    m_workingStep = createStep(this);
    m_progressLabel = new ThemedLabel({}, MinimalTheme::FontRole::Body, MinimalTheme::Foreground, m_workingStep);
    m_progressBar = new ThinProgressBar(m_workingStep);
    m_workingStep->layout()->addWidget(m_progressLabel);
    m_workingStep->layout()->addWidget(m_progressBar);
    addContent(m_workingStep);

    // --- step 3: the magnet link
    m_readyStep = createStep(this);
    auto *magnetLabel = new ThemedLabel(tr("Magnet link"), MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, m_readyStep);
    m_magnetEdit = new QLineEdit(m_readyStep);
    magnetLabel->setBuddy(m_magnetEdit);
    m_magnetEdit->setAccessibleName(tr("Magnet link"));
    m_magnetEdit->setReadOnly(true);
    m_magnetEdit->setFont(MinimalTheme::font(MinimalTheme::FontRole::Mono));
    auto *saveButton = new PillButton(tr("Save .torrent file"), PillButton::Variant::Outline, m_readyStep);
    saveButton->setSize(PillButton::Size::Small);
    saveButton->setLeadingIcon(MinimalTheme::Icon::Download);
    saveButton->setObjectName(u"saveTorrentButton"_s);
    auto *readyHint = new ThemedLabel(tr("People can download it while sTorrent runs on this PC. Keep the files where they are.")
            , MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, m_readyStep);
    readyHint->setWordWrap(true);
    auto *buttonRow = new QHBoxLayout;
    buttonRow->setSpacing(8);
    buttonRow->addWidget(saveButton);
    buttonRow->addStretch(1);
    auto *readyLayout = static_cast<QVBoxLayout *>(m_readyStep->layout());
    readyLayout->addWidget(magnetLabel);
    readyLayout->addWidget(m_magnetEdit);
    readyLayout->addWidget(readyHint);
    readyLayout->addSpacing(4);
    readyLayout->addLayout(buttonRow);
    addContent(m_readyStep);

    connect(saveButton, &QAbstractButton::clicked, this, &MinimalShareDialog::saveTorrentFile);
}

MinimalShareDialog::MinimalShareDialog(const Path &sourcePath, QWidget *parent)
    : MinimalShareDialog(parent)
{
    m_sourcePath = sourcePath;
    m_name = sourcePath.filename();
    showSource();
    showStep(Step::Choose);
}

MinimalShareDialog::MinimalShareDialog(const BitTorrent::Torrent *torrent, QWidget *parent)
    : MinimalShareDialog(parent)
{
    m_name = torrent->name();
    m_infoHash = torrent->infoHash();
    m_magnetLink = torrent->createMagnetURI();
    m_sourcePath = torrent->savePath();
    if (const auto data = torrent->exportToBuffer())
        m_torrentData = data.value();

    setTitle(tr("Share \"%1\"").arg(m_name));
    setDescription(tr("Send the magnet link or the .torrent file. Anyone who has it can download this torrent."));
    showStep(Step::Ready);
}

MinimalShareDialog::~MinimalShareDialog()
{
    if (m_creator)
        m_creator->requestInterruption();
    m_threadPool->waitForDone();
}

Path MinimalShareDialog::chooseFile(QWidget *parent)
{
    return Path(QFileDialog::getOpenFileName(parent, tr("Choose the file to share"), QDir::homePath()));
}

Path MinimalShareDialog::chooseFolder(QWidget *parent)
{
    return Path(QFileDialog::getExistingDirectory(parent, tr("Choose the folder to share"), QDir::homePath()));
}

QString MinimalShareDialog::magnetLink(const BitTorrent::InfoHash &infoHash, const QString &name, const qint64 totalSize, const QStringList &trackers)
{
    QStringList parts;
    if (const SHA1Hash hash = infoHash.v1(); hash.isValid())
        parts.append(u"xt=urn:btih:"_s + hash.toString());
    if (const SHA256Hash hash = infoHash.v2(); hash.isValid())
        parts.append(u"xt=urn:btmh:1220"_s + hash.toString());
    if (!name.isEmpty())
        parts.append(u"dn="_s + QString::fromLatin1(QUrl::toPercentEncoding(name)));
    if (totalSize > 0)
        parts.append(u"xl="_s + QString::number(totalSize));
    for (const QString &tracker : trackers)
        parts.append(u"tr="_s + QString::fromLatin1(QUrl::toPercentEncoding(tracker)));
    return u"magnet:?"_s + parts.join(u'&');
}

void MinimalShareDialog::accept()
{
    switch (m_step)
    {
    case Step::Choose:
        startCreating();
        return;
    case Step::Working:
        return;
    case Step::Ready:
        copyMagnetLink();
        MinimalDialog::accept();
        return;
    }
}

void MinimalShareDialog::reject()
{
    if (m_creator)
        m_creator->requestInterruption();
    MinimalDialog::reject();
}

void MinimalShareDialog::showStep(const Step step)
{
    m_step = step;
    m_chooseStep->setVisible(step == Step::Choose);
    m_workingStep->setVisible(step == Step::Working);
    m_readyStep->setVisible(step == Step::Ready);

    switch (step)
    {
    case Step::Choose:
        setConfirmText(tr("Share"));
        setConfirmEnabled(m_sourceUsable);
        setCancelText(tr("Cancel"));
        setDefaultFocus(Button::Confirm);
        break;
    case Step::Working:
        setConfirmText(tr("Share"));
        setConfirmEnabled(false);
        setCancelText(tr("Cancel"));
        setDescription(tr("sTorrent reads every file once to make the torrent. Large folders take a while."));
        break;
    case Step::Ready:
        m_magnetEdit->setText(m_magnetLink);
        m_magnetEdit->setCursorPosition(0);
        if (auto *saveButton = m_readyStep->findChild<PillButton *>(u"saveTorrentButton"_s))
        {
            saveButton->setEnabled(!m_torrentData.isEmpty());
            saveButton->setToolTip(m_torrentData.isEmpty() ? tr("Available when sTorrent has the file list of this torrent.") : QString());
        }
        setConfirmText(tr("Copy magnet link"));
        setConfirmEnabled(!m_magnetLink.isEmpty());
        setCancelText(tr("Close"));
        setDefaultFocus(Button::Confirm);
        confirmButton()->setFocus(Qt::OtherFocusReason);
        break;
    }

    fitToContent();
}

void MinimalShareDialog::fitToContent()
{
    // Widgets that were just hidden still count until the layouts are told to measure again.
    contentLayout()->invalidate();
    layout()->invalidate();
    adjustSize();
    QMetaObject::invokeMethod(this, &QWidget::adjustSize, Qt::QueuedConnection);
}

void MinimalShareDialog::showSource()
{
    const SourceSize size = measure(m_sourcePath);
    m_sourceIcon->setIcon(size.isFolder ? MinimalTheme::Icon::Folder : MinimalTheme::Icon::File);
    m_sourceName->setText(m_name.isEmpty() ? m_sourcePath.toString() : m_name);
    setTitle(size.isFolder ? tr("Share a folder") : tr("Share a file"));
    setDescription(tr("sTorrent makes a torrent of it and starts sharing it. Then you send the magnet link to the people who should get it."));

    m_sourceUsable = false;
    if (!size.exists)
    {
        m_sourceDetails->setText(m_sourcePath.toString());
        showError(tr("This file or folder does not exist"), tr("It may have been moved or deleted. Choose it again."));
        return;
    }

    if (size.files == 0)
    {
        m_sourceDetails->setText(m_sourcePath.toString());
        showError(tr("This folder has nothing to share"), tr("It has no files, or only hidden files."));
        return;
    }

    QString details;
    if (size.isFolder)
    {
        details = size.countIsPartial
                ? tr("More than %1 files, more than %2").arg(QString::number(size.files), MinimalUtils::formatSize(size.bytes))
                : ((size.files == 1) ? tr("1 file, %1").arg(MinimalUtils::formatSize(size.bytes))
                    : tr("%1 files, %2").arg(QString::number(size.files), MinimalUtils::formatSize(size.bytes)));
    }
    else
    {
        details = MinimalUtils::formatSize(size.bytes);
    }
    m_sourceDetails->setText(details + u" · "_s + m_sourcePath.parentPath().toString());
    m_sourceUsable = true;
    showError({}, {});
}

void MinimalShareDialog::startCreating()
{
    if (!m_sourceUsable)
        return;

    const MinimalUtils::TrackerLines trackers = MinimalUtils::parseTrackerLines(m_trackersEdit->toPlainText());
    if (trackers.firstInvalidLine > 0)
    {
        showError(MinimalUtils::trackerErrorText(trackers.firstInvalidLine), {});
        m_trackersEdit->setFocus(Qt::OtherFocusReason);
        return;
    }

    m_tempDir = std::make_unique<QTemporaryDir>();
    if (!m_tempDir->isValid())
    {
        showError(tr("sTorrent could not make the torrent"), tr("It cannot write to the folder for temporary files."));
        return;
    }

    showError({}, {});

    BitTorrent::TorrentCreatorParams params;
    params.sourcePath = m_sourcePath;
    params.torrentFilePath = Path(m_tempDir->filePath(u"share.torrent"_s));
    params.trackers = trackers.lines;
    params.ignoreDotfiles = true;
    params.isPrivate = false;
    params.pieceSize = 0;  // chosen by size

    auto *creator = new BitTorrent::TorrentCreator(params);
    m_creator = creator;
    connect(creator, &BitTorrent::TorrentCreator::creationSuccess, this, &MinimalShareDialog::handleCreated);
    connect(creator, &BitTorrent::TorrentCreator::creationFailure, this, &MinimalShareDialog::handleFailed);
    connect(creator, &BitTorrent::TorrentCreator::progressUpdated, this, [this](const int progress)
    {
        m_progressBar->setValue(progress / 100.0);
        m_progressLabel->setText(tr("Reading the files: %1%").arg(progress));
    });

    m_progressBar->setValue(0);
    m_progressLabel->setText(tr("Reading the files: %1%").arg(0));
    showStep(Step::Working);
    m_threadPool->start(creator);
}

void MinimalShareDialog::handleCreated(const BitTorrent::TorrentCreatorResult &result)
{
    const auto descriptor = BitTorrent::TorrentDescriptor::loadFromFile(result.torrentFilePath);
    if (!descriptor)
    {
        handleFailed(descriptor.error());
        return;
    }

    {
        QFile file {result.torrentFilePath.data()};
        if (file.open(QIODevice::ReadOnly))
            m_torrentData = file.readAll();
    }

    const BitTorrent::TorrentDescriptor &torrentDescriptor = descriptor.value();
    m_infoHash = torrentDescriptor.infoHash();
    QStringList trackers;
    for (const BitTorrent::TrackerEntry &entry : torrentDescriptor.trackers())
        trackers.append(entry.url);
    const qint64 totalSize = torrentDescriptor.info() ? torrentDescriptor.info()->totalSize() : 0;
    m_magnetLink = magnetLink(m_infoHash, torrentDescriptor.name(), totalSize, trackers);

    BitTorrent::Session *session = BitTorrent::Session::instance();
    if (session->isKnownTorrent(m_infoHash))
    {
        setTitle(tr("Already shared"));
        setDescription(tr("sTorrent already shares \"%1\". Send the magnet link or the .torrent file to the people who should get it.").arg(m_name));
        showStep(Step::Ready);
        return;
    }

    BitTorrent::AddTorrentParams params;
    // Every value is set here, so that the defaults in the settings cannot stop the sharing.
    params.addStopped = false;
    params.contentLayout = BitTorrent::TorrentContentLayout::Original;
    params.savePath = result.savePath;
    params.seedMode = true;
    params.stopCondition = BitTorrent::Torrent::StopCondition::None;
    params.useAutoTMM = false;
    params.useDownloadPath = false;
    params.shareLimits = {
        .ratioLimit = BitTorrent::NO_RATIO_LIMIT,
        .seedingTimeLimit = BitTorrent::NO_SEEDING_TIME_LIMIT,
        .inactiveSeedingTimeLimit = BitTorrent::NO_SEEDING_TIME_LIMIT
    };

    if (!session->addTorrent(torrentDescriptor, params))
    {
        handleFailed(tr("The torrent could not be added to the list."));
        return;
    }

    emit sharingStarted(m_name);
    setTitle(tr("Ready to share"));
    setDescription(tr("sTorrent is sharing \"%1\". Send the magnet link or the .torrent file to the people who should get it.").arg(m_name));
    showStep(Step::Ready);
}

void MinimalShareDialog::handleFailed(const QString &message)
{
    m_tempDir.reset();
    showStep(Step::Choose);
    showSource();
    showError(tr("sTorrent could not make the torrent"), message);
}

void MinimalShareDialog::showError(const QString &title, const QString &text)
{
    m_errorBanner->setTitle(title);
    m_errorBanner->setText(text);
    m_errorBanner->setVisible(!title.isEmpty());
    fitToContent();
}

void MinimalShareDialog::copyMagnetLink()
{
    if (m_magnetLink.isEmpty())
        return;

    QApplication::clipboard()->setText(m_magnetLink);
    emit notify(tr("Magnet link copied"));
}

void MinimalShareDialog::saveTorrentFile()
{
    if (m_torrentData.isEmpty())
        return;

    const QString fileName = Utils::Fs::toValidFileName(m_name.isEmpty() ? u"shared"_s : m_name) + u".torrent"_s;
    const Path folder = m_tempDir ? m_sourcePath.parentPath() : m_sourcePath;
    const QString chosen = QFileDialog::getSaveFileName(this, tr("Save the .torrent file")
            , (folder / Path(fileName)).data(), tr("Torrent files (*.torrent)"));
    if (chosen.isEmpty())
        return;

    QSaveFile file {chosen};
    if (!file.open(QIODevice::WriteOnly) || (file.write(m_torrentData) != m_torrentData.size()) || !file.commit())
    {
        showError(tr("The .torrent file was not saved"), file.errorString());
        return;
    }

    showError({}, {});
    emit notify(tr("Torrent file saved"));
}
