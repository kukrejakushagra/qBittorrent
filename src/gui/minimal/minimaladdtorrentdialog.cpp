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
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QScreen>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QVBoxLayout>

#include "base/bittorrent/downloadpriority.h"
#include "base/bittorrent/infohash.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrentinfo.h"
#include "base/global.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/torrentadder.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/themedlabel.h"
#include "gui/minimal/widgets/thinprogressbar.h"

namespace
{
    // The size of a file in bytes, stored with each row of the file list.
    const int SIZE_ROLE = Qt::UserRole;

    // Row of the file list: a check box, the file name and its size below the name.
    const int FILE_ROW_HEIGHT = 46;
    const int FILE_ROW_CONTENT_HEIGHT = 36;
    const int CHECK_BOX_SIZE = 16;
    const int CHECK_BOX_GAP = 10;
    const int MAX_VISIBLE_FILE_ROWS = 5;

    // A long path has no spaces. This lets a label break it after each folder name.
    QString breakable(const QString &path)
    {
        QString result;
        result.reserve(path.size() + 16);
        for (const QChar c : path)
        {
            result.append(c);
            if ((c == u'\\') || (c == u'/'))
                result.append(QChar(0x200B));
        }
        return result;
    }

    class FileRowDelegate final : public QStyledItemDelegate
    {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        QSize sizeHint([[maybe_unused]] const QStyleOptionViewItem &option, [[maybe_unused]] const QModelIndex &index) const override
        {
            return {100, FILE_ROW_HEIGHT};
        }

        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);

            const QRect content {(option.rect.left() + 2), (option.rect.top() + ((FILE_ROW_HEIGHT - FILE_ROW_CONTENT_HEIGHT) / 2))
                , (option.rect.width() - 4), FILE_ROW_CONTENT_HEIGHT};

