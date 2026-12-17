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

#include "minimaladdtorrentdialog.h"

#include <algorithm>

#include <QAction>
#include <QCoreApplication>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPainter>
#include <QPen>
#include <QScopedValueRollback>
#include <QScreen>
#include <QSignalBlocker>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "base/bittorrent/downloadpriority.h"
#include "base/bittorrent/infohash.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrentinfo.h"
#include "base/global.h"
#include "base/utils/fs.h"
#include "gui/minimal/detailsfilelist.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/torrentadder.h"
#include "gui/minimal/widgets/cardframe.h"
#include "gui/minimal/widgets/checkrow.h"
#include "gui/minimal/widgets/elidedlabel.h"
#include "gui/minimal/widgets/iconwidget.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/themedlabel.h"

namespace
{
    // The file list shows this many rows before it scrolls.
    const int FILE_LIST_MAX_HEIGHT = 5 * 54;

    // A small turning arc for work of unknown length.
    class Spinner final : public QWidget
    {
    public:
        explicit Spinner(QWidget *parent)
            : QWidget(parent)
            , m_timer {new QTimer(this)}
        {
            setFixedSize(18, 18);
            m_timer->setInterval(16);
            connect(m_timer, &QTimer::timeout, this, [this]
            {
                m_angle = (m_angle + 6) % 360;
                update();
            });
            MinimalTheme::follow(this);
        }

    protected:
        void showEvent(QShowEvent *event) override
        {
            QWidget::showEvent(event);
            m_timer->start();
        }

        void hideEvent(QHideEvent *event) override
        {
            m_timer->stop();
            QWidget::hideEvent(event);
        }

        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            const QRectF circle = QRectF(rect()).adjusted(2, 2, -2, -2);
            painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Brand, 0.2), 2));
            painter.drawEllipse(circle);
            painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Brand), 2, Qt::SolidLine, Qt::RoundCap));
            painter.drawArc(circle, (-m_angle * 16), (90 * 16));
        }

    private:
        QTimer *m_timer = nullptr;
        int m_angle = 0;
    };
}

