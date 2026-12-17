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

#include "minimaladdtrackersdialog.h"

#include <QPlainTextEdit>
#include <QSet>
#include <QStyle>
#include <QVBoxLayout>

#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/bittorrent/trackerentry.h"
#include "base/global.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/minimalutils.h"
#include "gui/minimal/widgets/checkrow.h"
#include "gui/minimal/widgets/themedlabel.h"

namespace
{
    const int VISIBLE_LINES = 4;

    QList<BitTorrent::TrackerEntry> toEntries(const QStringList &addresses)
    {
        QList<BitTorrent::TrackerEntry> entries;
        entries.reserve(addresses.size());
        for (const QString &address : addresses)
            entries.append({.url = address, .tier = 0});
        return entries;
    }
}

MinimalAddTrackersDialog::MinimalAddTrackersDialog(const QList<BitTorrent::Torrent *> &torrents, const bool toAllTorrents, QWidget *parent)
    : MinimalDialog(tr("Add trackers"), parent)
    , m_addressEdit {new QPlainTextEdit(this)}
    , m_hintLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_allTorrentsRow {new CheckRow(tr("Add to every torrent"), {}, this)}
{
    m_allTorrentsRow->setHelp(tr("Also added to each torrent you add later."));
    setAttribute(Qt::WA_DeleteOnClose);
    setDialogSize(Size::Large);

    m_ids.reserve(torrents.size());
    for (const BitTorrent::Torrent *torrent : torrents)
        m_ids.append(torrent->id());
    if (!torrents.isEmpty())
        m_firstName = torrents.first()->name();

    auto *fieldLabel = new ThemedLabel(tr("Tracker addresses"), MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, this);
    fieldLabel->setBuddy(m_addressEdit);

    m_addressEdit->setAccessibleName(tr("Tracker addresses"));
    m_addressEdit->setPlaceholderText(u"udp://tracker.example.org:6969/announce"_s);
    m_addressEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_addressEdit->setTabChangesFocus(true);
    m_addressEdit->setFont(MinimalTheme::font(MinimalTheme::FontRole::Body));
    m_addressEdit->setFixedHeight((QFontMetrics(m_addressEdit->font()).lineSpacing() * VISIBLE_LINES) + 26);

    m_hintLabel->setWordWrap(true);

    auto *fieldLayout = new QVBoxLayout;
    fieldLayout->setContentsMargins(0, 0, 0, 0);
    fieldLayout->setSpacing(6);
    fieldLayout->addWidget(fieldLabel);
    fieldLayout->addWidget(m_addressEdit);
    fieldLayout->addWidget(m_hintLabel);
    contentLayout()->addLayout(fieldLayout);

    m_allTorrentsRow->setChecked(toAllTorrents || m_ids.isEmpty());
    // Without a torrent there is nothing else the trackers could be added to.
    m_allTorrentsRow->setEnabled(!m_ids.isEmpty());
    addContent(m_allTorrentsRow);

    updateTexts();

    connect(m_addressEdit, &QPlainTextEdit::textChanged, this, &MinimalAddTrackersDialog::updateTexts);
    connect(m_allTorrentsRow, &CheckRow::toggled, this, &MinimalAddTrackersDialog::updateTexts);
}

void MinimalAddTrackersDialog::accept()
{
    const QStringList newAddresses = addresses();
    if (newAddresses.isEmpty())
        return;

    BitTorrent::Session *session = BitTorrent::Session::instance();
    if (!session)
        return;

    const bool toAllTorrents = m_allTorrentsRow->isChecked();
    const QList<BitTorrent::TrackerEntry> entries = toEntries(newAddresses);
    QString targetName;

    if (toAllTorrents)
    {
        const QList<BitTorrent::Torrent *> torrents = session->torrents();
        for (BitTorrent::Torrent *torrent : torrents)
        {
            // Private torrents must only use their own trackers.
            if (!torrent->isPrivate())
                torrent->addTrackers(entries);
        }

        // Torrents that are added later get the same trackers.
        QStringList stored = session->additionalTrackers().split(u'\n', Qt::SkipEmptyParts);
        for (QString &line : stored)
            line = line.trimmed();
        for (const QString &address : newAddresses)
        {
            if (!stored.contains(address))
                stored.append(address);
        }
        session->setAdditionalTrackers(stored.join(u'\n'));
        session->setAddTrackersEnabled(true);
    }
    else
    {
        int targets = 0;
        for (const BitTorrent::TorrentID &id : asConst(m_ids))
        {
            if (BitTorrent::Torrent *torrent = session->getTorrent(id))
            {
                torrent->addTrackers(entries);
                if (targets == 0)
                    targetName = torrent->name();
                ++targets;
            }
        }
        if (targets != 1)
            targetName.clear();
    }

    emit trackersAdded(newAddresses.size(), toAllTorrents, targetName);
    MinimalDialog::accept();
}

QStringList MinimalAddTrackersDialog::addresses() const
{
    const MinimalUtils::TrackerLines parsed = MinimalUtils::parseTrackerLines(m_addressEdit->toPlainText());
    if (!parsed.isValid())
        return {};

    // The same address on two lines is added once.
    QStringList result;
    for (const QString &line : parsed.lines)
    {
        if (!result.contains(line))
            result.append(line);
    }
    return result;
}

void MinimalAddTrackersDialog::updateTexts()
{
    const bool toAllTorrents = m_allTorrentsRow->isChecked();
    if (toAllTorrents)
        setDescription(tr("Trackers help find more peers. These are added to every torrent."));
    else if (m_ids.size() == 1)
        setDescription(tr("Trackers help find more peers. These are added to %1.").arg(m_firstName));
    else
        setDescription(tr("Trackers help find more peers. These are added to the %1 selected torrents.").arg(m_ids.size()));

    const MinimalUtils::TrackerLines parsed = MinimalUtils::parseTrackerLines(m_addressEdit->toPlainText());
    const bool hasError = (parsed.firstInvalidLine > 0);
    m_hintLabel->setText(hasError ? MinimalUtils::trackerErrorText(parsed.firstInvalidLine)
            : tr("One address per line. They start with udp://, http://, https:// or wss://."));
    m_hintLabel->setColorToken(hasError ? MinimalTheme::DestructiveText : MinimalTheme::MutedForeground);

    if (m_addressEdit->property("minimalError").toBool() != hasError)
    {
        m_addressEdit->setProperty("minimalError", hasError);
        m_addressEdit->style()->unpolish(m_addressEdit);
        m_addressEdit->style()->polish(m_addressEdit);
    }

    // The button says how many addresses there are, also while one of them still needs a correction.
    const int count = static_cast<int>(hasError ? QSet<QString>(parsed.lines.cbegin(), parsed.lines.cend()).size() : addresses().size());
    setConfirmText(MinimalUtils::trackerConfirmText(count));
    setConfirmEnabled(!hasError && (count > 0));

    if (isVisible())
        adjustSize();
}
