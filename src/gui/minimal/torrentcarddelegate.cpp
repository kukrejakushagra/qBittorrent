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

#include "torrentcarddelegate.h"

#include <QPainter>

#include "minimalfiltermodel.h"
#include "minimalutils.h"
#include "widgets/thinprogressbar.h"

namespace
{
    // The values come from the prototype: padding 12 8 12 16, gaps of 8, round buttons of 40.
    const int LINE = 1;
    const int PADDING_TOP = 12;
    const int PADDING_BOTTOM = 12;
    const int PADDING_LEFT = 16;
    const int PADDING_RIGHT = 8;
    const int GAP = 8;
    const int CHECK_BOX = 16;
    const int TEXT_INDENT = 6;
    const int NAME_HEIGHT = 20;
    const int SMALL_HEIGHT = 16;
    const int TEXT_GAP = 2;
    const int BAR_GAP = 8;
    const int BAR_HEIGHT = 6;
    const int BUTTON = 40;

    ProgressTone toKitTone(const MinimalUtils::ProgressTone tone)
    {
        switch (tone)
        {
        case MinimalUtils::ProgressTone::Success:
            return ProgressTone::Success;
        case MinimalUtils::ProgressTone::Warning:
            return ProgressTone::Warning;
        case MinimalUtils::ProgressTone::Danger:
            return ProgressTone::Danger;
        case MinimalUtils::ProgressTone::Muted:
            return ProgressTone::Muted;
        case MinimalUtils::ProgressTone::Brand:
        default:
            return ProgressTone::Brand;
        }
    }
}

void TorrentRowPainting::paintCheckBox(QPainter *painter, const QRectF &rect, const bool checked, const bool hovered)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const QRectF box = rect.adjusted(0.5, 0.5, -0.5, -0.5);
    painter->setPen(QPen(MinimalTheme::color(MinimalTheme::Primary), 1));
    if (checked)
        painter->setBrush(MinimalTheme::color(MinimalTheme::Primary));
    else
        painter->setBrush(MinimalTheme::color(hovered ? MinimalTheme::Accent : MinimalTheme::Background));
    painter->drawRoundedRect(box, 4, 4);

    if (checked)
    {
        MinimalTheme::paintIcon(painter, MinimalTheme::Icon::Check, rect.adjusted(2, 2, -2, -2)
                , MinimalTheme::color(MinimalTheme::PrimaryForeground), 2);
    }

    painter->restore();
}

void TorrentRowPainting::paintRoundButton(QPainter *painter, const QRectF &circle, const MinimalTheme::Icon icon
        , const bool hovered, const bool pressed)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    if (hovered || pressed)
    {
        painter->setPen(Qt::NoPen);
        painter->setBrush(pressed ? MinimalTheme::mix(MinimalTheme::Secondary, MinimalTheme::Foreground, 0.12)
                : MinimalTheme::mix(MinimalTheme::Secondary, MinimalTheme::Foreground, 0.06));
        painter->drawEllipse(circle);
    }

    const qreal iconSize = 18;
    const QRectF iconRect {(circle.center().x() - (iconSize / 2)), (circle.center().y() - (iconSize / 2)), iconSize, iconSize};
    MinimalTheme::paintIcon(painter, icon, iconRect, MinimalTheme::color(MinimalTheme::Foreground));

    painter->restore();
}

