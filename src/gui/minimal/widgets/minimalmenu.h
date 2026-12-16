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

#include <utility>

#include <QList>
#include <QMenu>
#include <QVariant>

#include "gui/minimal/minimaltheme.h"

class QActionGroup;

// A context or drop-down menu in the minimal look: round corners, line icons, a red item for
// destructive actions, muted hints on the right, headings and radio groups.
// The usual QMenu functions (addAction, addSeparator, exec, popup) work too.
class MinimalMenu final : public QMenu
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalMenu)

public:
    explicit MinimalMenu(QWidget *parent = nullptr);

    // `hint` is a short muted text on the right, for example a shortcut or a size.
    QAction *addItem(const QString &text, MinimalTheme::Icon icon = MinimalTheme::Icon::None, const QString &hint = {});
    // An item for an action that removes or deletes something. It is red.
    QAction *addDestructiveItem(const QString &text, MinimalTheme::Icon icon = MinimalTheme::Icon::None);
    // A muted heading above a group of items.
    void addLabel(const QString &text);
    // A muted text at the top of the menu, for example the full path of a file. It wraps at about 290 px;
    // a path breaks after each folder. With richText, <b> shows a name in the normal text colour.
    void addHeader(const QString &text, bool richText = false);
    // Any widget as a line of the menu, for example a small graph. The menu owns it.
    void addWidget(QWidget *widget);
    // A heading and one item per (value, text) pair, of which exactly one is checked.
    // Connect to QActionGroup::triggered and read QAction::data() to get the value.
    QActionGroup *addRadioGroup(const QString &label, const QList<std::pair<QVariant, QString>> &options, const QVariant &current);

    struct Choice
    {
        QVariant value;
        QString text;
        MinimalTheme::Icon icon = MinimalTheme::Icon::None;
    };
    // Items with icons, of which exactly one is checked: it has semibold text and a check at the right end.
    // Connect to QActionGroup::triggered and read QAction::data() to get the value.
    QActionGroup *addChoiceGroup(const QList<Choice> &choices, const QVariant &current);

    // The same settings for actions that were created elsewhere.
    static void setItemIcon(QAction *action, MinimalTheme::Icon icon);
    static void setItemHint(QAction *action, const QString &hint);
    static void setItemDestructive(QAction *action, bool destructive);

protected:
    void paintEvent(QPaintEvent *event) override;
};
