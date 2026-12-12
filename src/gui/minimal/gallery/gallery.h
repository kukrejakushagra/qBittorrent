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

#include <functional>
#include <initializer_list>

#include <QList>
#include <QString>

class QLabel;
class QVBoxLayout;
class QWidget;

// The gallery renders pages of widgets to PNG files, in light and in dark, without a screen.
// It is a development tool: build it with -DSTORRENT_GALLERY=ON, then run
//     QT_QPA_PLATFORM=offscreen ./storrent_gallery <output folder> [page name]
// The files are <page>.png (light and dark side by side), light-<page>.png and dark-<page>.png.
//
// How to add a page: write a function that builds one widget and register it in any .cpp file
// that is listed in the CMakeLists.txt of this folder:
//
//     const GalleryPage DETAILS_PAGE {u"details"_s, []() -> QWidget *
//     {
//         QWidget *page = Gallery::createPage(900);
//         auto *layout = static_cast<QVBoxLayout *>(page->layout());
//         layout->addWidget(new DetailsPane(page));
//         return page;
//     }};
//
// The function runs once per colour scheme, after the theme has changed, so it needs no theme code.
namespace Gallery
{
    struct Page
    {
        QString name;
        std::function<QWidget *()> factory;
    };

    QList<Page> &pages();

    // An empty page of the given width with a vertical layout and the window background.
    QWidget *createPage(int width);
    // A muted heading for a group of widgets.
    QLabel *heading(const QString &text, QWidget *parent);
    // The widgets side by side, aligned to the left.
    QWidget *row(std::initializer_list<QWidget *> widgets, QWidget *parent);
    // A picture of a dialog or a menu, to put it into a page. `window` is deleted.
    QLabel *snapshot(QWidget *window, QWidget *parent);
    // A picture of the widget while it, or `focusTarget` inside it, has the keyboard focus. `widget` is deleted.
    QLabel *focusSnapshot(QWidget *widget, QWidget *parent, QWidget *focusTarget = nullptr);
    // Makes a widget paint itself as if the mouse were over it.
    void hover(QWidget *widget);
}

// Registers a page when the program starts.
struct GalleryPage
{
    GalleryPage(const QString &name, std::function<QWidget *()> factory);
};
