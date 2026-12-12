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

class QVBoxLayout;

class MinimalIconWidget;
class PillButton;
class ThemedLabel;

// A message about a problem or a state: an icon, a title, a text and up to two buttons.
class Banner final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(Banner)

public:
    enum class Tone
    {
        Info,
        Warning,
        Danger
    };

    enum class Variant
    {
        Strip,  // a full-width strip with square corners, under the header
        Soft  // a rounded box inside a pane
    };

    explicit Banner(Tone tone = Tone::Info, Variant variant = Variant::Strip, QWidget *parent = nullptr);

    void setTone(Tone tone);
    void setVariant(Variant variant);
    // Less padding and small text.
    void setCompact(bool compact);
    void setTitle(const QString &title);
    void setText(const QString &text);
    // An empty text removes the button.
    void setPrimaryAction(const QString &text);
    void setSecondaryAction(const QString &text);

signals:
    void primaryActionTriggered();
    void secondaryActionTriggered();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void applyLook();

    Tone m_tone;
    Variant m_variant;
    bool m_compact = false;
    QVBoxLayout *m_iconLayout = nullptr;
    MinimalIconWidget *m_icon = nullptr;
    ThemedLabel *m_title = nullptr;
    ThemedLabel *m_text = nullptr;
    PillButton *m_primaryButton = nullptr;
    PillButton *m_secondaryButton = nullptr;
};
