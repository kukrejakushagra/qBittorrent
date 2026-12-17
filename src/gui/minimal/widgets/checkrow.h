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

class QCheckBox;

class InfoTip;
class ThemedLabel;

// A check box with a label and a muted second line. A click anywhere on the row toggles it.
// Help text that only explains the choice goes into an (i) next to the label instead.
class CheckRow final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(CheckRow)

public:
    explicit CheckRow(const QString &label, const QString &description = {}, QWidget *parent = nullptr);

    bool isChecked() const;
    void setChecked(bool checked);
    void setLabel(const QString &label);
    void setDescription(const QString &description);
    // Shows an (i) with this text next to the label. Empty removes it.
    void setHelp(const QString &text);
    // The real check box, for focus handling and tab order.
    QCheckBox *checkBox() const;

signals:
    void toggled(bool checked);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QCheckBox *m_checkBox = nullptr;
    ThemedLabel *m_label = nullptr;
    ThemedLabel *m_description = nullptr;
    InfoTip *m_help = nullptr;
};
