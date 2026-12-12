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

#include <cmath>

#include <QBoxLayout>
#include <QLabel>
#include <QList>
#include <QWidget>

#include "base/bittorrent/downloadpriority.h"
#include "base/global.h"
#include "gui/minimal/detailsfilelist.h"
#include "gui/minimal/detailsrowlist.h"
#include "gui/minimal/detailstext.h"
#include "gui/minimal/sparkline.h"
#include "gui/minimal/speedchart.h"
#include "gallery.h"

namespace
{
    QList<qint64> wave(const qint64 speed, const qreal shift, const int count = 60)
    {
        QList<qint64> values;
        values.reserve(count);
        for (int i = 0; i < count; ++i)
            values.append(static_cast<qint64>(speed * (0.7 + (0.3 * std::abs(std::sin((i * 0.35) + shift))))));
        return values;
    }

    QList<DetailsFileList::SampleFile> sampleFiles()
    {
        using BitTorrent::DownloadPriority;
        return {
            {u"ubuntu-24.04.3-desktop-amd64.iso"_s, 5'800'000'000, 0.28, DownloadPriority::Normal, wave(1'900'000, 0.4)},
            {u"docs\\A very long file name that needs two lines to show all of it (final version).pdf"_s, 60'000'000, 1, DownloadPriority::High, QList<qint64>(60, 0)},
            {u"SHA256SUMS"_s, 10'240, 0, DownloadPriority::Ignored, QList<qint64>(60, 0)},
            {u"extras\\wallpapers.zip"_s, 734'003'200, 0.64, DownloadPriority::Maximum, wave(640'000, 1.7)}
        };
    }

    const GalleryPage DETAILS_PAGE {u"details"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(420);
        auto *layout = static_cast<QVBoxLayout *>(page->layout());

        layout->addWidget(Gallery::heading(u"SpeedChart"_s, page));
        auto *chart = new SpeedChart(page);
        chart->setFixedHeight(128);
        chart->setSeries(wave(3'400'000, 0.2), wave(150'000, 1.1));
        layout->addWidget(chart);

        layout->addWidget(Gallery::heading(u"SpeedChart: idle"_s, page));
        auto *idleChart = new SpeedChart(page);
        idleChart->setFixedHeight(128);
        idleChart->setSeries(QList<qint64>(60, 0), QList<qint64>(60, 0));
        layout->addWidget(idleChart);

        layout->addWidget(Gallery::heading(u"Sparkline: busy, idle"_s, page));
        auto *busy = new Sparkline(page);
        busy->setValues(wave(1'000'000, 0.9));
        auto *idle = new Sparkline(page);
        idle->setValues(QList<qint64>(60, 0));
        layout->addWidget(Gallery::row({busy, idle}, page));

        layout->addWidget(Gallery::heading(u"DetailsFileList: first row open"_s, page));
        auto *files = new DetailsFileList(nullptr, page);
        files->setSampleFiles(sampleFiles(), true);
        files->setExpandedRow(0);
        files->setFixedHeight(360);
        layout->addWidget(files);

        layout->addWidget(Gallery::heading(u"DetailsRowList: peers"_s, page));
        auto *peers = new DetailsRowList(page);
        peers->setRows({
            {u"203.0.113.61:6881"_s, u"qBittorrent 5.1"_s, {u"2.9 MB/s down"_s, u"12 KB/s up"_s}, {}, {}, {}},
            {u"192.0.2.14:51413"_s, u"Transmission 4.0"_s, {u"1.7 MB/s down"_s}, {}, {}, {}},
            {u"[2001:db8:85a3::8a2e:370:7334]:6881"_s, u"Unknown program"_s, {u"Idle"_s}, {}, {}, {}}
        });
        layout->addWidget(peers);

        layout->addWidget(Gallery::heading(u"DetailsRowList: trackers"_s, page));
        auto *trackers = new DetailsRowList(page);
        trackers->setRows({
            {u"udp://tracker.example.org:6969/announce"_s, u"Last contact 2 min ago"_s, {}, u"Working"_s, Badge::Tone::Soft, {}},
            {u"https://a-very-long-tracker-name.example.net:443/a/long/path/to/announce"_s
                , u"The tracker did not answer. Next try in 14 min · Connection timed out"_s, {}, u"Not working"_s, Badge::Tone::Danger, {}},
            {u"udp://open.example.com:1337/announce"_s, u"Waiting for its turn"_s, {}, u"Not contacted yet"_s, Badge::Tone::Secondary, {}}
        });
        layout->addWidget(trackers);

        layout->addWidget(Gallery::heading(u"DetailsWrapLabel: three lines at most"_s, page));
        auto *label = new DetailsWrapLabel(MinimalTheme::FontRole::Title, MinimalTheme::Foreground, page);
        label->setMaxLines(3);
        label->setText(u"Some.Very.Long.Torrent.Name.Without.Any.Spaces.2026.2160p.WEB-DL.DDP5.1.Atmos.H.265-GROUPNAME.And.More.Text.That.Never.Ends.mkv"_s);
        layout->addWidget(label);

        return page;
    }};
}
