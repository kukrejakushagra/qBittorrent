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
#include <QString>
#include <QWidget>

class QGridLayout;

// A list of "term: value" lines. The terms have a fixed width and the values wrap,
// also inside long words such as paths and hashes. A value with a speed arrow
// ("↓1.6 MB/s") shows the arrow as an icon, like MinimalTheme::paintSpeedText().
// With two columns, the first line has the whole width and the others go two by two;
// the terms are then as wide as their text, and each value stays on one line, shortened
// in the middle when it is too long (the full value is the tooltip).
class KeyValueList final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(KeyValueList)

public:
    explicit KeyValueList(QWidget *parent = nullptr);

    // Replaces all lines. Each pair is (term, value).
    void setItems(const QList<std::pair<QString, QString>> &items);
    // The width of the term column in pixels. The default is 120.
    void setTermWidth(int width);
    // 1 (the default) or 2.
    void setColumnCount(int count);

private:
    QGridLayout *m_layout = nullptr;
    QList<std::pair<QString, QString>> m_items;
    int m_termWidth = 120;
    int m_columnCount = 1;
};
