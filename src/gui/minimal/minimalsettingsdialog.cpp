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

#include "minimalsettingsdialog.h"

#include <QtSystemDetection>
#include <QAbstractButton>
#include <QFontMetrics>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#endif

#include "base/bittorrent/session.h"
#include "base/global.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/utils/fs.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/storrentversion.h"
#include "gui/minimal/torrentadder.h"
#include "gui/minimal/widgets/elidedlabel.h"
#include "gui/minimal/widgets/infotip.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/segmentedcontrol.h"
#include "gui/minimal/widgets/switchbutton.h"
#include "gui/minimal/widgets/themedlabel.h"

namespace
{
    const int MAX_CONNECTIONS = 2000;
    const int NUMBER_FIELD_WIDTH = 104;

    // One setting: a label with an optional (i) and an optional line that shows the current state on the left,
    // a control on the right, and a line below.
    class SettingRow final : public QWidget
    {
    public:
        SettingRow(const QString &label, const QString &help, QWidget *state, QWidget *control, QWidget *parent)
            : QWidget(parent)
        {
            auto *labelWidget = new ThemedLabel(label, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, this);
            control->setParent(this);
            control->setAccessibleName(label);
            if (!help.isEmpty())
                control->setAccessibleDescription(help);

            auto *labelLayout = new QHBoxLayout;
            labelLayout->setContentsMargins(0, 0, 0, 0);
            labelLayout->setSpacing(4);
            labelLayout->addWidget(labelWidget, 0, Qt::AlignVCenter);
            if (!help.isEmpty())
                labelLayout->addWidget(new InfoTip(help, this), 0, Qt::AlignVCenter);
            labelLayout->addStretch(1);

            auto *textLayout = new QVBoxLayout;
            textLayout->setContentsMargins(0, 0, 0, 0);
            textLayout->setSpacing(0);
            textLayout->addLayout(labelLayout);
            if (state)
            {
                state->setParent(this);
                if (auto *stateLabel = qobject_cast<QLabel *>(state))
                    stateLabel->setWordWrap(true);
                textLayout->addWidget(state);
            }

            auto *layout = new QHBoxLayout(this);
            layout->setContentsMargins(0, 10, 0, 11);
            layout->setSpacing(16);
            layout->addLayout(textLayout, 1);
            layout->addWidget(control, 0, Qt::AlignVCenter);

            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.fillRect(0, (height() - 1), width(), 1, MinimalTheme::color(MinimalTheme::Border));
        }
    };

    // "About sTorrent" with the version: a row that opens the About dialog.
    class AboutRow final : public QAbstractButton
    {
    public:
        explicit AboutRow(QWidget *parent)
            : QAbstractButton(parent)
        {
            setCursor(Qt::PointingHandCursor);
            setFocusPolicy(Qt::StrongFocus);
            setAccessibleName(MinimalSettingsDialog::tr("About sTorrent"));
            setAccessibleDescription(versionText());
            MinimalTheme::follow(this);
        }

        QSize sizeHint() const override
        {
            const int textHeight = QFontMetrics(MinimalTheme::font(MinimalTheme::FontRole::BodyMedium)).height()
                    + QFontMetrics(MinimalTheme::font(MinimalTheme::FontRole::Small)).height();
            return {320, (textHeight + 22)};
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            if (underMouse() || isDown())
                painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Accent));

            const QFont titleFont = MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
            const QFont smallFont = MinimalTheme::font(MinimalTheme::FontRole::Small);
            const int titleHeight = QFontMetrics(titleFont).height();
            const int smallHeight = QFontMetrics(smallFont).height();
            const int top = (height() - titleHeight - smallHeight) / 2;
            const QRect textRect = rect().adjusted(0, 0, -32, 0);

            painter.setFont(titleFont);
            painter.setPen(MinimalTheme::color(MinimalTheme::Foreground));
            painter.drawText(QRect(textRect.left(), top, textRect.width(), titleHeight), (Qt::AlignLeft | Qt::AlignVCenter), MinimalSettingsDialog::tr("About sTorrent"));
            painter.setFont(smallFont);
            painter.setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
            painter.drawText(QRect(textRect.left(), (top + titleHeight), textRect.width(), smallHeight), (Qt::AlignLeft | Qt::AlignVCenter), versionText());

