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

#include <QApplication>
#include <QBoxLayout>
#include <QDir>
#include <QImage>
#include <QLayout>
#include <QPainter>
#include <QPixmap>
#include <QTextStream>
#include <QWidget>

#include "base/global.h"
#include "gui/minimal/minimaltheme.h"
#include "gallery.h"

namespace
{
    QImage render(const Gallery::Page &page)
    {
        QWidget *widget = page.factory();
        widget->setAttribute(Qt::WA_DontShowOnScreen);
        widget->ensurePolished();
        // Spare room goes to the end of the page and does not stretch the widgets.
        if (auto *box = qobject_cast<QBoxLayout *>(widget->layout()))
            box->addStretch();
        if (QLayout *layout = widget->layout())
        {
            layout->activate();
            const int width = widget->maximumWidth();
            const int height = layout->hasHeightForWidth() ? layout->totalHeightForWidth(width) : layout->totalSizeHint().height();
            widget->resize(width, height);
        }
        // Showing the page (off screen) makes child widgets visible, which some of them need to lay out.
        widget->show();
        QCoreApplication::processEvents();
        const QImage image = widget->grab().toImage();
        delete widget;
        return image;
    }
}

int main(int argc, char *argv[])
{
    QApplication app {argc, argv};
    QTextStream out {stdout};

    const QStringList arguments = app.arguments();
    if (arguments.size() < 2)
    {
        out << "usage: storrent_gallery <output folder> [page name]\n";
        return 1;
    }
    const QString outputPath = arguments.at(1);
    const QString onlyPage = arguments.value(2);
    QDir().mkpath(outputPath);

    MinimalTheme::apply();

    for (const Gallery::Page &page : asConst(Gallery::pages()))
    {
        if (!onlyPage.isEmpty() && (page.name != onlyPage))
            continue;

        MinimalTheme::setScheme(MinimalTheme::Scheme::Light);
        QCoreApplication::processEvents();
        const QImage light = render(page);
        MinimalTheme::setScheme(MinimalTheme::Scheme::Dark);
        QCoreApplication::processEvents();
        const QImage dark = render(page);

        light.save(u"%1/light-%2.png"_s.arg(outputPath, page.name));
        dark.save(u"%1/dark-%2.png"_s.arg(outputPath, page.name));

        QImage both {(light.width() + dark.width()), std::max(light.height(), dark.height()), QImage::Format_ARGB32_Premultiplied};
        both.fill(Qt::black);
        QPainter painter {&both};
        painter.drawImage(0, 0, light);
        painter.drawImage(light.width(), 0, dark);
        painter.end();
        both.save(u"%1/%2.png"_s.arg(outputPath, page.name));

        out << page.name << ": " << light.width() << " x " << light.height() << '\n';
    }
    return 0;
}
