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

#include "gallery.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidget>

#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/widgets/themedlabel.h"

QList<Gallery::Page> &Gallery::pages()
{
    static QList<Page> list;
    return list;
}

QWidget *Gallery::createPage(const int width)
{
    auto *page = new QWidget;
    page->setFixedWidth(width);
    page->setAutoFillBackground(true);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    return page;
}

QLabel *Gallery::heading(const QString &text, QWidget *parent)
{
    auto *label = new ThemedLabel(text, MinimalTheme::FontRole::SmallMedium, MinimalTheme::MutedForeground, parent);
    label->setContentsMargins(0, 8, 0, 0);
    return label;
}

QWidget *Gallery::row(const std::initializer_list<QWidget *> widgets, QWidget *parent)
{
    auto *container = new QWidget(parent);
    auto *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);
    for (QWidget *widget : widgets)
        layout->addWidget(widget, 0, Qt::AlignVCenter);
    layout->addStretch();
    return container;
}

QLabel *Gallery::snapshot(QWidget *window, QWidget *parent)
{
    window->ensurePolished();
    window->resize(window->sizeHint());

    auto *label = new QLabel(parent);
    label->setPixmap(window->grab());
    label->setFixedSize(window->size());
    delete window;
    return label;
}

QLabel *Gallery::focusSnapshot(QWidget *widget, QWidget *parent, QWidget *focusTarget)
{
    QWidget host;
    host.setAutoFillBackground(true);
    auto *layout = new QHBoxLayout(&host);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->addWidget(widget);

    // Away from the mouse pointer, which is at the top left corner of the off-screen display.
    host.move(400, 400);
    host.show();
    host.activateWindow();
    QCoreApplication::processEvents();
    // The window gave the focus to its first widget. Take it away, then give it as the Tab key does.
    if (QWidget *current = QApplication::focusWidget())
        current->clearFocus();
    (focusTarget ? focusTarget : widget)->setFocus(Qt::TabFocusReason);
    QCoreApplication::processEvents();

    auto *label = new QLabel(parent);
    label->setPixmap(host.grab());
    label->setFixedSize(host.size());
    host.hide();
    return label;
}

void Gallery::hover(QWidget *widget)
{
    widget->setAttribute(Qt::WA_UnderMouse);
}

GalleryPage::GalleryPage(const QString &name, std::function<QWidget *()> factory)
{
    Gallery::pages().append({name, std::move(factory)});
}
