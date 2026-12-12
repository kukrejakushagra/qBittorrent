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

#include "minimalaboutdialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "base/global.h"
#include "base/utils/misc.h"
#include "base/version.h"
#include "minimaltheme.h"
#include "storrentversion.h"
#include "widgets/pillbutton.h"
#include "widgets/themedlabel.h"

namespace
{
    const QString SOURCE_CODE_URL = u"https://github.com/kukrejakushagra/qBittorrent"_s;
}

MinimalAboutDialog::MinimalAboutDialog(QWidget *parent)
    : MinimalDialog(tr("About sTorrent"), parent)
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto *logo = new QLabel(this);
    logo->setPixmap(QIcon(u":/icons/qbittorrent.svg"_s).pixmap(QSize(48, 48)));
    logo->setFixedSize(48, 48);

    auto *name = new ThemedLabel(tr("sTorrent %1").arg(QStringLiteral(STORRENT_VERSION))
        , MinimalTheme::FontRole::Title, MinimalTheme::Foreground, this);
    auto *summary = new ThemedLabel(tr("A minimal interface for qBittorrent.")
        , MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);

    auto *nameLayout = new QVBoxLayout;
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(2);
    nameLayout->addWidget(name);
    nameLayout->addWidget(summary);

    auto *header = new QWidget(this);
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(14);
    headerLayout->addWidget(logo);
    headerLayout->addLayout(nameLayout, 1);
    addContent(header);

    auto *base = new ThemedLabel(tr("Based on qBittorrent %1 and libtorrent %2.")
        .arg(QStringLiteral(QBT_VERSION_2), Utils::Misc::libtorrentVersionString())
        , MinimalTheme::FontRole::Body, MinimalTheme::Foreground, this);
    base->setWordWrap(true);
    addContent(base);

    auto *licence = new ThemedLabel(tr("Licence: GNU General Public License, version 2 or later.")
        , MinimalTheme::FontRole::Body, MinimalTheme::Foreground, this);
    licence->setWordWrap(true);
    addContent(licence);

    auto *source = new ThemedLabel(tr("Source code: %1")
        .arg(u"<a href=\"%1\">%1</a>"_s.arg(SOURCE_CODE_URL))
        , MinimalTheme::FontRole::Body, MinimalTheme::Foreground, this);
    source->setTextFormat(Qt::RichText);
    source->setOpenExternalLinks(true);
    source->setTextInteractionFlags(Qt::TextBrowserInteraction);
    source->setWordWrap(true);
    addContent(source);

    auto *note = new ThemedLabel(tr("sTorrent is not made or endorsed by the qBittorrent project.")
        , MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
    note->setWordWrap(true);
    addContent(note);

    cancelButton()->hide();
    setConfirmText(tr("Close"));
    setDefaultFocus(Button::Confirm);
}
