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

#include <QObject>

class QAction;
class QTimer;

class IGUIApplication;
class PowerManagement;

// Everything the minimal interface does outside its windows:
// the tray menu ("Open sTorrent", "Mini view", "Pause all", "Resume all", "Exit"),
// the one-time "still running" tray message, and keeping the PC awake while downloading.
class MinimalTray final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalTray)

public:
    explicit MinimalTray(IGUIApplication *app, QObject *parent = nullptr);
    ~MinimalTray() override;

    // True when a tray icon exists, so the window may hide instead of exit.
    bool isAvailable() const;
    // Shows "sTorrent is still running. Use Exit in the menu to close it." the first time only.
    void notifyStillRunning();
    // Stops timers. Called once before the application exits.
    void cleanup();

    // Pauses or resumes every torrent. The tray menu uses them; the window may use them too.
    static void pauseAll();
    static void resumeAll();

signals:
    void openRequested();
    void miniViewRequested();

private:
    void populateMenu();
    void updateMenu();
    void updateIcons();
    void updateToolTip();
    void updateKeepAwake();

    IGUIApplication *m_app = nullptr;
    QAction *m_openAction = nullptr;
    QAction *m_miniViewAction = nullptr;
    QAction *m_pauseAllAction = nullptr;
    QAction *m_resumeAllAction = nullptr;
    QAction *m_exitAction = nullptr;
    QTimer *m_keepAwakeTimer = nullptr;
    std::unique_ptr<PowerManagement> m_powerManagement;
};