            const QRectF chevron {(width() - 22.0), ((height() - 18) / 2.0), 18, 18};
            MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::ChevronRight, chevron, MinimalTheme::color(MinimalTheme::Foreground));
            if (hasFocus())
                MinimalTheme::paintFocusRing(&painter, QRectF(rect()).adjusted(1, 1, -1, -1), 8);
        }

        void enterEvent(QEnterEvent *event) override
        {
            QAbstractButton::enterEvent(event);
            update();
        }

        void leaveEvent(QEvent *event) override
        {
            QAbstractButton::leaveEvent(event);
            update();
        }

    private:
        static QString versionText()
        {
            return MinimalSettingsDialog::tr("Version %1").arg(QStringLiteral(STORRENT_VERSION));
        }
    };

    ThemedLabel *createStateLabel(const QString &text = {})
    {
        return new ThemedLabel(text, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground);
    }

    QSpinBox *createNumberField(const int value)
    {
        auto *field = new QSpinBox;
        field->setRange(1, MAX_CONNECTIONS);
        field->setValue(value);
        field->setFixedWidth(NUMBER_FIELD_WIDTH);
        field->setFont(MinimalTheme::font(MinimalTheme::FontRole::Body, true));
        // The limits are compared when the owner has finished typing, not after each digit.
        field->setKeyboardTracking(false);
        return field;
    }

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    // On Linux the desktop starts every program that has a desktop file in this folder.
    QString autostartFilePath()
    {
        return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/autostart/sTorrent.desktop"_s;
    }

    bool isAutostartEnabled()
    {
        return QFile::exists(autostartFilePath());
    }

    void setAutostartEnabled(const bool enabled)
    {
        const QString filePath = autostartFilePath();
        if (!enabled)
        {
            QFile::remove(filePath);
            return;
        }

        QString command = u"\"%1\""_s.arg(QCoreApplication::applicationFilePath());
        const Profile *profile = Profile::instance();
        if (!profile->rootPath().isEmpty())
            command += u" \"--profile=%1\""_s.arg(profile->rootPath().toString());
        if (!profile->configurationName().isEmpty())
            command += u" \"--configuration=%1\""_s.arg(profile->configurationName());
        command += u" --start-hidden"_s;

        QDir().mkpath(QFileInfo(filePath).absolutePath());
        QFile file {filePath};
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
            return;

        const QString content = u"[Desktop Entry]\nType=Application\nName=sTorrent\nExec=%1\nTerminal=false\n"_s.arg(command);
        file.write(content.toUtf8());
    }
#endif
}

