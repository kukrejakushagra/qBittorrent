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

#include <QWidget>

#include "gui/minimal/minimaltheme.h"

class MinimalIconWidget;
class PillButton;
class ThemedLabel;

// What a list shows when it has nothing to show: an icon, a title, a text and one or two buttons, all centred.
class EmptyState final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(EmptyState)

public:
    explicit EmptyState(QWidget *parent = nullptr);
    EmptyState(MinimalTheme::Icon icon, const QString &title, const QString &text, QWidget *parent = nullptr);

    void setIcon(MinimalTheme::Icon icon);
    void setTitle(const QString &title);
    void setText(const QString &text);
    // An empty text removes the button.
    void setPrimaryAction(const QString &text, MinimalTheme::Icon icon = MinimalTheme::Icon::None);
    void setSecondaryAction(const QString &text, MinimalTheme::Icon icon = MinimalTheme::Icon::None);

signals:
    void primaryActionTriggered();
    void secondaryActionTriggered();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    MinimalIconWidget *m_icon = nullptr;
    ThemedLabel *m_title = nullptr;
    ThemedLabel *m_text = nullptr;
    PillButton *m_primaryButton = nullptr;
    PillButton *m_secondaryButton = nullptr;
};
