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

#include "toastwidget.h"

#include <algorithm>
#include <utility>

#include <QAbstractButton>
#include <QAccessible>
#include <QBoxLayout>
#include <QEnterEvent>
#include <QEvent>
#include <QPainter>
#include <QTimer>

#include "gui/minimal/minimaltheme.h"
#include "themedlabel.h"

namespace
{
    const int BOTTOM_MARGIN = 24;
    const int SIDE_MARGIN = 16;
    const int DURATION = 2600;  // milliseconds
    const int ACTION_DURATION = 6000;  // milliseconds; the user needs time to read and to reach the button

    // The button of a toast: bold, underlined text in the colour of the toast text.
    class ToastActionButton final : public QAbstractButton
    {
    public:
        explicit ToastActionButton(QWidget *parent)
            : QAbstractButton(parent)
        {
            setCursor(Qt::PointingHandCursor);
            setFocusPolicy(Qt::NoFocus);
        }

        QSize sizeHint() const override
        {
            return {(MinimalTheme::textWidth(textFont(), text()) + 16), 28};
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            if (isDown() || underMouse())
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(MinimalTheme::color(MinimalTheme::Background, (isDown() ? 0.24 : 0.14)));
                painter.drawRoundedRect(QRectF(rect()), 8, 8);
            }
            painter.setFont(textFont());
            painter.setPen(MinimalTheme::color(MinimalTheme::Background));
            painter.drawText(rect(), Qt::AlignCenter, text());
        }

        void enterEvent(QEnterEvent *event) override
        {
            QAbstractButton::enterEvent(event);
            update();
        }

        void leaveEvent(QEvent *event) override
        {
            QAbstractButton::leaveEvent(event);
            update();
        }

    private:
        static QFont textFont()
        {
            QFont font = MinimalTheme::font(MinimalTheme::FontRole::Button);
            font.setWeight(QFont::DemiBold);
            font.setUnderline(true);
            return font;
        }
    };
}

ToastWidget::ToastWidget(QWidget *parent)
    : QWidget(parent)
    , m_title {new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Background, this)}
    , m_text {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::Background, this)}
    , m_timer {new QTimer(this)}
{
    Q_ASSERT(parent);

    m_text->setColorToken(MinimalTheme::Background, 0.75);
    m_actionButton = new ToastActionButton(this);
    m_actionButton->hide();

    auto *textLayout = new QVBoxLayout;
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);
    textLayout->addWidget(m_title);
    textLayout->addWidget(m_text);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 12);
    layout->setSpacing(16);
    layout->addLayout(textLayout, 1);
    layout->addWidget(m_actionButton, 0, Qt::AlignVCenter);

    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &QWidget::hide);
    connect(m_actionButton, &QAbstractButton::clicked, this, [this]
    {
        const std::function<void ()> action = std::exchange(m_action, {});
        hide();
        if (action)
            action();
    });

    setAttribute(Qt::WA_TransparentForMouseEvents);
    parent->installEventFilter(this);
    MinimalTheme::follow(this);
    hide();
}

void ToastWidget::showMessage(const QString &title, const QString &text)
{
    present(title, text, {}, {});
}

void ToastWidget::showMessage(const QString &title, const QString &actionText, const std::function<void ()> &action)
{
    present(title, {}, actionText, action);
}

void ToastWidget::present(const QString &title, const QString &text, const QString &actionText, const std::function<void ()> &action)
{
    const bool hasAction = !actionText.isEmpty() && action;
    m_title->setText(title);
    m_text->setText(text);
    m_text->setVisible(!text.isEmpty());
    m_action = hasAction ? action : std::function<void ()>();
    m_actionButton->setText(actionText);
    m_actionButton->setAccessibleName(actionText);
    m_actionButton->setVisible(hasAction);
    // Only a toast with a button takes clicks; the others let them through to what is below.
    setAttribute(Qt::WA_TransparentForMouseEvents, !hasAction);
    setAccessibleName(text.isEmpty() ? title : (title + u". " + text));

    reposition();
    QWidget::show();
    raise();
    m_timer->start(hasAction ? ACTION_DURATION : DURATION);

    QAccessibleEvent event {this, QAccessible::Alert};
    QAccessible::updateAccessibility(&event);
}

void ToastWidget::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(MinimalTheme::color(MinimalTheme::Foreground));
    painter.drawRoundedRect(QRectF(rect()), 14, 14);
}

bool ToastWidget::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == parent()) && (event->type() == QEvent::Resize) && isVisible())
        reposition();
    return QWidget::eventFilter(watched, event);
}

void ToastWidget::reposition()
{
    const QWidget *host = parentWidget();
    layout()->activate();
    const QSize wanted = layout()->sizeHint();
    const int width = std::min(std::max(wanted.width(), 160), std::max((host->width() - (2 * SIDE_MARGIN)), 80));
    setGeometry(((host->width() - width) / 2), (host->height() - wanted.height() - BOTTOM_MARGIN), width, wanted.height());
}
