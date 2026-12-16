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

#include "speeddial.h"

#include <algorithm>
#include <iterator>

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "base/global.h"
#include "floatingactionbutton.h"
#include "pillbutton.h"

namespace
{
    const int GAP_ABOVE_BUTTON = 16;
    const int GAP_BETWEEN_ACTIONS = 12;
    const qreal VEIL_OPACITY = 0.6;
}

SpeedDial::SpeedDial(FloatingActionButton *button, QWidget *parent)
    : QWidget(parent)
    , m_button {button}
{
    Q_ASSERT(button && parent);

    setFocusPolicy(Qt::NoFocus);
    hide();

    connect(m_button, &QAbstractButton::clicked, this, [this]()
    {
        if (isOpen())
            dismiss();
        else
            open(m_button->isFocusRingVisible());
    });

    parent->installEventFilter(this);
    m_button->installEventFilter(this);
    MinimalTheme::follow(this);
}

PillButton *SpeedDial::addAction(const QString &text, const MinimalTheme::Icon icon, const bool primary)
{
    auto *action = new PillButton(text, (primary ? PillButton::Variant::Brand : PillButton::Variant::Outline), this);
    action->setSize(primary ? PillButton::Size::Large : PillButton::Size::Medium);
    action->setLeadingIcon(icon);
    action->installEventFilter(this);
    // Connected first, so the actions are gone before the owner reacts to the click.
    connect(action, &QAbstractButton::clicked, this, &SpeedDial::dismiss);
    m_actions.append(action);
    arrange();
    return action;
}

bool SpeedDial::isOpen() const
{
    return isVisible();
}

void SpeedDial::open(const bool byKeyboard)
{
    if (m_actions.isEmpty())
        return;

    m_byKeyboard = byKeyboard;
    setGeometry(parentWidget()->rect());
    arrange();
    show();
    // Under the button, so that the button stays clickable and shows "×".
    stackUnder(m_button);
    m_button->setOpen(true);
    // The action next to the button, which is the main one, gets the focus.
    m_actions.constLast()->setFocus(byKeyboard ? Qt::TabFocusReason : Qt::OtherFocusReason);
}

void SpeedDial::dismiss()
{
    if (!isVisible())
        return;

    const bool hadFocus = isAncestorOf(focusWidget());
    hide();
    m_button->setOpen(false);
    if (hadFocus)
        m_button->setFocus(m_byKeyboard ? Qt::TabFocusReason : Qt::OtherFocusReason);
}

bool SpeedDial::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == parent()) || (watched == m_button))
    {
        if (isVisible() && ((event->type() == QEvent::Resize) || (event->type() == QEvent::Move)))
        {
            setGeometry(parentWidget()->rect());
            arrange();
        }
        if ((watched == m_button) && (event->type() == QEvent::Hide))
            dismiss();
        return QWidget::eventFilter(watched, event);
    }

    auto *action = qobject_cast<PillButton *>(watched);
    if (!action || !m_actions.contains(action))
        return QWidget::eventFilter(watched, event);

    if (event->type() == QEvent::ShortcutOverride)
    {
        // Esc belongs to the actions while they are shown, not to a shortcut of the window.
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if ((keyEvent->key() == Qt::Key_Escape) && (keyEvent->modifiers() == Qt::NoModifier))
            keyEvent->accept();
    }
    else if (event->type() == QEvent::KeyPress)
    {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        switch (keyEvent->key())
        {
        case Qt::Key_Escape:
            m_byKeyboard = true;
            dismiss();
            return true;
        case Qt::Key_Up:
        case Qt::Key_Left:
        case Qt::Key_Backtab:
            moveFocus(-1);
            return true;
        case Qt::Key_Down:
        case Qt::Key_Right:
            moveFocus(1);
            return true;
        case Qt::Key_Tab:
            moveFocus((keyEvent->modifiers() & Qt::ShiftModifier) ? -1 : 1);
            return true;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SpeedDial::mousePressEvent(QMouseEvent *event)
{
    // A click outside the actions only closes them.
    event->accept();
    m_byKeyboard = false;
    dismiss();
}

void SpeedDial::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Background, VEIL_OPACITY));

    // The shadow of the button lies under the veil; paint it again above it.
    const QRectF button {m_button->geometry()};
    MinimalTheme::paintShadow(&painter, button, (button.height() / 2));
    for (const PillButton *action : asConst(m_actions))
    {
        const QRectF area {action->geometry()};
        MinimalTheme::paintShadow(&painter, area, (area.height() / 2));
    }
}

void SpeedDial::arrange()
{
    const QRect button = m_button->geometry();
    int bottom = button.top() - GAP_ABOVE_BUTTON;
    for (auto iter = m_actions.crbegin(); iter != m_actions.crend(); ++iter)
    {
        PillButton *action = *iter;
        const QSize size = action->sizeHint();
        action->setGeometry((button.right() + 1 - size.width()), (bottom - size.height()), size.width(), size.height());
        bottom -= size.height() + GAP_BETWEEN_ACTIONS;
    }
    update();
}

void SpeedDial::moveFocus(const int step)
{
    const QList<PillButton *> &actions = m_actions;
    const auto current = std::ranges::find_if(actions, [](const PillButton *action) { return action->hasFocus(); });
    const qsizetype count = actions.size();
    const qsizetype index = (current == actions.cend()) ? (count - 1) : std::distance(actions.cbegin(), current);
    const qsizetype next = (index + step + count) % count;
    m_byKeyboard = true;
    m_actions.at(next)->setFocus(Qt::TabFocusReason);
}