            // The check box is drawn by the style, so it looks like every other check box.
            QStyleOptionViewItem boxOption = option;
            boxOption.rect = QRect(content.left(), (content.top() + 2), CHECK_BOX_SIZE, CHECK_BOX_SIZE);
            boxOption.state &= ~(QStyle::State_On | QStyle::State_Off | QStyle::State_HasFocus | QStyle::State_Selected);
            boxOption.state |= (index.data(Qt::CheckStateRole).toInt() == Qt::Checked) ? QStyle::State_On : QStyle::State_Off;
            const QWidget *widget = option.widget;
            QStyle *style = widget ? widget->style() : nullptr;
            if (style)
                style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &boxOption, painter, widget);

            const int textLeft = content.left() + CHECK_BOX_SIZE + CHECK_BOX_GAP;
            const int textWidth = content.right() - textLeft - 4;

            const QFont nameFont = MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
            painter->setFont(nameFont);
            painter->setPen(MinimalTheme::color(MinimalTheme::Foreground));
            painter->drawText(QRect(textLeft, content.top(), textWidth, 20), (Qt::AlignLeft | Qt::AlignVCenter)
                    , QFontMetrics(nameFont).elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideMiddle, textWidth));

            painter->setFont(MinimalTheme::font(MinimalTheme::FontRole::Small, true));
            painter->setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
            painter->drawText(QRect(textLeft, (content.top() + 20), textWidth, 16), (Qt::AlignLeft | Qt::AlignVCenter)
                    , MinimalUtils::formatSize(index.data(SIZE_ROLE).toLongLong()));

            if (option.state.testFlag(QStyle::State_HasFocus) && option.state.testFlag(QStyle::State_KeyboardFocusChange))
                MinimalTheme::paintFocusRing(painter, QRectF(option.rect).adjusted(0, 2, 0, -2), 10);

            painter->restore();
        }

        bool editorEvent(QEvent *event, QAbstractItemModel *model, [[maybe_unused]] const QStyleOptionViewItem &option
                , const QModelIndex &index) override
        {
            // A click anywhere on the row, or the space bar, ticks or clears the box.
            bool toggle = false;
            if (event->type() == QEvent::MouseButtonRelease)
                toggle = (static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton);
            else if (event->type() == QEvent::KeyPress)
                toggle = (static_cast<QKeyEvent *>(event)->key() == Qt::Key_Space);
            else if (event->type() == QEvent::MouseButtonDblClick)
                return true;

            if (!toggle)
                return false;

            const bool checked = (index.data(Qt::CheckStateRole).toInt() == Qt::Checked);
            model->setData(index, (checked ? Qt::Unchecked : Qt::Checked), Qt::CheckStateRole);
            return true;
        }
    };

    // A thin line between two parts of the dialog.
    class Separator final : public QWidget
    {
    public:
        explicit Separator(QWidget *parent)
            : QWidget(parent)
        {
            setFixedHeight(1);
            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Border));
        }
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
    , m_savePathLabel {new ThemedLabel({}, MinimalTheme::FontRole::Mono, MinimalTheme::Foreground, this)}
    , m_filesHeading {new ThemedLabel(tr("Files in this torrent").toUpper(), MinimalTheme::FontRole::SmallMedium, MinimalTheme::MutedForeground, this)}
    , m_fileList {new QListWidget(this)}
    , m_waiting {new QWidget(this)}
    , m_noteLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
{
    setAttribute(Qt::WA_DeleteOnClose);
    setDialogSize(Size::Large);
    setDescription(tr("Paste a magnet link or choose .torrent files."));

    // The box for the magnet link, with its error text below.
    m_magnetEdit->setPlaceholderText(tr("Paste a magnet link"));
    m_magnetEdit->setAccessibleName(tr("Magnet link"));
    m_magnetEdit->setClearButtonEnabled(false);
    m_linkAction = m_magnetEdit->addAction(QIcon(), QLineEdit::LeadingPosition);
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

    // Shown when the source is known: the folder, then the files or the wait for them.
    auto *saveCaption = new ThemedLabel(tr("Save to"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
    m_savePathLabel->setWordWrap(true);
    auto *changeButton = new PillButton(tr("Change"), PillButton::Variant::Outline, this);
    changeButton->setSize(PillButton::Size::Small);
    changeButton->setLeadingIcon(MinimalTheme::Icon::Folder);
    changeButton->setAccessibleName(tr("Change the folder"));

    auto *saveTextLayout = new QVBoxLayout;
    saveTextLayout->setContentsMargins(0, 0, 0, 0);
    saveTextLayout->setSpacing(0);
    saveTextLayout->addWidget(saveCaption);
    saveTextLayout->addWidget(m_savePathLabel);

    m_saveRow = new QWidget(m_details);
    auto *saveLayout = new QHBoxLayout(m_saveRow);
    saveLayout->setContentsMargins(0, 0, 0, 0);
    saveLayout->setSpacing(12);
    saveLayout->addLayout(saveTextLayout, 1);
    saveLayout->addWidget(changeButton, 0, Qt::AlignVCenter);

    QFont headingFont = m_filesHeading->font();
    headingFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.3);
    m_filesHeading->setFont(headingFont);

    m_fileList->setItemDelegate(new FileRowDelegate(m_fileList));
    m_fileList->setFrameShape(QFrame::NoFrame);
    m_fileList->setSelectionMode(QAbstractItemView::NoSelection);
    m_fileList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_fileList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_fileList->setUniformItemSizes(true);
    m_fileList->setAccessibleName(tr("Files in this torrent"));
    m_fileList->viewport()->setAutoFillBackground(false);
    MinimalTheme::follow(m_fileList->viewport());

    auto *waitingLabel = new ThemedLabel(tr("Getting the file list"), MinimalTheme::FontRole::Body, MinimalTheme::Foreground, m_waiting);
    auto *waitingBar = new ThinProgressBar(m_waiting);
    waitingBar->setIndeterminate(true);
    auto *waitingHint = new ThemedLabel(tr("You can start now. All files are downloaded then.")
        , MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, m_waiting);
    waitingHint->setWordWrap(true);
    auto *waitingLayout = new QVBoxLayout(m_waiting);
    waitingLayout->setContentsMargins(0, 0, 0, 0);
    waitingLayout->setSpacing(8);
    waitingLayout->addWidget(waitingLabel);
    waitingLayout->addWidget(waitingBar);
    waitingLayout->addWidget(waitingHint);

    m_noteLabel->setWordWrap(true);

    auto *detailsLayout = new QVBoxLayout(m_details);
    detailsLayout->setContentsMargins(0, 0, 0, 0);
    detailsLayout->setSpacing(12);
    detailsLayout->addWidget(new Separator(m_details));
    detailsLayout->addWidget(m_saveRow);
    detailsLayout->addWidget(m_filesHeading);
    detailsLayout->addWidget(m_fileList);
    detailsLayout->addWidget(m_waiting);
    detailsLayout->addWidget(m_noteLabel);
    addContent(m_details);

    connect(m_magnetEdit, &QLineEdit::textChanged, this, &MinimalAddTorrentDialog::handleMagnetTextChanged);
    connect(m_chooseButton, &QAbstractButton::clicked, this, &MinimalAddTorrentDialog::chooseFiles);
    connect(changeButton, &QAbstractButton::clicked, this, &MinimalAddTorrentDialog::chooseSavePath);
    connect(m_fileList, &QListWidget::itemChanged, this, &MinimalAddTorrentDialog::updateState);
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
        const int count = m_fileList->count();
        // The priorities are sent only when a file is skipped. Without them the engine downloads everything.
        if (selectedFileCount() < count)
        {
            params.filePriorities.reserve(count);
            for (int i = 0; i < count; ++i)
            {
                const bool wanted = (m_fileList->item(i)->checkState() == Qt::Checked);
                params.filePriorities.append(wanted ? BitTorrent::DownloadPriority::Normal : BitTorrent::DownloadPriority::Ignored);
            }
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
    m_fileList->clear();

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
}

void MinimalAddTorrentDialog::clearSource()
{
    cancelMetadataDownload();
    m_descriptor.reset();
    m_alreadyInList = false;
    m_fileList->clear();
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

    // A torrent with several files keeps them in one folder. The folder name is the same on every line, so it is left out.
    PathList paths = info.filePaths();
    Path::stripRootFolder(paths);

    const QSignalBlocker blocker {m_fileList};
    m_fileList->clear();
    for (int i = 0; i < info.filesCount(); ++i)
    {
        auto *item = new QListWidgetItem(paths.at(i).toString(), m_fileList);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
        item->setData(SIZE_ROLE, info.fileSize(i));
    }
    m_fileList->setFixedHeight(std::min(static_cast<int>(m_fileList->count()), MAX_VISIBLE_FILE_ROWS) * FILE_ROW_HEIGHT);
}

void MinimalAddTorrentDialog::updateState()
{
    const bool sourceReady = m_descriptor.has_value();
    const bool hasFileList = sourceReady && m_descriptor->info().has_value() && !m_alreadyInList;

    m_details->setVisible(sourceReady);
    // Nothing is saved for a torrent that is already in the list.
    m_saveRow->setVisible(!m_alreadyInList);
    m_savePathLabel->setText(breakable(m_savePath.toString()));
    m_filesHeading->setVisible(hasFileList);
    m_fileList->setVisible(hasFileList);
    m_waiting->setVisible(sourceReady && !hasFileList && !m_alreadyInList);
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
}

int MinimalAddTorrentDialog::selectedFileCount() const
{
    int count = 0;
    for (int i = 0; i < m_fileList->count(); ++i)
    {
        if (m_fileList->item(i)->checkState() == Qt::Checked)
            ++count;
    }
    return count;
}

qint64 MinimalAddTorrentDialog::selectedBytes() const
{
    qint64 bytes = 0;
    for (int i = 0; i < m_fileList->count(); ++i)
    {
        const QListWidgetItem *item = m_fileList->item(i);
        if (item->checkState() == Qt::Checked)
            bytes += item->data(SIZE_ROLE).toLongLong();
    }
    return bytes;
}
