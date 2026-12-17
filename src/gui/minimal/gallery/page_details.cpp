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
#include <QDate>
#include <QDateTime>
#include <QTime>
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
#include "gui/minimal/speedtimeline.h"
#include "gui/minimal/widgets/keyvaluelist.h"
#include "gui/minimal/widgets/segmentedcontrol.h"
#include "gui/minimal/widgets/themedlabel.h"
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

    // Three hours of a download that ran for two hours and paused, then ran again for the last minutes.
    SpeedTimeline sampleTimeline()
    {
        const qint64 start = QDateTime(QDate(2026, 12, 12), QTime(9, 0)).toSecsSinceEpoch();
        SpeedTimeline timeline {start};
        const qint64 end = start + (3 * 3600);
        for (qint64 time = start; time <= end; ++time)
        {
            const qint64 second = time - start;
            const bool running = (second < (2 * 3600)) || (second > (end - start - 600));
            const qreal wave = 0.7 + (0.3 * std::abs(std::sin(static_cast<qreal>(second) / 700)));
            timeline.add(time, (running ? static_cast<qint64>(1'600'000 * wave) : 0), (running ? static_cast<qint64>(42'000 * wave) : 0));
        }
        return timeline;
    }

    // "Speed graph" with the range, as the overview of the details pane shows it, above a compact chart.
    QWidget *rangeChart(const SpeedTimeline &timeline, const SpeedTimeline::Range range, QWidget *parent)
    {
        auto *box = new QWidget(parent);
        auto *title = new ThemedLabel(u"Speed graph"_s, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, box);
        auto *control = new SegmentedControl(SegmentedControl::Variant::Segments, box);
        control->setSize(SegmentedControl::Size::Small);
        control->addOption(static_cast<int>(SpeedTimeline::Range::LastMinute), u"Last minute"_s);
        control->addOption(static_cast<int>(SpeedTimeline::Range::LastHour), u"Last hour"_s);
        control->addOption(static_cast<int>(SpeedTimeline::Range::SinceAdded), u"Since added"_s);
        control->setCurrentValue(static_cast<int>(range));
        auto *header = new QHBoxLayout;
        header->setContentsMargins(0, 0, 0, 0);
        header->setSpacing(12);
        header->addWidget(title);
        header->addWidget(control);
        header->addStretch(1);
        auto *chart = new SpeedChart(box);
        chart->setCompact(true);
        chart->setSeries(timeline.series(range), range);
        auto *layout = new QVBoxLayout(box);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(12);
        layout->addLayout(header);
        layout->addWidget(chart);
        return box;
    }

    QList<DetailsFileList::SampleFile> sampleFiles()
    {
        using BitTorrent::DownloadPriority;
        return {
            {u"Week 01 - Welcome/Lecture 01.mp4"_s, 432'013'312, 1, DownloadPriority::High, QList<qint64>(60, 0)},
            {u"Week 01 - Welcome/Slides 01.pdf"_s, 3'145'728, 1, DownloadPriority::High, QList<qint64>(60, 0)},
            {u"Week 02 - Variables/Exercises/exercise-1.py"_s, 2'048, 0, DownloadPriority::Normal, QList<qint64>(60, 0)},
            {u"Week 02 - Variables/Exercises/exercise-2.py"_s, 3'072, 0, DownloadPriority::Ignored, QList<qint64>(60, 0)},
            {u"Week 02 - Variables/Lecture 02 with a very long name that needs two lines to show all of it.mp4"_s, 417'333'248, 0.37, DownloadPriority::Maximum, wave(1'900'000, 0.4)},
            {u"Week 02 - Variables/Slides 02.pdf"_s, 2'097'152, 0.64, DownloadPriority::Normal, wave(640'000, 1.7)},
            {u"README.txt"_s, 10'240, 0, DownloadPriority::Ignored, QList<qint64>(60, 0)}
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

        layout->addWidget(Gallery::heading(u"Overview facts in two columns (details pane above the tabs)"_s, page));
        auto *facts = new KeyValueList(page);
        facts->setColumnCount(2);
        facts->setItems({
            {u"Speed"_s, u"↓1.6 MB/s · ↑40 KB/s"_s},
            {u"Save to"_s, u"C:\\Users\\you\\Downloads\\sTorrent"_s},
            {u"Size"_s, u"1.2 GB of 1.2 GB"_s},
            {u"Ratio"_s, u"0.00"_s},
            {u"Seeds"_s, u"9 of 40"_s},
            {u"Peers"_s, u"5 of 18"_s},
            {u"Added"_s, u"Today, 10:15"_s}
        });
        layout->addWidget(facts);

        const SpeedTimeline timeline = sampleTimeline();
        layout->addWidget(Gallery::heading(u"Compact speed chart: last minute, last hour (averages), since added (averages)"_s, page));
        layout->addWidget(rangeChart(timeline, SpeedTimeline::Range::LastMinute, page));
        layout->addWidget(rangeChart(timeline, SpeedTimeline::Range::LastHour, page));
        layout->addWidget(rangeChart(timeline, SpeedTimeline::Range::SinceAdded, page));

        layout->addWidget(Gallery::heading(u"Sparkline: busy, idle"_s, page));
        auto *busy = new Sparkline(page);
        busy->setValues(wave(1'000'000, 0.9));
        auto *idle = new Sparkline(page);
        idle->setValues(QList<qint64>(60, 0));
        layout->addWidget(Gallery::row({busy, idle}, page));

        layout->addWidget(Gallery::heading(u"DetailsFileList: folders, \"Exercises\" open"_s, page));
        auto *files = new DetailsFileList(nullptr, page);
        files->setSampleFiles(sampleFiles(), true);
        files->setFolderOpen(u"Week 02 - Variables/Exercises"_s, true);
        files->setFixedHeight(560);
        layout->addWidget(files);

        layout->addWidget(Gallery::heading(u"DetailsFileList: pick mode (add dialog)"_s, page));
        auto *pick = new DetailsFileList(nullptr, page);
        pick->setPickFiles({u"Disc 1/01 Intro.flac"_s, u"Disc 1/02 Theme.flac"_s, u"Disc 2/01 Outro.flac"_s, u"cover.jpg"_s}
                , {31'457'280, 41'943'040, 28'311'552, 524'288});
        pick->setFixedHeight(300);
        layout->addWidget(pick);

        layout->addWidget(Gallery::heading(u"DetailsRowList: peers"_s, page));
        auto *peers = new DetailsRowList(page);
        peers->setRows({
            {u"203.0.113.61:6881"_s, u"qBittorrent 5.1"_s, {u"↓2.9 MB/s"_s, u"↑12 KB/s"_s}, {}, {}, {}},
            {u"192.0.2.14:51413"_s, u"Transmission 4.0"_s, {u"↓1.7 MB/s"_s}, {}, {}, {}},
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
