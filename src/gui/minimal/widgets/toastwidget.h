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

#include <functional>

#include <QWidget>

class QAbstractButton;
class QTimer;

class ThemedLabel;

// The short message at the bottom centre of a window. Create one per window, with the window
// (or its central widget) as parent. It hides itself after about 2.6 seconds, or 6 seconds when it has an action.
class ToastWidget final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ToastWidget)

public:
    explicit ToastWidget(QWidget *parent);

    // Shows the message. A message that is still visible is replaced.
    void showMessage(const QString &title, const QString &text = {});
    // Shows the message with a button at its end, for example "Undo". A click on it calls `action` and hides the message.
    void showMessage(const QString &title, const QString &actionText, const std::function<void ()> &action);

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void present(const QString &title, const QString &text, const QString &actionText, const std::function<void ()> &action);
    void reposition();

    ThemedLabel *m_title = nullptr;
    ThemedLabel *m_text = nullptr;
    QAbstractButton *m_actionButton = nullptr;
    QTimer *m_timer = nullptr;
    std::function<void ()> m_action;
};
