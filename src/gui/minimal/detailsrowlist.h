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

#include <QAbstractScrollArea>
#include <QList>
#include <QString>
#include <QStringList>

#include "widgets/badge.h"

// One row of the Peers or the Trackers tab.
struct DetailsRow
{
    QString title;  // fixed-width text: an address
    QString note;  // muted text under the title
    QStringList trailing;  // muted lines on the right, for example speeds
    QString badge;  // a status word on the right; empty for none
    Badge::Tone badgeTone = Badge::Tone::Secondary;
    QString toolTip;
};

// A list of rows with a line between them. It scrolls inside itself and never grows beyond its rows.
// The rows are painted, not built from widgets, so that updates every second stay cheap.
class DetailsRowList final : public QAbstractScrollArea
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsRowList)

public:
    explicit DetailsRowList(QWidget *parent = nullptr);

    void setRows(const QList<DetailsRow> &rows);
    int count() const;
    // The list asks for this height at most. It scrolls when its rows need more. The default is 320.
    void setPreferredMaximumHeight(int height);
    // The text of the action in the right-click menu that copies the title of a row.
    void setCopyActionText(const QString &text);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void copied(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    int trailingWidth(const DetailsRow &row) const;
    int rowHeight(const DetailsRow &row, int width) const;
    int rowAt(int y) const;
    void updateLayout();

    QList<DetailsRow> m_rows;
    QList<int> m_rowTops;  // one more entry than rows: the last one is the height of all rows
    int m_preferredMaximumHeight = 320;
    QString m_copyActionText;
    bool m_focusVisible = false;
};