MinimalSettingsDialog::MinimalSettingsDialog(QWidget *parent)
    : MinimalDialog(tr("Settings"), parent)
    , m_initial {load()}
    , m_downloadFolder {m_initial.downloadFolder}
{
    setAttribute(Qt::WA_DeleteOnClose);
    setDialogSize(Size::Wide);
    setConfirmText(tr("Save settings"));
    contentLayout()->setSpacing(0);

    // The theme changes at once, so that the owner sees it. Cancel takes it back.
    m_themeControl = new SegmentedControl(SegmentedControl::Variant::Segments);
    m_themeControl->setSize(SegmentedControl::Size::Small);
    m_themeControl->addOption(static_cast<int>(MinimalTheme::Scheme::System), tr("System"));
    m_themeControl->addOption(static_cast<int>(MinimalTheme::Scheme::Light), tr("Light"));
    m_themeControl->addOption(static_cast<int>(MinimalTheme::Scheme::Dark), tr("Dark"));
    m_themeControl->addOption(static_cast<int>(MinimalTheme::Scheme::Sepia), tr("Sepia"));
    m_themeControl->setCurrentValue(static_cast<int>(m_initial.theme));
    addContent(new SettingRow(tr("Theme"), tr("System follows your computer."), nullptr, m_themeControl, this));
    connect(m_themeControl, &SegmentedControl::valueChanged, this, [](const QVariant &value)
    {
        MinimalTheme::setScheme(static_cast<MinimalTheme::Scheme>(value.toInt()));
    });

    // The folder and its free space are a state, so they stay on the page.
    m_folderHint = new ElidedLabel(MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground);
    auto *folderButton = new PillButton(tr("Change"), PillButton::Variant::Outline);
    folderButton->setSize(PillButton::Size::Small);
    addContent(new SettingRow(tr("Download folder"), {}, m_folderHint, folderButton, this));
    folderButton->setAccessibleName(tr("Change the download folder"));
    showDownloadFolder();

#if defined(Q_OS_WIN)
    m_startSwitch = new SwitchButton;
    m_startSwitch->setChecked(m_initial.startWithSystem);
    addContent(new SettingRow(tr("Start with Windows"), tr("sTorrent starts in the tray when you sign in."), nullptr, m_startSwitch, this));
#elif defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    m_startSwitch = new SwitchButton;
    m_startSwitch->setChecked(m_initial.startWithSystem);
    addContent(new SettingRow(tr("Start when you sign in"), tr("sTorrent starts in the tray when you sign in."), nullptr, m_startSwitch, this));
#endif

    m_closeToTraySwitch = new SwitchButton;
    m_closeToTraySwitch->setChecked(m_initial.closeToTray);
    addContent(new SettingRow(tr("Close to the tray"), tr("The close button hides the window. Use Exit in the More menu to quit.")
        , nullptr, m_closeToTraySwitch, this));

    m_awakeSwitch = new SwitchButton;
    m_awakeSwitch->setChecked(m_initial.keepAwake);
    addContent(new SettingRow(tr("Keep the PC awake"), tr("No sleep while a download is running."), nullptr, m_awakeSwitch, this));

    m_addScreenSwitch = new SwitchButton;
    m_addScreenSwitch->setChecked(m_initial.showAddScreen);
    addContent(new SettingRow(tr("Show the Add torrent screen")
        , tr("When this is off, links and .torrent files are added right away, with all files, to the download folder.")
        , nullptr, m_addScreenSwitch, this));

    m_connectionsSpin = createNumberField(m_initial.maxConnections);
    addContent(new SettingRow(tr("Connections, all torrents"), tr("The most peers sTorrent talks to at once."), nullptr, m_connectionsSpin, this));

    // Shown only when the number was lowered to the limit for all torrents.
    m_perTorrentHint = createStateLabel();
    m_perTorrentHint->hide();
    m_perTorrentSpin = createNumberField(m_initial.maxConnectionsPerTorrent);
    addContent(new SettingRow(tr("Connections per torrent"), tr("The most peers for a single torrent."), m_perTorrentHint, m_perTorrentSpin, this));

    m_finishControl = new SegmentedControl(SegmentedControl::Variant::Segments);
    m_finishControl->setSize(SegmentedControl::Size::Small);
    m_finishControl->addOption(static_cast<int>(FinishAction::Nothing), tr("Keep seeding"));
    m_finishControl->addOption(static_cast<int>(FinishAction::Exit), tr("Exit sTorrent"));
    m_finishControl->addOption(static_cast<int>(FinishAction::Sleep), tr("Sleep"));
    m_finishControl->addOption(static_cast<int>(FinishAction::ShutDown), tr("Shut down"));
    m_finishControl->setCurrentValue(static_cast<int>(m_initial.finishAction));
    addContent(new SettingRow(tr("When downloads finish")
        , tr("Keep seeding shares what you downloaded with other people. Sleep and Shut down give you 15 seconds to cancel first.")
        , nullptr, m_finishControl, this));

    auto *aboutRow = new AboutRow(this);
    addContent(aboutRow);

    connect(folderButton, &QAbstractButton::clicked, this, &MinimalSettingsDialog::chooseDownloadFolder);
    connect(m_connectionsSpin, &QSpinBox::valueChanged, this, [this] { limitPerTorrentConnections(true); });
    connect(m_perTorrentSpin, &QSpinBox::valueChanged, this, [this] { limitPerTorrentConnections(false); });
    connect(aboutRow, &QAbstractButton::clicked, this, &MinimalSettingsDialog::aboutRequested);
}

void MinimalSettingsDialog::accept()
{
    // A number that is still being typed counts too.
    m_connectionsSpin->interpretText();
    m_perTorrentSpin->interpretText();
    if (m_perTorrentSpin->value() > m_connectionsSpin->value())
        m_perTorrentSpin->setValue(m_connectionsSpin->value());

    Values values;
    values.startWithSystem = m_startSwitch ? m_startSwitch->isChecked() : m_initial.startWithSystem;
    values.keepAwake = m_awakeSwitch->isChecked();
    values.closeToTray = m_closeToTraySwitch->isChecked();
    values.showAddScreen = m_addScreenSwitch->isChecked();
    values.downloadFolder = m_downloadFolder;
    values.maxConnections = m_connectionsSpin->value();
    values.maxConnectionsPerTorrent = m_perTorrentSpin->value();
    values.finishAction = static_cast<FinishAction>(m_finishControl->currentValue().toInt());
    values.theme = static_cast<MinimalTheme::Scheme>(m_themeControl->currentValue().toInt());
    store(values);

    emit saved();
    MinimalDialog::accept();
}

void MinimalSettingsDialog::reject()
{
    MinimalTheme::setScheme(m_initial.theme);
    MinimalDialog::reject();
}

