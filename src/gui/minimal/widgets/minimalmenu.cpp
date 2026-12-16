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

#include "minimalmenu.h"

#include <algorithm>
#include <cmath>

#include <QActionGroup>
#include <QKeySequence>
#include <QPainter>
#include <QPen>
#include <QWidgetAction>

#include "base/global.h"
#include "themedlabel.h"

namespace
{
    const char PROPERTY_ICON[] = "minimalIcon";
    const char PROPERTY_DESTRUCTIVE[] = "minimalDestructive";
    const char PROPERTY_TRAILING_CHECK[] = "minimalTrailingCheck";

    const int PANEL_RADIUS = 12;
    const int ITEM_RADIUS = 8;
    const int ICON_SIZE = 16;
    const int ICON_LEFT = 12;
    const int TEXT_LEFT = 38;  // the same value as in the style sheet of the theme
    const int TEXT_RIGHT = 14;
    // room for the check at the right end of a choice
    const int CHECK_ROOM = 30;
}

MinimalMenu::MinimalMenu(QWidget *parent)
    : QMenu(parent)
{
    setFont(MinimalTheme::font(MinimalTheme::FontRole::Body));  // see MinimalWindow
    // The panel has round corners, so the window behind it must be transparent.
    setWindowFlag(Qt::FramelessWindowHint);
    setWindowFlag(Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    MinimalTheme::follow(this);
}

QAction *MinimalMenu::addItem(const QString &text, const MinimalTheme::Icon icon, const QString &hint)
{
    QAction *action = addAction(text);
    setItemIcon(action, icon);
    if (!hint.isEmpty())
        setItemHint(action, hint);
    return action;
}

QAction *MinimalMenu::addDestructiveItem(const QString &text, const MinimalTheme::Icon icon)
{
    QAction *action = addItem(text, icon);
    setItemDestructive(action, true);
    return action;
}

void MinimalMenu::addLabel(const QString &text)
{
    auto *label = new ThemedLabel(text, MinimalTheme::FontRole::SmallMedium, MinimalTheme::MutedForeground, this);
    label->setContentsMargins(ICON_LEFT, 6, TEXT_RIGHT, 4);

    auto *action = new QWidgetAction(this);
    action->setDefaultWidget(label);
    action->setEnabled(false);
    addAction(action);
}

void MinimalMenu::addHeader(const QString &text, const bool richText)
{
    const int maxTextWidth = 290;
    const QMargins margins {ICON_LEFT, 6, TEXT_RIGHT, 6};

    auto *label = new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
    label->setContentsMargins(margins);
    label->setWordWrap(true);
    if (richText)
    {
        label->setTextFormat(Qt::RichText);
        // the name in <b> keeps the normal text colour
        QString html = text;
        html.replace(u"<b>"_s, u"<b style=\"color:%1\">"_s.arg(MinimalTheme::color(MinimalTheme::Foreground).name()));
        label->setText(html);
    }
    else
    {
        // A long path has no spaces. A zero-width space after each separator lets the line break there.
        QString breakable;
        breakable.reserve(text.size() + 16);
        for (const QChar c : text)
        {
            breakable.append(c);
            if ((c == u'/') || (c == u'\\'))
                breakable.append(QChar(0x200B));
        }
        label->setText(breakable);
    }

    const int textWidth = std::min(MinimalTheme::textWidth(label->font(), label->text()), maxTextWidth);
    const int width = textWidth + margins.left() + margins.right();
    label->setFixedWidth(width);
    label->setFixedHeight(label->heightForWidth(width));
    addWidget(label);
}

void MinimalMenu::addWidget(QWidget *widget)
{
    widget->setParent(this);
    auto *action = new QWidgetAction(this);
    action->setDefaultWidget(widget);
    action->setEnabled(false);
    addAction(action);
}

QActionGroup *MinimalMenu::addRadioGroup(const QString &label, const QList<std::pair<QVariant, QString>> &options, const QVariant &current)
{
    if (!label.isEmpty())
        addLabel(label);

    auto *group = new QActionGroup(this);
    group->setExclusive(true);
    for (const auto &[value, text] : options)
    {
        QAction *action = addAction(text);
        action->setCheckable(true);
        action->setData(value);
        action->setChecked(value == current);
        group->addAction(action);
    }
    return group;
}

QActionGroup *MinimalMenu::addChoiceGroup(const QList<Choice> &choices, const QVariant &current)
{
    // Wider items leave room for the check and for the semibold text.
    if (!property(PROPERTY_TRAILING_CHECK).toBool())
    {
        setProperty(PROPERTY_TRAILING_CHECK, true);
        setStyleSheet(u"QMenu::item { padding: 8px %1px 8px %2px; }"_s.arg((TEXT_RIGHT + CHECK_ROOM)).arg(TEXT_LEFT));
    }

    auto *group = new QActionGroup(this);
    group->setExclusive(true);
    for (const Choice &choice : choices)
    {
        QAction *action = addAction(choice.text);
        action->setCheckable(true);
        action->setData(choice.value);
        action->setChecked(choice.value == current);
        action->setProperty(PROPERTY_TRAILING_CHECK, true);
        setItemIcon(action, choice.icon);
        group->addAction(action);
    }
    return group;
}

void MinimalMenu::setItemIcon(QAction *action, const MinimalTheme::Icon icon)
{
    action->setProperty(PROPERTY_ICON, static_cast<int>(icon));
}

void MinimalMenu::setItemHint(QAction *action, const QString &hint)
{
    // QMenu reserves room for the text after the tab character, as it does for shortcuts.
    const QString label = action->text().section(u'\t', 0, 0);
    action->setText(hint.isEmpty() ? label : (label + u'\t' + hint));
}

void MinimalMenu::setItemDestructive(QAction *action, const bool destructive)
{
    action->setProperty(PROPERTY_DESTRUCTIVE, destructive);
}

void MinimalMenu::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(rect(), Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

    painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
    painter.setBrush(MinimalTheme::color(MinimalTheme::Background));
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), PANEL_RADIUS, PANEL_RADIUS);

    const QFont textFont = MinimalTheme::font(MinimalTheme::FontRole::Body);
    const QFont hintFont = MinimalTheme::font(MinimalTheme::FontRole::Small);

    const QList<QAction *> items = actions();
    for (QAction *action : items)
    {
        const QRectF item {actionGeometry(action)};
        if (!action->isVisible() || item.isEmpty() || qobject_cast<QWidgetAction *>(action))
            continue;

        if (action->isSeparator())
        {
            painter.fillRect(QRectF(item.left(), std::floor(item.center().y()), item.width(), 1), MinimalTheme::color(MinimalTheme::Border));
            continue;
        }

        const bool enabled = action->isEnabled();
        const bool destructive = action->property(PROPERTY_DESTRUCTIVE).toBool();
        const bool selected = enabled && (action == activeAction());
        painter.setOpacity(enabled ? 1 : 0.5);

        if (selected)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(MinimalTheme::color(destructive ? MinimalTheme::DestructiveSoft : MinimalTheme::Accent));
            painter.drawRoundedRect(item, ITEM_RADIUS, ITEM_RADIUS);
        }

        const QColor foreground = MinimalTheme::color(destructive ? MinimalTheme::DestructiveText : MinimalTheme::Foreground);
        const QRectF iconRect {(item.left() + ICON_LEFT), (item.center().y() - (ICON_SIZE / 2.0) + 0.5), qreal(ICON_SIZE), qreal(ICON_SIZE)};
        const auto icon = static_cast<MinimalTheme::Icon>(action->property(PROPERTY_ICON).toInt());
        const bool trailingCheck = action->property(PROPERTY_TRAILING_CHECK).toBool();
        if (trailingCheck)
        {
            MinimalTheme::paintIcon(&painter, icon, iconRect, foreground);
            if (action->isChecked())
            {
                const QRectF checkRect {(item.right() - TEXT_RIGHT - ICON_SIZE), iconRect.top(), qreal(ICON_SIZE), qreal(ICON_SIZE)};
                MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::Check, checkRect, MinimalTheme::color(MinimalTheme::Brand), 2);
            }
        }
        else if (action->isCheckable())
        {
            if (action->isChecked())
                MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::Check, iconRect, foreground);
        }
        else if (icon != MinimalTheme::Icon::None)
        {
            MinimalTheme::paintIcon(&painter, icon, iconRect, foreground);
        }

        const QString label = action->text().section(u'\t', 0, 0);
        QString hint = action->text().section(u'\t', 1);
        if (hint.isEmpty() && !action->shortcut().isEmpty() && action->isShortcutVisibleInContextMenu())
            hint = action->shortcut().toString(QKeySequence::NativeText);

        const QRectF textRect = item.adjusted(TEXT_LEFT, 0, -TEXT_RIGHT, 0);
        QFont labelFont = textFont;
        if (trailingCheck && action->isChecked())
            labelFont.setWeight(QFont::DemiBold);
        painter.setFont(labelFont);
        painter.setPen(foreground);
        painter.drawText(textRect, (Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine), label);

        if (action->menu())
        {
            // A sub-menu: the chevron points to the side.
            const QRectF chevron {(item.right() - TEXT_RIGHT - 12), (item.center().y() - 6), 12, 12};
            painter.save();
            painter.translate(chevron.center());
            painter.rotate(-90);
            MinimalTheme::paintIcon(&painter, MinimalTheme::Icon::ChevronDown, QRectF(-6, -6, 12, 12)
                    , MinimalTheme::color(MinimalTheme::MutedForeground));
            painter.restore();
        }
        else if (!hint.isEmpty())
        {
            painter.setFont(hintFont);
            painter.setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
            painter.drawText(textRect, (Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine), hint);
        }
    }
}
