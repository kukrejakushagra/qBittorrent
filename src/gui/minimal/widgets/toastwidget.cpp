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

#include <QAccessible>
#include <QEvent>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>

#include "gui/minimal/minimaltheme.h"
#include "themedlabel.h"

namespace
{
    const int BOTTOM_MARGIN = 24;
    const int SIDE_MARGIN = 16;
    const int DURATION = 2600;  // milliseconds
}

ToastWidget::ToastWidget(QWidget *parent)
    : QWidget(parent)
    , m_title {new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Background, this)}
    , m_text {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::Background, this)}
    , m_timer {new QTimer(this)}
{
    Q_ASSERT(parent);

    m_text->setColorToken(MinimalTheme::Background, 0.75);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 12, 18, 12);
    layout->setSpacing(2);
    layout->addWidget(m_title);
    layout->addWidget(m_text);

    m_timer->setSingleShot(true);
    m_timer->setInterval(DURATION);
    connect(m_timer, &QTimer::timeout, this, &QWidget::hide);

    setAttribute(Qt::WA_TransparentForMouseEvents);
    parent->installEventFilter(this);
    MinimalTheme::follow(this);
    hide();
}

void ToastWidget::showMessage(const QString &title, const QString &text)
{
    m_title->setText(title);
    m_text->setText(text);
    m_text->setVisible(!text.isEmpty());
    setAccessibleName(text.isEmpty() ? title : (title + u". " + text));

    reposition();
    show();
    raise();
    m_timer->start();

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
