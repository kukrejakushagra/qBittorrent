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

#include "minimaltray.h"

#include <algorithm>
#include <chrono>

#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QTimer>

#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/preferences.h"
#include "gui/desktopintegration.h"
#include "gui/interfaces/iguiapplication.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/powermanagement/powermanagement.h"

using namespace std::chrono_literals;

namespace
{
    // How often the "keep the PC awake" state is checked again.
    const std::chrono::seconds KEEP_AWAKE_INTERVAL = 30s;
}

MinimalTray::MinimalTray(IGUIApplication *app, QObject *parent)
    : QObject(parent)
    , m_app {app}
    , m_keepAwakeTimer {new QTimer(this)}
    , m_powerManagement {std::make_unique<PowerManagement>()}
{
    populateMenu();

    DesktopIntegration *desktopIntegration = m_app->desktopIntegration();
    // A click on the tray icon, or on a notification, opens the window.
    connect(desktopIntegration, &DesktopIntegration::activationRequested, this, &MinimalTray::openRequested);
    connect(desktopIntegration, &DesktopIntegration::notificationClicked, this, &MinimalTray::openRequested);

    const BitTorrent::Session *session = BitTorrent::Session::instance();
    connect(session, &BitTorrent::Session::statsUpdated, this, &MinimalTray::updateToolTip);
    updateToolTip();

    m_keepAwakeTimer->setInterval(KEEP_AWAKE_INTERVAL);
    connect(m_keepAwakeTimer, &QTimer::timeout, this, &MinimalTray::updateKeepAwake);
    connect(Preferences::instance(), &Preferences::changed, this, &MinimalTray::updateKeepAwake);
    // Downloads that start or end change the answer at once; the timer catches everything else.
    connect(session, &BitTorrent::Session::torrentAdded, this, &MinimalTray::updateKeepAwake);
    connect(session, &BitTorrent::Session::torrentFinished, this, &MinimalTray::updateKeepAwake);
    connect(session, &BitTorrent::Session::torrentStopped, this, &MinimalTray::updateKeepAwake);
    connect(session, &BitTorrent::Session::torrentStarted, this, &MinimalTray::updateKeepAwake);
    m_keepAwakeTimer->start();
    updateKeepAwake();
}

MinimalTray::~MinimalTray() = default;

bool MinimalTray::isAvailable() const
{
    return m_app->desktopIntegration()->isActive();
}

void MinimalTray::notifyStillRunning()
{
#ifndef Q_OS_MACOS
    Preferences *pref = Preferences::instance();
    if (pref->closeToTrayNotified())
        return;

    m_app->desktopIntegration()->showNotification(tr("sTorrent is still running"), tr("Use Exit in the menu to close it."));
    pref->setCloseToTrayNotified(true);
#endif
}

void MinimalTray::cleanup()
{
    m_keepAwakeTimer->stop();
    // The PC may sleep again as soon as sTorrent is gone.
    m_powerManagement.reset();
    m_app->desktopIntegration()->menu()->setEnabled(false);
}

void MinimalTray::pauseAll()
{
    const QList<BitTorrent::Torrent *> torrents = BitTorrent::Session::instance()->torrents();
    for (BitTorrent::Torrent *torrent : torrents)
    {
        if (!torrent->isStopped())
            torrent->stop();
    }
}

void MinimalTray::resumeAll()
{
    const QList<BitTorrent::Torrent *> torrents = BitTorrent::Session::instance()->torrents();
    for (BitTorrent::Torrent *torrent : torrents)
    {
        if (torrent->isStopped())
            torrent->start();
    }
}

void MinimalTray::populateMenu()
{
    // The menu belongs to the tray icon. The application has put its own "Exit" into it; the minimal
    // interface replaces the whole content, like the classic window does.
    QMenu *menu = m_app->desktopIntegration()->menu();
    menu->clear();

    m_openAction = menu->addAction(tr("Open sTorrent"));
    m_miniViewAction = menu->addAction(tr("Mini view"));
    menu->addSeparator();
    m_pauseAllAction = menu->addAction(tr("Pause all"));
    m_resumeAllAction = menu->addAction(tr("Resume all"));
    menu->addSeparator();
    m_exitAction = menu->addAction(tr("Exit"));
    m_exitAction->setMenuRole(QAction::QuitRole);
    updateIcons();
    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, this, &MinimalTray::updateIcons);

    connect(m_openAction, &QAction::triggered, this, &MinimalTray::openRequested);
    connect(m_miniViewAction, &QAction::triggered, this, &MinimalTray::miniViewRequested);
    connect(m_pauseAllAction, &QAction::triggered, this, &MinimalTray::pauseAll);
    connect(m_resumeAllAction, &QAction::triggered, this, &MinimalTray::resumeAll);
    // "Exit" asks nothing.
    connect(m_exitAction, &QAction::triggered, this, [] { QCoreApplication::exit(); });
    connect(menu, &QMenu::aboutToShow, this, &MinimalTray::updateMenu);
}

void MinimalTray::updateIcons()
{
    // The icons are pictures in one colour, so they are made again when the theme changes.
    const QColor color = MinimalTheme::color(MinimalTheme::Foreground);
    m_openAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Maximize, color));
    m_miniViewAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::MiniView, color));
    m_pauseAllAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Pause, color));
    m_resumeAllAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Play, color));
    m_exitAction->setIcon(MinimalTheme::icon(MinimalTheme::Icon::Exit, color));
}

void MinimalTray::updateMenu()
{
    const QList<BitTorrent::Torrent *> torrents = BitTorrent::Session::instance()->torrents();
    const auto stoppedCount = std::ranges::count_if(torrents, [](const BitTorrent::Torrent *torrent) { return torrent->isStopped(); });
    m_pauseAllAction->setEnabled(stoppedCount < torrents.size());
    m_resumeAllAction->setEnabled(stoppedCount > 0);
}

void MinimalTray::updateToolTip()
{
    const BitTorrent::SessionStatus &status = BitTorrent::Session::instance()->status();
    m_app->desktopIntegration()->setToolTip(u"sTorrent\n"_s
            + MinimalUtils::speedLine(status.payloadDownloadRate, status.payloadUploadRate));
}

void MinimalTray::updateKeepAwake()
{
    if (!m_powerManagement)
        return;

    const Preferences *pref = Preferences::instance();
    const bool whenDownloading = pref->preventFromSuspendWhenDownloading();
    const bool whenSeeding = pref->preventFromSuspendWhenSeeding();

    // The same rules as in the classic window.
    const QList<BitTorrent::Torrent *> torrents = BitTorrent::Session::instance()->torrents();
    const bool keepAwake = std::ranges::any_of(torrents, [whenDownloading, whenSeeding](const BitTorrent::Torrent *torrent)
    {
        if (whenDownloading && !torrent->isFinished() && !torrent->isStopped() && !torrent->isErrored() && torrent->hasMetadata())
            return true;
        if (whenSeeding && torrent->isFinished() && !torrent->isStopped())
            return true;
        return torrent->isMoving();
    });
    m_powerManagement->setActivityState(keepAwake ? PowerManagement::ActivityState::Busy : PowerManagement::ActivityState::Idle);
}