MinimalSettingsDialog::Values MinimalSettingsDialog::load()
{
    Values values;
    values.theme = MinimalTheme::scheme();
    values.showAddScreen = TorrentAdder::isAddScreenShown();

    if (const Preferences *pref = Preferences::instance())
    {
#if defined(Q_OS_WIN)
        values.startWithSystem = pref->WinStartup();
#elif defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
        values.startWithSystem = isAutostartEnabled();
#endif
        values.keepAwake = pref->preventFromSuspendWhenDownloading();
        values.closeToTray = pref->closeToTray();

        if (pref->shutdownWhenDownloadsComplete())
            values.finishAction = FinishAction::ShutDown;
        else if (pref->suspendWhenDownloadsComplete())
            values.finishAction = FinishAction::Sleep;
        else if (pref->shutdownqBTWhenDownloadsComplete())
            values.finishAction = FinishAction::Exit;
    }

    if (const BitTorrent::Session *session = BitTorrent::Session::instance())
    {
        values.downloadFolder = session->savePath();
        // The engine stores "no limit" as a number below 1. The dialog shows it as the highest number.
        const auto shown = [](const int limit) { return ((limit < 1) || (limit > MAX_CONNECTIONS)) ? MAX_CONNECTIONS : limit; };
        values.maxConnections = shown(session->maxConnections());
        values.maxConnectionsPerTorrent = std::min(shown(session->maxConnectionsPerTorrent()), values.maxConnections);
    }

    return values;
}

void MinimalSettingsDialog::store(const Values &values) const
{
    if (values.theme != m_initial.theme)
        MinimalTheme::saveScheme(values.theme);
    MinimalTheme::setScheme(values.theme);

    if (values.showAddScreen != m_initial.showAddScreen)
        TorrentAdder::setAddScreenShown(values.showAddScreen);

    // Only what the owner changed is written, so that values this dialog cannot show
    // (for example "no limit" for the connections) stay as they are.
    if (Preferences *pref = Preferences::instance())
    {
        if (values.startWithSystem != m_initial.startWithSystem)
        {
#if defined(Q_OS_WIN)
            pref->setWinStartup(values.startWithSystem);
#elif defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
            setAutostartEnabled(values.startWithSystem);
#endif
        }

        if (values.keepAwake != m_initial.keepAwake)
            pref->setPreventFromSuspendWhenDownloading(values.keepAwake);
        if (values.closeToTray != m_initial.closeToTray)
            pref->setCloseToTray(values.closeToTray);

        if (values.finishAction != m_initial.finishAction)
        {
            pref->setShutdownWhenDownloadsComplete(values.finishAction == FinishAction::ShutDown);
            pref->setSuspendWhenDownloadsComplete(values.finishAction == FinishAction::Sleep);
            pref->setHibernateWhenDownloadsComplete(false);
            pref->setRebootWhenDownloadsComplete(false);
            pref->setShutdownqBTWhenDownloadsComplete(values.finishAction == FinishAction::Exit);
            // "Exit sTorrent" closes the program without a question. Sleep and shut down keep their countdown.
            if (values.finishAction == FinishAction::Exit)
                pref->setDontConfirmAutoExit(true);
        }

        pref->apply();
    }

    if (BitTorrent::Session *session = BitTorrent::Session::instance())
    {
        if (values.downloadFolder != m_initial.downloadFolder)
            session->setSavePath(values.downloadFolder);
        if (values.maxConnections != m_initial.maxConnections)
            session->setMaxConnections(values.maxConnections);
        if (values.maxConnectionsPerTorrent != m_initial.maxConnectionsPerTorrent)
            session->setMaxConnectionsPerTorrent(values.maxConnectionsPerTorrent);
    }
}

void MinimalSettingsDialog::chooseDownloadFolder()
{
    const QString chosen = QFileDialog::getExistingDirectory(this, tr("Choose the download folder"), m_downloadFolder.data());
    if (chosen.isEmpty())
        return;

    m_downloadFolder = Path(chosen);
    showDownloadFolder();
}

void MinimalSettingsDialog::limitPerTorrentConnections(const bool allTorrentsLimitChanged)
{
    const int limit = m_connectionsSpin->value();
    if (m_perTorrentSpin->value() > limit)
    {
        const QSignalBlocker blocker {m_perTorrentSpin};
        m_perTorrentSpin->setValue(limit);
        m_perTorrentHint->setText(tr("Lowered to %1. It cannot be higher than the limit for all torrents.").arg(limit));
        m_perTorrentHint->show();
    }
    else if (!allTorrentsLimitChanged)
    {
        m_perTorrentHint->hide();
    }

    if (isVisible())
        adjustSize();
}

void MinimalSettingsDialog::showDownloadFolder()
{
    if (m_downloadFolder.isEmpty())
    {
        m_folderHint->setText(tr("No folder chosen"));
    }
    else
    {
        const QString freeSpace = MinimalUtils::formatFreeSpace(Utils::Fs::freeDiskSpaceOnPath(m_downloadFolder));
        m_folderHint->setText(freeSpace.isEmpty() ? m_downloadFolder.toString()
            : tr("%1 · %2", "folder · free space").arg(m_downloadFolder.toString(), freeSpace));
    }
    if (isVisible())
        adjustSize();
}
