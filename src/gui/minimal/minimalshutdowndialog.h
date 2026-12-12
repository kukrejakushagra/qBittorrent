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

#include "base/types.h"
#include "gui/minimal/widgets/minimaldialog.h"

class QTimer;

class ThinProgressBar;

// "All downloads finished": the countdown before the PC shuts down or goes to sleep, or before sTorrent exits.
// It takes the place of ShutdownConfirmDialog in the minimal interface and keeps its 15 seconds.
class MinimalShutdownDialog final : public MinimalDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalShutdownDialog)

public:
    static const int COUNTDOWN_SECONDS = 15;

    explicit MinimalShutdownDialog(ShutdownDialogAction action, QWidget *parent = nullptr);

    // Shows the countdown and waits. True when the action should go ahead: the time ran out or the owner
    // pressed the "now" button. False when the owner cancelled.
    static bool askForConfirmation(QWidget *parent, ShutdownDialogAction action);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void tick();
    void updateText();

    ShutdownDialogAction m_action;
    int m_secondsLeft = COUNTDOWN_SECONDS;
    QTimer *m_timer = nullptr;
    ThinProgressBar *m_progressBar = nullptr;
};