TorrentCardDelegate::TorrentCardDelegate(const Interaction *interaction, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_interaction {interaction}
{
    Q_ASSERT(interaction);
}

int TorrentCardDelegate::rowHeight(const bool hasNote)
{
    const int textHeight = NAME_HEIGHT + TEXT_GAP + SMALL_HEIGHT + (hasNote ? (TEXT_GAP + SMALL_HEIGHT) : 0);
    return LINE + PADDING_TOP + textHeight + BAR_GAP + BAR_HEIGHT + PADDING_BOTTOM;
}

TorrentCardDelegate::Layout TorrentCardDelegate::layout(const QRect &row, const bool hasNote)
{
    Layout result;

    const int top = row.top() + LINE;
    const int contentHeight = row.height() - LINE;
    const int middle = top + (contentHeight / 2);

    result.checkBox = QRect((row.left() + PADDING_LEFT), (middle - (CHECK_BOX / 2)), CHECK_BOX, CHECK_BOX);

    int right = row.right() + 1 - PADDING_RIGHT;
    result.more = QRect((right - BUTTON), (middle - (BUTTON / 2)), BUTTON, BUTTON);
    right -= BUTTON + GAP;
    result.folder = QRect((right - BUTTON), (middle - (BUTTON / 2)), BUTTON, BUTTON);
    right -= BUTTON + GAP;
    result.toggle = QRect((right - BUTTON), (middle - (BUTTON / 2)), BUTTON, BUTTON);
    right -= BUTTON + GAP;

    const int textLeft = result.checkBox.right() + 1 + GAP + TEXT_INDENT;
    const int textWidth = std::max(0, (right - textLeft));
    int y = top + PADDING_TOP;
    result.name = QRect(textLeft, y, textWidth, NAME_HEIGHT);
    y += NAME_HEIGHT + TEXT_GAP;
    result.status = QRect(textLeft, y, textWidth, SMALL_HEIGHT);
    y += SMALL_HEIGHT;
    if (hasNote)
    {
        y += TEXT_GAP;
        result.note = QRect(textLeft, y, textWidth, SMALL_HEIGHT);
        y += SMALL_HEIGHT;
    }
    y += BAR_GAP;
    result.progress = QRect(textLeft, y, textWidth, BAR_HEIGHT);

    return result;
}

TorrentCardDelegate::Part TorrentCardDelegate::partAt(const Layout &layout, const QRect &row, const QPoint &pos)
{
    if (!row.contains(pos))
        return Part::None;

    // The check box is small, so the area around it counts too.
    if (pos.x() < (layout.checkBox.right() + 1 + GAP))
        return Part::CheckBox;
    if (layout.toggle.contains(pos))
        return Part::Toggle;
    if (layout.folder.contains(pos))
        return Part::Folder;
    if (layout.more.contains(pos))
        return Part::More;
    if (pos.x() <= layout.name.right())
        return Part::Text;
    return Part::None;
}

void TorrentCardDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const auto *model = qobject_cast<const MinimalFilterModel *>(index.model());
    if (!model)
        return;

    const MinimalUtils::TorrentSummary summary = model->summary(index);
    const QString note = model->fileNote(index);
    const QRect row = option.rect;
    const Layout parts = layout(row, !note.isEmpty());

    const bool isOpen = (model->torrent(index) == model->openTorrent());
    const bool isHovered = (m_interaction->hovered == index);
    const bool isPressed = (m_interaction->pressed == index);
    const Part hoveredPart = isHovered ? m_interaction->hoveredPart : Part::None;
    const Part pressedPart = isPressed ? m_interaction->pressedPart : Part::None;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    if (isOpen)
        painter->fillRect(row, MinimalTheme::color(MinimalTheme::Accent));
    if (index.row() > 0)
        painter->fillRect(QRect(row.left(), row.top(), row.width(), LINE), MinimalTheme::color(MinimalTheme::Border));

    TorrentRowPainting::paintCheckBox(painter, parts.checkBox, model->isPicked(index), (hoveredPart == Part::CheckBox));

    // name
    QFont nameFont = MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
    if (hoveredPart == Part::Text)
        nameFont.setUnderline(true);
    painter->setFont(nameFont);
    painter->setPen(MinimalTheme::color(MinimalTheme::Foreground));
    const QString name = QFontMetrics(nameFont).elidedText(summary.name, Qt::ElideRight, parts.name.width());
    painter->drawText(parts.name, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine), name);

    // status line
    const QFont smallFont = MinimalTheme::font(MinimalTheme::FontRole::Small, true);
    const QFontMetrics smallMetrics {smallFont};
    painter->setFont(smallFont);
    painter->setPen(MinimalTheme::color((summary.state == MinimalUtils::SimpleState::Error)
            ? MinimalTheme::DestructiveText : MinimalTheme::MutedForeground));
    MinimalTheme::paintSpeedText(painter, QRectF(parts.status), (Qt::AlignLeft | Qt::AlignVCenter)
            , smallMetrics.elidedText(model->statusLine(index), Qt::ElideRight, parts.status.width()));

    if (!note.isEmpty())
    {
        painter->setPen(MinimalTheme::color(MinimalTheme::Brand));
        painter->drawText(parts.note, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine)
                , smallMetrics.elidedText(note, Qt::ElideMiddle, parts.note.width()));
    }

    // progress bar
    const ProgressTone tone = toKitTone(MinimalUtils::progressTone(summary.state));
    if (summary.state == MinimalUtils::SimpleState::FetchingMetadata)
    {
        paintBusyProgressBar(painter, parts.progress, m_interaction->busyPhase, tone);
        m_interaction->busySeen = true;
    }
    else
    {
        paintThinProgressBar(painter, parts.progress, (summary.progress * 100), tone);
    }

    // buttons
    const bool isRunning = MinimalUtils::isRunning(summary.state);
    TorrentRowPainting::paintRoundButton(painter, parts.toggle, (isRunning ? MinimalTheme::Icon::Pause : MinimalTheme::Icon::Play)
            , (hoveredPart == Part::Toggle), (pressedPart == Part::Toggle));
    TorrentRowPainting::paintRoundButton(painter, parts.folder, MinimalTheme::Icon::Folder
            , (hoveredPart == Part::Folder), (pressedPart == Part::Folder));
    TorrentRowPainting::paintRoundButton(painter, parts.more, MinimalTheme::Icon::More
            , (hoveredPart == Part::More), (pressedPart == Part::More));

    if (m_interaction->keyboardFocus && option.state.testFlag(QStyle::State_HasFocus))
        MinimalTheme::paintFocusRing(painter, QRectF(row).adjusted(3, (LINE + 2), -3, -2), 12);

    painter->restore();
}

QSize TorrentCardDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const auto *model = qobject_cast<const MinimalFilterModel *>(index.model());
    const bool hasNote = model && !model->fileNote(index).isEmpty();
    return {200, rowHeight(hasNote)};
}
