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

#include "base/path.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/widgets/minimaldialog.h"

class QSpinBox;

class ElidedLabel;
class SegmentedControl;
class SwitchButton;
class ThemedLabel;

// The settings of the minimal interface, and a row that opens About. Each setting has its label on the left
// and its control on the right; help that only explains a setting is in an (i) next to the label.
// Nothing is stored until "Save settings" is pressed. Use open(); it deletes itself when closed.
class MinimalSettingsDialog final : public MinimalDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalSettingsDialog)

public:
    // What sTorrent does when all downloads have finished.
    enum class FinishAction
    {
        Nothing,
        Exit,
        Sleep,
        ShutDown
    };

    explicit MinimalSettingsDialog(QWidget *parent = nullptr);

    void accept() override;
    // Also takes back a theme that was only tried.
    void reject() override;

signals:
    void saved();
    // "About sTorrent" was clicked.
    void aboutRequested();

private:
    // The values the dialog shows. They are read once, when the dialog opens.
    struct Values
    {
        bool startWithSystem = false;
        bool keepAwake = false;
        bool closeToTray = true;
        bool showAddScreen = true;
        Path downloadFolder;
        int maxConnections = 500;
        int maxConnectionsPerTorrent = 100;
        FinishAction finishAction = FinishAction::Nothing;
        MinimalTheme::Scheme theme = MinimalTheme::Scheme::System;
    };

    static Values load();
    void store(const Values &values) const;

    void chooseDownloadFolder();
    void limitPerTorrentConnections(bool allTorrentsLimitChanged);
    void showDownloadFolder();

    Values m_initial;
    Path m_downloadFolder;
    SegmentedControl *m_themeControl = nullptr;
    SwitchButton *m_startSwitch = nullptr;
    SwitchButton *m_closeToTraySwitch = nullptr;
    SwitchButton *m_awakeSwitch = nullptr;
    SwitchButton *m_addScreenSwitch = nullptr;
    ElidedLabel *m_folderHint = nullptr;
    QSpinBox *m_connectionsSpin = nullptr;
    QSpinBox *m_perTorrentSpin = nullptr;
    ThemedLabel *m_perTorrentHint = nullptr;
    SegmentedControl *m_finishControl = nullptr;
};
