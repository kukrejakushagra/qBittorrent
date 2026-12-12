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

#include "minimalshutdowndialog.h"

#include <QTimer>

#include "gui/minimal/widgets/thinprogressbar.h"

MinimalShutdownDialog::MinimalShutdownDialog(const ShutdownDialogAction action, QWidget *parent)
    : MinimalDialog(tr("All downloads finished"), parent)
    , m_action {action}
    , m_timer {new QTimer(this)}
    , m_progressBar {new ThinProgressBar(this)}
{
    // The owner may be working in another program. The countdown must not hide behind it.
    setWindowFlag(Qt::WindowStaysOnTopHint);

    m_progressBar->setTone(ThinProgressBar::Tone::Warning);
    m_progressBar->setValue(100);
    addContent(m_progressBar);

    switch (m_action)
    {
    case ShutdownDialogAction::Exit:
        setCancelText(tr("Keep sTorrent open"));
        setConfirmText(tr("Exit now"));
        break;
    case ShutdownDialogAction::Suspend:
        setCancelText(tr("Cancel sleep"));
        setConfirmText(tr("Sleep now"));
        break;
    case ShutdownDialogAction::Hibernate:
        setCancelText(tr("Cancel hibernation"));
        setConfirmText(tr("Hibernate now"));
        break;
    case ShutdownDialogAction::Shutdown:
        setCancelText(tr("Cancel shutdown"));
        setConfirmText(tr("Shut down now"));
        break;
    case ShutdownDialogAction::Reboot:
        setCancelText(tr("Cancel restart"));
        setConfirmText(tr("Restart now"));
        break;
    }
    // Enter must never shut the PC down by accident.
    setDefaultFocus(Button::Cancel);
    updateText();

    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &MinimalShutdownDialog::tick);
}

bool MinimalShutdownDialog::askForConfirmation(QWidget *parent, const ShutdownDialogAction action)
{
    MinimalShutdownDialog dialog {action, parent};
    return (dialog.exec() == QDialog::Accepted);
}

void MinimalShutdownDialog::showEvent(QShowEvent *event)
{
    MinimalDialog::showEvent(event);
    m_timer->start();
}

void MinimalShutdownDialog::tick()
{
    --m_secondsLeft;
    if (m_secondsLeft <= 0)
    {
        m_timer->stop();
        accept();
        return;
    }

    updateText();
}

void MinimalShutdownDialog::updateText()
{
    QString text;
    switch (m_action)
    {
    case ShutdownDialogAction::Exit:
        text = tr("sTorrent closes in %1 s, as set in Settings.");
        break;
    case ShutdownDialogAction::Suspend:
        text = tr("The PC goes to sleep in %1 s, as set in Settings.");
        break;
    case ShutdownDialogAction::Hibernate:
        text = tr("The PC hibernates in %1 s, as set in Settings.");
        break;
    case ShutdownDialogAction::Shutdown:
        text = tr("The PC shuts down in %1 s, as set in Settings.");
        break;
    case ShutdownDialogAction::Reboot:
        text = tr("The PC restarts in %1 s, as set in Settings.");
        break;
    }
    setDescription(text.arg(m_secondsLeft));
    m_progressBar->setValue((m_secondsLeft * 100.0) / COUNTDOWN_SECONDS);
}
