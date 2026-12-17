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

#include <QDialog>

class QVBoxLayout;

class PillButton;
class ThemedLabel;

// The base of every dialog of the minimal interface: a title, an optional description, a content area
// and a footer with a Cancel and a Confirm button. Esc cancels. Enter confirms when the Confirm button is enabled.
// The Confirm button calls accept(); override accept() to check the input first.
// Call adjustSize() after the content has changed its height while the dialog is open.
class MinimalDialog : public QDialog
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalDialog)

public:
    enum class Size
    {
        Normal,  // 420 px wide
        Large,  // 520 px wide
        Wide  // 600 px wide, for rows with a label and a wide control side by side
    };

    enum class ConfirmStyle
    {
        Primary,
        Destructive
    };

    enum class Button
    {
        None,
        Confirm,
        Cancel
    };

    explicit MinimalDialog(const QString &title, QWidget *parent = nullptr);

    void setTitle(const QString &title);
    // The muted text under the title. An empty text hides it.
    void setDescription(const QString &description);
    // Adds a widget to the content area. The dialog takes ownership.
    void addContent(QWidget *widget);
    // The layout of the content area, for more control.
    QVBoxLayout *contentLayout() const;

    void setConfirmText(const QString &text);
    void setConfirmEnabled(bool enabled);
    void setConfirmStyle(ConfirmStyle style);
    void setCancelText(const QString &text);
    // The button that has the keyboard focus when the dialog opens. With None the first input field gets it.
    void setDefaultFocus(Button button);
    void setDialogSize(Size size);

    PillButton *confirmButton() const;
    PillButton *cancelButton() const;

    QSize sizeHint() const override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    int dialogWidth() const;

    Size m_size = Size::Normal;
    Button m_defaultFocus = Button::None;
    ThemedLabel *m_title = nullptr;
    ThemedLabel *m_description = nullptr;
    QVBoxLayout *m_contentLayout = nullptr;
    PillButton *m_confirmButton = nullptr;
    PillButton *m_cancelButton = nullptr;
};