MinimalAddTorrentDialog::MinimalAddTorrentDialog(const Path &defaultSavePath, QWidget *parent)
    : MinimalDialog(tr("Add torrent"), parent)
    , m_defaultSavePath {defaultSavePath}
    , m_savePath {defaultSavePath}
    , m_magnetEdit {new QLineEdit(this)}
    , m_errorLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::DestructiveText, this)}
    , m_errorDetailLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_chooseButton {new PillButton(tr("Choose .torrent files"), PillButton::Variant::Outline, this)}
    , m_fileNameLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_details {new QWidget(this)}
    , m_savePathLabel {new ElidedLabel(MinimalTheme::FontRole::Body, MinimalTheme::Foreground, this)}
    , m_freeSpaceLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_torrentNameLabel {new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, this)}
    , m_fileList {new DetailsFileList(nullptr, this)}
    , m_noteLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_skipRow {new CheckRow(tr("Add right away next time"), {}, this)}
{
    setAttribute(Qt::WA_DeleteOnClose);
    setDialogSize(Size::Large);
    setDescription(tr("Paste a magnet link or choose .torrent files."));
    confirmButton()->setLeadingIcon(MinimalTheme::Icon::Download);

    // The box for the magnet link, with a button that empties it and its error text below.
    m_magnetEdit->setPlaceholderText(tr("Paste a magnet link"));
    m_magnetEdit->setAccessibleName(tr("Magnet link"));
    m_magnetEdit->setClearButtonEnabled(false);
    m_linkAction = m_magnetEdit->addAction(QIcon(), QLineEdit::LeadingPosition);
    m_clearAction = m_magnetEdit->addAction(QIcon(), QLineEdit::TrailingPosition);
    m_clearAction->setText(tr("Clear"));
    m_clearAction->setToolTip(tr("Clear"));
    m_clearAction->setVisible(false);
    connect(m_clearAction, &QAction::triggered, m_magnetEdit, &QLineEdit::clear);
    updateIcons();
    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, this, &MinimalAddTorrentDialog::updateIcons);

    m_errorLabel->setWordWrap(true);
    m_errorLabel->hide();
    m_errorDetailLabel->setWordWrap(true);
    m_errorDetailLabel->hide();

    auto *magnetLayout = new QVBoxLayout;
    magnetLayout->setContentsMargins(0, 0, 0, 0);
    magnetLayout->setSpacing(6);
    magnetLayout->addWidget(m_magnetEdit);
    magnetLayout->addWidget(m_errorLabel);
    magnetLayout->addWidget(m_errorDetailLabel);
    contentLayout()->addLayout(magnetLayout);

    // The button for .torrent files, with the name of the chosen file next to it.
    m_chooseButton->setSize(PillButton::Size::Small);
    m_chooseButton->setLeadingIcon(MinimalTheme::Icon::File);
    m_fileNameLabel->setMinimumWidth(0);

    auto *chooseLayout = new QHBoxLayout;
    chooseLayout->setContentsMargins(0, 0, 0, 0);
    chooseLayout->setSpacing(12);
    chooseLayout->addWidget(m_chooseButton);
    chooseLayout->addWidget(m_fileNameLabel, 1);
    contentLayout()->addLayout(chooseLayout);

    // "Save to" and a box with the folder, its free space and "Change".
    m_saveRow = new QWidget(this);
    auto *saveCaption = new ThemedLabel(tr("Save to"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, m_saveRow);
    auto *saveBox = new CardFrame(10, m_saveRow);
    m_savePathLabel->setParent(saveBox);
    m_freeSpaceLabel->setParent(saveBox);
    auto *folderIcon = new MinimalIconWidget(MinimalTheme::Icon::Folder, MinimalTheme::Foreground, 18, saveBox);
    auto *changeButton = new PillButton(tr("Change"), PillButton::Variant::Outline, saveBox);
    changeButton->setSize(PillButton::Size::Small);
    changeButton->setAccessibleName(tr("Change the folder"));

    auto *saveTextLayout = new QVBoxLayout;
    saveTextLayout->setContentsMargins(0, 0, 0, 0);
    saveTextLayout->setSpacing(0);
    saveTextLayout->addWidget(m_savePathLabel);
    saveTextLayout->addWidget(m_freeSpaceLabel);

    auto *saveBoxLayout = new QHBoxLayout(saveBox);
    saveBoxLayout->setContentsMargins(12, 8, 10, 8);
    saveBoxLayout->setSpacing(12);
    saveBoxLayout->addWidget(folderIcon, 0, Qt::AlignVCenter);
    saveBoxLayout->addLayout(saveTextLayout, 1);
    saveBoxLayout->addWidget(changeButton, 0, Qt::AlignVCenter);

    auto *saveLayout = new QVBoxLayout(m_saveRow);
    saveLayout->setContentsMargins(0, 0, 0, 0);
    saveLayout->setSpacing(6);
    saveLayout->addWidget(saveCaption);
    saveLayout->addWidget(saveBox);
    addContent(m_saveRow);

    // While a magnet link waits for its file list.
    auto *waitingBox = new CardFrame(10, this);
    waitingBox->setFillToken(MinimalTheme::BrandSoft);
    waitingBox->setBorderVisible(false);
    m_waiting = waitingBox;
    auto *spinner = new Spinner(waitingBox);
    auto *waitingLabel = new ThemedLabel(tr("Getting the file list from peers…"), MinimalTheme::FontRole::BodyMedium
        , MinimalTheme::Foreground, waitingBox);
    waitingLabel->setWordWrap(true);
    auto *waitingHint = new ThemedLabel(tr("You can add it now. It starts by itself, with all files, when the list arrives.")
        , MinimalTheme::FontRole::Small, MinimalTheme::Foreground, waitingBox);
    waitingHint->setWordWrap(true);
    auto *waitingTextLayout = new QVBoxLayout;
    waitingTextLayout->setContentsMargins(0, 0, 0, 0);
    waitingTextLayout->setSpacing(2);
    waitingTextLayout->addWidget(waitingLabel);
    waitingTextLayout->addWidget(waitingHint);
    auto *waitingLayout = new QHBoxLayout(waitingBox);
    waitingLayout->setContentsMargins(14, 12, 14, 12);
    waitingLayout->setSpacing(12);
    waitingLayout->addWidget(spinner, 0, Qt::AlignVCenter);
    waitingLayout->addLayout(waitingTextLayout, 1);

    // The name of the torrent, "Files in this torrent" with "Select none", and the files.
    m_torrentNameLabel->setWordWrap(true);
    m_filesHeader = new QWidget(m_details);
    auto *filesHeading = new ThemedLabel(tr("Files in this torrent"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, m_filesHeader);
    m_selectAllButton = new PillButton(tr("Select none"), PillButton::Variant::Text, m_filesHeader);
    m_selectAllButton->setSize(PillButton::Size::Small);
    auto *filesHeaderLayout = new QHBoxLayout(m_filesHeader);
    filesHeaderLayout->setContentsMargins(0, 0, 0, 0);
    filesHeaderLayout->setSpacing(8);
    filesHeaderLayout->addWidget(filesHeading, 1, Qt::AlignVCenter);
    filesHeaderLayout->addWidget(m_selectAllButton, 0, Qt::AlignVCenter);

    // The same folders as in the Files tab, with checkboxes only: whole folders can be skipped before adding.
    m_fileList->setAccessibleName(tr("Files in this torrent"));
    m_fileList->setPreferredMaximumHeight(FILE_LIST_MAX_HEIGHT);

    m_noteLabel->setWordWrap(true);

    auto *nameLayout = new QVBoxLayout;
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(0);
    nameLayout->addWidget(m_torrentNameLabel);
    nameLayout->addWidget(m_filesHeader);

    auto *detailsLayout = new QVBoxLayout(m_details);
    detailsLayout->setContentsMargins(0, 0, 0, 0);
    detailsLayout->setSpacing(8);
    detailsLayout->addLayout(nameLayout);
    detailsLayout->addWidget(m_fileList);
    detailsLayout->addWidget(m_noteLabel);
    addContent(m_waiting);
    addContent(m_details);

    // Turns this screen off for the links and files that come next.
    m_skipRow->setHelp(tr("Skip this screen: links and files are added with all files, to %1. You can change this in Settings.")
        .arg(m_defaultSavePath.toString()));
    m_skipRow->setChecked(!TorrentAdder::isAddScreenShown());
    addContent(m_skipRow);

    connect(m_magnetEdit, &QLineEdit::textChanged, this, &MinimalAddTorrentDialog::handleMagnetTextChanged);
    connect(m_chooseButton, &QAbstractButton::clicked, this, &MinimalAddTorrentDialog::chooseFiles);
    connect(changeButton, &QAbstractButton::clicked, this, &MinimalAddTorrentDialog::chooseSavePath);
    connect(m_selectAllButton, &QAbstractButton::clicked, m_fileList, &DetailsFileList::selectAllOrNone);
    connect(m_fileList, &DetailsFileList::selectionChanged, this, &MinimalAddTorrentDialog::updateState);
    connect(m_fileList, &DetailsFileList::contentHeightChanged, this, &MinimalAddTorrentDialog::scheduleFit);
    connect(m_skipRow, &CheckRow::toggled, this, [](const bool checked)
    {
        TorrentAdder::setAddScreenShown(!checked);
    });
    if (const BitTorrent::Session *session = BitTorrent::Session::instance())
        connect(session, &BitTorrent::Session::metadataDownloaded, this, &MinimalAddTorrentDialog::handleMetadataDownloaded);

    updateState();
}

MinimalAddTorrentDialog::~MinimalAddTorrentDialog()
{
    cancelMetadataDownload();
}

void MinimalAddTorrentDialog::setSource(const QString &source)
{
    const QString text = source.trimmed();
    if (text.isEmpty())
        return;

    // A source from outside shows this screen on purpose. It is not added at once.
    const QScopedValueRollback guard {m_sourceFromOutside, true};
    if (MinimalUtils::looksLikeMagnet(text))
    {
        m_magnetEdit->setText(text);
        // A link is long. Its start says more than its end.
        m_magnetEdit->setCursorPosition(0);
    }
    else
    {
        loadFile(text);
    }
}

void MinimalAddTorrentDialog::accept()
{
    if (!m_descriptor)
        return;

    const bool hasFileList = m_descriptor->info().has_value();
    if (hasFileList && (selectedFileCount() == 0))
        return;

    BitTorrent::AddTorrentParams params;
    if (m_savePath != m_defaultSavePath)
    {
        params.savePath = m_savePath;
        params.useAutoTMM = false;
    }

    qint64 bytes = -1;
    if (hasFileList)
    {
        bytes = selectedBytes();
        const QList<bool> wantedFiles = m_fileList->wantedFiles();
        // The priorities are sent only when a file is skipped. Without them the engine downloads everything.
        if (selectedFileCount() < wantedFiles.size())
        {
            params.filePriorities.reserve(wantedFiles.size());
            for (const bool wanted : wantedFiles)
                params.filePriorities.append(wanted ? BitTorrent::DownloadPriority::Normal : BitTorrent::DownloadPriority::Ignored);
        }
    }

    // The engine stops its own search for the file list when the torrent is added.
    m_metadataRequested = false;
    emit addRequested(*m_descriptor, params, m_savePath, bytes);
    MinimalDialog::accept();
}

void MinimalAddTorrentDialog::done(const int result)
{
    if (result != QDialog::Accepted)
        cancelMetadataDownload();
    MinimalDialog::done(result);
}

void MinimalAddTorrentDialog::handleMagnetTextChanged(const QString &text)
{
    m_clearAction->setVisible(!text.isEmpty());
    const QString link = text.trimmed();
    if (link.isEmpty())
    {
        // An empty box does not take a chosen file away.
        if (!m_sourceIsFile)
            clearSource();
        showError({});
        updateState();
        return;
    }

    m_sourceIsFile = false;
    m_fileNameLabel->clear();

    if (MinimalUtils::isFullMagnetLink(link))
    {
        if (const auto descriptor = TorrentAdder::loadSource(link))
        {
            showError({});
            setDescriptor(descriptor.value());
            return;
        }
    }

    clearSource();
    showError(tr("This is not a full magnet link. It should start with magnet:?xt=urn:btih:"));
    updateState();
}

void MinimalAddTorrentDialog::chooseFiles()
{
    const QStringList paths = TorrentAdder::pickTorrentFiles(this);
    if (paths.isEmpty())
        return;

    if (paths.size() == 1)
    {
        loadFile(paths.first());
        return;
    }

    emit filesChosen(paths);
    reject();
}

void MinimalAddTorrentDialog::chooseSavePath()
{
    const QString chosen = QFileDialog::getExistingDirectory(this, tr("Choose the folder to save to"), m_savePath.data());
    if (chosen.isEmpty())
        return;

    m_savePath = Path(chosen);
    updateState();
}

void MinimalAddTorrentDialog::loadFile(const QString &path)
{
    const QString fileName = TorrentAdder::sourceName(path);
    const auto descriptor = TorrentAdder::loadSource(path);

    {
        const QSignalBlocker blocker {m_magnetEdit};
        m_magnetEdit->clear();
    }
    m_clearAction->setVisible(false);

    if (!descriptor)
    {
        clearSource();
        m_sourceIsFile = false;
        m_fileNameLabel->clear();
        showError(tr("%1 is damaged or is not a torrent file. Choose another file.").arg(fileName), descriptor.error());
        updateState();
        return;
    }

    showError({});
    m_sourceIsFile = true;
    m_fileNameLabel->setText(fileName);
    setDescriptor(descriptor.value());
}

void MinimalAddTorrentDialog::setDescriptor(const BitTorrent::TorrentDescriptor &descriptor)
{
    cancelMetadataDownload();
    m_descriptor = descriptor;
    m_alreadyInList = false;
    m_fileList->setPickFiles({}, {});

    BitTorrent::Session *session = BitTorrent::Session::instance();
    if (session && session->findTorrent(descriptor.infoHash()))
    {
        m_alreadyInList = true;
    }
    else if (descriptor.info().has_value())
    {
        showFiles();
    }
    else if (session)
    {
        // A magnet link has no file list. The engine asks other peers for it.
        m_metadataRequested = session->downloadMetadata(descriptor);
    }

    updateState();
    addAtOnceIfWanted();
}

void MinimalAddTorrentDialog::addAtOnceIfWanted()
{
    // "Add right away next time": what is typed or chosen here does not wait for the file list.
    if (m_sourceFromOutside || !m_skipRow->isChecked() || !m_descriptor || m_alreadyInList)
        return;

    QTimer::singleShot(0, this, [this]
    {
        if (m_descriptor && !m_alreadyInList && isVisible())
            accept();
    });
}

void MinimalAddTorrentDialog::clearSource()
{
    cancelMetadataDownload();
    m_descriptor.reset();
    m_alreadyInList = false;
    m_fileList->setPickFiles({}, {});
}

void MinimalAddTorrentDialog::handleMetadataDownloaded(const BitTorrent::TorrentInfo &info)
{
    if (!m_descriptor || m_descriptor->info().has_value() || !info.matchesInfoHash(m_descriptor->infoHash()))
        return;

    // The engine has ended its search itself.
    m_metadataRequested = false;
    m_descriptor->setTorrentInfo(info);
    showFiles();
    updateState();
}

void MinimalAddTorrentDialog::cancelMetadataDownload()
{
    if (!m_metadataRequested || !m_descriptor)
        return;

    m_metadataRequested = false;
    if (BitTorrent::Session *session = BitTorrent::Session::instance())
        session->cancelDownloadMetadata(BitTorrent::TorrentID::fromInfoHash(m_descriptor->infoHash()));
}

void MinimalAddTorrentDialog::showError(const QString &text, const QString &detail)
{
    m_errorLabel->setText(text);
    m_errorLabel->setVisible(!text.isEmpty());
    m_errorDetailLabel->setText(detail);
    m_errorDetailLabel->setVisible(!detail.isEmpty());

    const bool boxHasError = !text.isEmpty() && !m_magnetEdit->text().trimmed().isEmpty();
    if (m_magnetEdit->property("minimalError").toBool() != boxHasError)
    {
        m_magnetEdit->setProperty("minimalError", boxHasError);
        m_magnetEdit->style()->unpolish(m_magnetEdit);
        m_magnetEdit->style()->polish(m_magnetEdit);
    }
}

void MinimalAddTorrentDialog::showFiles()
{
    const BitTorrent::TorrentInfo &info = *m_descriptor->info();

    // A torrent with several files keeps them in one folder. The list does not show that folder.
    PathList paths = info.filePaths();
    Path::stripRootFolder(paths);

    QStringList names;
    QList<qint64> sizes;
    names.reserve(paths.size());
    sizes.reserve(paths.size());
    for (int i = 0; i < info.filesCount(); ++i)
    {
        names.append(paths.at(i).data());
        sizes.append(info.fileSize(i));
    }
    m_fileList->setPickFiles(names, sizes);
}

void MinimalAddTorrentDialog::updateState()
{
    const bool sourceReady = m_descriptor.has_value();
    const bool hasFileList = sourceReady && m_descriptor->info().has_value() && !m_alreadyInList;

    // Nothing is saved for a torrent that is already in the list.
    m_saveRow->setVisible(!m_alreadyInList);
    m_savePathLabel->setText(m_savePath.toString());
    m_freeSpaceLabel->setText(MinimalUtils::formatFreeSpace(Utils::Fs::freeDiskSpaceOnPath(m_savePath)));
    m_freeSpaceLabel->setVisible(!m_freeSpaceLabel->text().isEmpty());
    m_waiting->setVisible(sourceReady && !hasFileList && !m_alreadyInList);
    m_details->setVisible(hasFileList || m_alreadyInList);
    m_torrentNameLabel->setText(sourceReady ? m_descriptor->name() : QString());
    m_torrentNameLabel->setVisible(hasFileList && !m_torrentNameLabel->text().isEmpty());
    m_filesHeader->setVisible(hasFileList);
    m_fileList->setVisible(hasFileList);
    if (hasFileList)
        m_selectAllButton->setText((selectedFileCount() == m_fileList->fileCount()) ? tr("Select none") : tr("Select all"));
    m_noteLabel->setVisible(m_alreadyInList);
    if (m_alreadyInList)
        m_noteLabel->setText(tr("This torrent is already in your list. Nothing is added twice; only new trackers from this source are added."));

    if (!sourceReady)
    {
        setConfirmText(MinimalUtils::addConfirmText(false, 0, 0));
        setConfirmEnabled(false);
    }
    else if (m_alreadyInList)
    {
        setConfirmText(tr("Add its trackers"));
        setConfirmEnabled(true);
    }
    else if (hasFileList)
    {
        const int count = selectedFileCount();
        setConfirmText(MinimalUtils::addConfirmText(true, count, selectedBytes()));
        setConfirmEnabled(MinimalUtils::isAddConfirmEnabled(true, count));
    }
    else
    {
        setConfirmText(MinimalUtils::addConfirmTextWithoutFileList());
        setConfirmEnabled(true);
    }

    scheduleFit();
}

void MinimalAddTorrentDialog::scheduleFit()
{
    if (!isVisible() || m_fitScheduled)
        return;

    m_fitScheduled = true;
    QTimer::singleShot(0, this, &MinimalAddTorrentDialog::fitToContent);
}

void MinimalAddTorrentDialog::fitToContent()
{
    m_fitScheduled = false;
    if (!isVisible())
        return;

    // Parts of the dialog were shown or hidden and texts have wrapped again. The layouts report the new
    // height only after they have worked through their own requests, so this may take more than one step.
    for (int step = 0; step < 4; ++step)
    {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        const int wantedHeight = sizeHint().height();
        if (wantedHeight == height())
            break;
        resize(width(), wantedHeight);
    }

    // The dialog grows and shrinks around the place where it was put, and stays on the screen.
    QRect frame = frameGeometry();
    frame.moveCenter(m_anchorCenter);
    if (const QScreen *currentScreen = screen())
    {
        const QRect available = currentScreen->availableGeometry();
        if (frame.bottom() > available.bottom())
            frame.moveBottom(available.bottom());
        if (frame.top() < available.top())
            frame.moveTop(available.top());
    }
    m_fitting = true;
    move(frame.topLeft());
    m_fitting = false;
}

void MinimalAddTorrentDialog::moveEvent(QMoveEvent *event)
{
    MinimalDialog::moveEvent(event);
    // The window system or the owner has put the dialog somewhere. That place is kept when the height changes.
    if (!m_fitting)
        m_anchorCenter = frameGeometry().center();
}

void MinimalAddTorrentDialog::updateIcons()
{
    m_linkAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Link, MinimalTheme::color(MinimalTheme::MutedForeground)));
    m_clearAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Close, MinimalTheme::color(MinimalTheme::MutedForeground)));
}

int MinimalAddTorrentDialog::selectedFileCount() const
{
    return m_fileList->tickedCount();
}

qint64 MinimalAddTorrentDialog::selectedBytes() const
{
    return m_fileList->tickedSize();
}
