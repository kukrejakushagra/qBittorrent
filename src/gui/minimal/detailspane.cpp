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

#include "detailspane.h"

#include <algorithm>
#include <chrono>

#include <QBoxLayout>
#include <QCoreApplication>
#include <QDate>
#include <QEvent>
#include <QFuture>
#include <QLayout>
#include <QLocale>
#include <QMargins>
#include <QPainter>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTimer>
#include <QWheelEvent>

#include "base/bittorrent/peeraddress.h"
#include "base/bittorrent/peerinfo.h"
#include "base/bittorrent/session.h"
#include "base/bittorrent/torrent.h"
#include "base/bittorrent/trackerentrystatus.h"
#include "base/global.h"
#include "base/path.h"
#include "gui/utils.h"
#include "detailsfilelist.h"
#include "detailsrowlist.h"
#include "detailstext.h"
#include "minimaltheme.h"
#include "minimalutils.h"
#include "speedchart.h"
#include "speedhistory.h"
#include "torrentsummary.h"
#include "widgets/badge.h"
#include "widgets/banner.h"
#include "widgets/iconbutton.h"
#include "widgets/keyvaluelist.h"
#include "widgets/pillbutton.h"
#include "widgets/segmentedcontrol.h"
#include "widgets/themedlabel.h"
#include "widgets/thinprogressbar.h"

using namespace std::chrono_literals;
using MinimalUtils::SimpleState;

namespace
{
    const int PANE_RADIUS = 24;
    // The rows of the file list reach 8 px into the padding of the pane, so that their checkboxes line up with
    // the text above. So the pane has 8 px less padding at the sides, and everything else has 8 px more.
    const int SIDE_PADDING = 12;
    const int SIDE_INSET = 8;
    // the round buttons next to the name: open folder, pause or resume, close
    const int HEADER_BUTTON_SIZE = 36;
    const int MAX_SHOWN_PEERS = 50;
    const int STALLED_SECONDS_BEFORE_BANNER = 5;

    // Puts widgets side by side and starts a new line when the width is used up.
    class FlowLayout final : public QLayout
    {
    public:
        explicit FlowLayout(const int spacing)
        {
            setContentsMargins(0, 0, 0, 0);
            setSpacing(spacing);
        }

        ~FlowLayout() override
        {
            qDeleteAll(m_items);
        }

        void addItem(QLayoutItem *item) override
        {
            m_items.append(item);
        }

        int count() const override
        {
            return static_cast<int>(m_items.size());
        }

        QLayoutItem *itemAt(const int index) const override
        {
            return m_items.value(index);
        }

        QLayoutItem *takeAt(const int index) override
        {
            return ((index >= 0) && (index < m_items.size())) ? m_items.takeAt(index) : nullptr;
        }

        Qt::Orientations expandingDirections() const override
        {
            return {};
        }

        bool hasHeightForWidth() const override
        {
            return true;
        }

        int heightForWidth(const int width) const override
        {
            const QMargins margins = contentsMargins();
            return arrange(QRect(0, 0, (width - margins.left() - margins.right()), 0), false) + margins.top() + margins.bottom();
        }

        void setGeometry(const QRect &rect) override
        {
            QLayout::setGeometry(rect);
            arrange(rect.marginsRemoved(contentsMargins()), true);
        }

        QSize sizeHint() const override
        {
            int width = 0;
            int height = 0;
            for (const QLayoutItem *item : m_items)
            {
                if (item->isEmpty())
                    continue;
                if (width > 0)
                    width += spacing();
                width += item->sizeHint().width();
                height = std::max(height, item->sizeHint().height());
            }
            const QMargins margins = contentsMargins();
            return {(width + margins.left() + margins.right()), (height + margins.top() + margins.bottom())};
        }

        QSize minimumSize() const override
        {
            QSize size;
            for (const QLayoutItem *item : m_items)
            {
                if (!item->isEmpty())
                    size = size.expandedTo(item->minimumSize());
            }
            const QMargins margins = contentsMargins();
            return {(size.width() + margins.left() + margins.right()), (size.height() + margins.top() + margins.bottom())};
        }

    private:
        int arrange(const QRect &rect, const bool apply) const
        {
            int x = rect.x();
            int y = rect.y();
            int lineHeight = 0;
            QList<QLayoutItem *> line;
            // items of different heights are centred on their line
            const auto placeLine = [&]
            {
                if (apply)
                {
                    for (QLayoutItem *lineItem : asConst(line))
                    {
                        const QRect geometry = lineItem->geometry();
                        const int top = y + ((lineHeight - geometry.height()) / 2);
                        lineItem->setGeometry(QRect(QPoint(geometry.x(), top), geometry.size()));
                    }
                }
                line.clear();
            };
            for (QLayoutItem *item : m_items)
            {
                if (item->isEmpty())
                    continue;

                const QSize size = item->sizeHint();
                if ((x > rect.x()) && ((x + size.width()) > (rect.right() + 1)))
                {
                    placeLine();
                    x = rect.x();
                    y += lineHeight + spacing();
                    lineHeight = 0;
                }
                if (apply)
                    item->setGeometry(QRect(QPoint(x, y), size));
                line.append(item);
                x += size.width() + spacing();
                lineHeight = std::max(lineHeight, size.height());
            }
            placeLine();
            return (y + lineHeight) - rect.y();
        }

        QList<QLayoutItem *> m_items;
    };

    // What scrolls under the top part of the pane: the overview, the row of tabs and the pages of the tabs.
    // The page of a tab is as high as the room that is left. When that is too little, the overview scrolls
    // away instead and the page gets the whole height under the tabs, so that the tabs stop at the top.
    class DetailsBody final : public QWidget
    {
    public:
        DetailsBody(QWidget *overview, QWidget *tabsRow, const QList<QWidget *> &pages, QWidget *parent)
            : QWidget(parent)
            , m_overview {overview}
            , m_tabsRow {tabsRow}
            , m_pages {pages}
        {
            m_overview->setParent(this);
            m_tabsRow->setParent(this);
            for (QWidget *page : asConst(m_pages))
                page->setParent(this);
            m_overview->installEventFilter(this);
            setAutoFillBackground(false);

            // When the overview scrolls away, the wheel first moves the whole body until the tabs reach the
            // top and only then the list inside the page.
            for (QWidget *page : asConst(m_pages))
            {
                for (QAbstractScrollArea *area : page->findChildren<QAbstractScrollArea *>())
                    area->viewport()->installEventFilter(this);
            }
        }

        // Places the parts for a view of the given size and takes the height they need.
        void arrange(const QSize &viewSize)
        {
            const int width = viewSize.width();
            const int overviewHeight = m_overview->hasHeightForWidth() ? m_overview->heightForWidth(width) : m_overview->sizeHint().height();
            const int tabsHeight = m_tabsRow->sizeHint().height();
            const int fixedPageHeight = viewSize.height() - overviewHeight - tabsHeight;
            const bool overviewStays = (fixedPageHeight >= MIN_PAGE_HEIGHT);
            const int pageHeight = overviewStays ? fixedPageHeight : std::max((viewSize.height() - tabsHeight), MIN_PAGE_HEIGHT / 2);

            m_overview->setGeometry(0, 0, width, overviewHeight);
            m_tabsRow->setGeometry(0, overviewHeight, width, tabsHeight);
            for (QWidget *page : asConst(m_pages))
                page->setGeometry(0, (overviewHeight + tabsHeight), width, pageHeight);
            resize(width, (overviewHeight + tabsHeight + pageHeight));
            m_overviewScrolls = !overviewStays;
        }

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            // The overview changes its height when a banner or the graph comes or goes.
            if ((watched == m_overview) && (event->type() == QEvent::LayoutRequest) && !m_arrangeQueued)
            {
                m_arrangeQueued = true;
                QMetaObject::invokeMethod(this, [this]
                {
                    m_arrangeQueued = false;
                    if (QScrollArea *view = scrollArea())
                        arrange(view->viewport()->size());
                }, Qt::QueuedConnection);
            }
            else if (m_overviewScrolls && (event->type() == QEvent::Wheel) && (watched != m_overview))
            {
                const auto *wheelEvent = static_cast<QWheelEvent *>(event);
                QScrollArea *view = scrollArea();
                if (view && (wheelEvent->angleDelta().y() < 0)
                        && (view->verticalScrollBar()->value() < view->verticalScrollBar()->maximum()))
                {
                    QCoreApplication::sendEvent(view->verticalScrollBar(), event);
                    return true;
                }
            }
            return QWidget::eventFilter(watched, event);
        }

    private:
        QScrollArea *scrollArea() const
        {
            return qobject_cast<QScrollArea *>(parentWidget() ? parentWidget()->parentWidget() : nullptr);
        }

        // The page of a tab gets at least this much, or the overview scrolls away.
        static const int MIN_PAGE_HEIGHT = 200;

        QWidget *m_overview = nullptr;
        QWidget *m_tabsRow = nullptr;
        QList<QWidget *> m_pages;
        bool m_arrangeQueued = false;
        bool m_overviewScrolls = false;
    };

    class BodyScrollArea final : public QScrollArea
    {
    public:
        BodyScrollArea(DetailsBody *body, QWidget *parent)
            : QScrollArea(parent)
            , m_body {body}
        {
            setFrameShape(QFrame::NoFrame);
            setWidgetResizable(false);
            setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            setFocusPolicy(Qt::NoFocus);
            viewport()->setAutoFillBackground(false);
            setWidget(body);
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        }

        QSize sizeHint() const override
        {
            return {360, 480};
        }

        QSize minimumSizeHint() const override
        {
            return {200, 160};
        }

    protected:
        void resizeEvent(QResizeEvent *event) override
        {
            QScrollArea::resizeEvent(event);
            m_body->arrange(viewport()->size());
        }

    private:
        DetailsBody *m_body = nullptr;
    };

    // The row of the tabs, with a line above and below it over the whole width of the pane.
    class TabsRow final : public QWidget
    {
    public:
        TabsRow(QWidget *tabs, QWidget *parent)
            : QWidget(parent)
        {
            tabs->setParent(this);
            auto *layout = new QHBoxLayout(this);
            layout->setContentsMargins((SIDE_PADDING + SIDE_INSET), 10, (SIDE_PADDING + SIDE_INSET), 10);
            layout->addWidget(tabs);
            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Background));
            const QColor line = MinimalTheme::color(MinimalTheme::Border);
            painter.fillRect(0, 0, width(), 1, line);
            painter.fillRect(0, (height() - 1), width(), 1, line);
        }
    };

    // A box with a thin border around a short text, e.g. "No files are selected, so nothing downloads."
    class NoticeBox final : public QWidget
    {
    public:
        NoticeBox(DetailsWrapLabel *label, QWidget *parent)
            : QWidget(parent)
        {
            label->setParent(this);
            auto *layout = new QVBoxLayout(this);
            layout->setContentsMargins(12, 8, 12, 8);
            layout->addWidget(label);
            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 12, 12);
        }
    };

    QLayout *inset(QWidget *widget)
    {
        auto *layout = new QHBoxLayout;
        layout->setContentsMargins(SIDE_INSET, 0, SIDE_INSET, 0);
        layout->addWidget(widget);
        return layout;
    }

    // A muted line of small text that wraps. QLabel asks for more room than it needs when it wraps,
    // which would make the pane taller than its content.
    DetailsWrapLabel *createNoteLabel(QWidget *parent)
    {
        return new DetailsWrapLabel(MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, parent);
    }

    // "less than 1 min", "14 min", "3 h"
    QString durationText(const qint64 seconds)
    {
        if (seconds < 60)
            return DetailsPane::tr("less than 1 min");
        if (seconds < 3600)
            return DetailsPane::tr("%1 min").arg(seconds / 60);
        return DetailsPane::tr("%1 h").arg(seconds / 3600);
    }

    QString upperFirst(QString text)
    {
        if (!text.isEmpty())
            text[0] = text.at(0).toUpper();
        return text;
    }

    ProgressTone progressBarTone(const SimpleState state)
    {
        switch (MinimalUtils::progressTone(state))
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
            break;
        }
        return ProgressTone::Brand;
    }

    QString trackerKey(const BitTorrent::Torrent *torrent, const QString &url)
    {
        return torrent->id().toString() + u'|' + url;
    }
}

DetailsPane::DetailsPane(SpeedHistory *speedHistory, QWidget *parent)
    : QWidget(parent)
    , m_speedHistory {speedHistory}
{
    setMinimumWidth(360);
    setMaximumWidth(420);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    setAccessibleName(tr("Torrent details"));

    // the name, and the buttons for the whole torrent
    m_nameLabel = new DetailsWrapLabel(MinimalTheme::FontRole::Title, MinimalTheme::Foreground, this);
    m_nameLabel->setMaxLines(3);

    m_openFolderButton = new IconButton(MinimalTheme::Icon::Folder, tr("Open folder"), this);
    m_openFolderButton->setDiameter(HEADER_BUTTON_SIZE);
    connect(m_openFolderButton, &QAbstractButton::clicked, this, &DetailsPane::openFolder);

    m_toggleButton = new IconButton(MinimalTheme::Icon::Pause, tr("Pause"), this);
    m_toggleButton->setDiameter(HEADER_BUTTON_SIZE);
    connect(m_toggleButton, &QAbstractButton::clicked, this, &DetailsPane::toggleRunning);

    auto *closeButton = new IconButton(MinimalTheme::Icon::Close, tr("Close details"), this);
    closeButton->setDiameter(HEADER_BUTTON_SIZE);
    connect(closeButton, &QAbstractButton::clicked, this, &DetailsPane::closeRequested);

    m_stateBadge = new Badge({}, Badge::Tone::Secondary, this);
    m_statusLabel = new DetailsWrapLabel(MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
    m_statusLabel->setTabularFigures(true);

    auto *statusLayout = new QHBoxLayout;
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(8);
    statusLayout->addWidget(m_stateBadge, 0, Qt::AlignTop);
    statusLayout->addWidget(m_statusLabel, 1, Qt::AlignVCenter);

    auto *headerButtonLayout = new QHBoxLayout;
    headerButtonLayout->setContentsMargins(0, 0, 0, 0);
    headerButtonLayout->setSpacing(2);
    headerButtonLayout->addWidget(m_openFolderButton);
    headerButtonLayout->addWidget(m_toggleButton);
    headerButtonLayout->addWidget(closeButton);

    // The name shares its row with the buttons; the state and the status line get the full width.
    auto *nameLayout = new QHBoxLayout;
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setSpacing(8);
    nameLayout->addWidget(m_nameLabel, 1, Qt::AlignVCenter);
    nameLayout->addLayout(headerButtonLayout);
    nameLayout->setAlignment(headerButtonLayout, Qt::AlignTop);

    // The bar spans the whole width of the pane, under the status line, and lines up with the tabs below.
    m_progressBar = new ThinProgressBar(this);
    m_progressBar->setBarHeight(4);
    m_progressBar->setAccessibleName(tr("Progress"));

    auto *headerLayout = new QVBoxLayout;
    headerLayout->setContentsMargins(SIDE_INSET, 0, SIDE_INSET, 0);
    headerLayout->setSpacing(4);
    headerLayout->addLayout(nameLayout);
    headerLayout->addLayout(statusLayout);
    headerLayout->addSpacing(6);
    headerLayout->addWidget(m_progressBar);

    // a problem, when there is one, and what to do about it
    m_banner = new Banner(Banner::Tone::Warning, Banner::Variant::Soft, this);
    m_banner->setCompact(true);
    m_banner->hide();
    m_errorDetailLabel = new DetailsWrapLabel(MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
    m_errorDetailLabel->setMaxLines(2);
    m_errorDetailLabel->hide();

    m_recheckButton = new PillButton(tr("Check files again"), PillButton::Variant::Outline, this);
    m_recheckButton->setSize(PillButton::Size::Small);
    m_recheckButton->setLeadingIcon(MinimalTheme::Icon::Refresh);
    m_recheckButton->hide();
    connect(m_recheckButton, &QAbstractButton::clicked, this, &DetailsPane::checkFilesAgain);

    // tabs: the overview is always on the page, above them
    m_tabs = new SegmentedControl(SegmentedControl::Variant::Tabs, this);
    m_tabs->setAccessibleName(tr("Details"));
    m_tabs->addOption(static_cast<int>(Tab::Files), tr("Files"));
    m_tabs->addOption(static_cast<int>(Tab::Peers), tr("Peers"));
    m_tabs->addOption(static_cast<int>(Tab::Trackers), tr("Trackers"));
    connect(m_tabs, &SegmentedControl::valueChanged, this, [this](const QVariant &value)
    {
        const auto tab = static_cast<Tab>(value.toInt());
        if (tab == m_currentTab)
            return;

        m_currentTab = tab;
        showCurrentPage();
        emit currentTabChanged(tab);
    });

    m_overview = createOverview();
    m_pages = {createFilesPage(), createPeersPage(), createTrackersPage()};
    for (QWidget *page : asConst(m_pages))
        page->setContentsMargins(SIDE_PADDING, 12, SIDE_PADDING, 16);
    auto *body = new DetailsBody(m_overview, new TabsRow(m_tabs, this), m_pages, this);
    m_scrollArea = new BodyScrollArea(body, this);

    auto *layout = new QVBoxLayout(this);
    // The parts under the top part reach the border of the pane: the lines around the tabs go from edge to edge.
    layout->setContentsMargins(0, 16, 0, 1);
    layout->setSpacing(12);
    auto *topLayout = new QVBoxLayout;
    topLayout->setContentsMargins(SIDE_PADDING, 0, SIDE_PADDING, 0);
    topLayout->addLayout(headerLayout);
    layout->addLayout(topLayout);
    layout->addWidget(m_scrollArea, 1);

    m_peerTimer = new QTimer(this);
    m_peerTimer->setInterval(2s);
    connect(m_peerTimer, &QTimer::timeout, this, &DetailsPane::fetchPeers);

    if (m_speedHistory)
    {
        connect(m_speedHistory, &SpeedHistory::updated, this, &DetailsPane::handleTick);
    }
    else
    {
        m_fallbackTimer = new QTimer(this);
        m_fallbackTimer->setInterval(1s);
        connect(m_fallbackTimer, &QTimer::timeout, this, &DetailsPane::handleTick);
        m_fallbackTimer->start();
    }

    if (const BitTorrent::Session *session = BitTorrent::Session::instance())
    {
        connect(session, &BitTorrent::Session::torrentAboutToBeRemoved, this, [this](const BitTorrent::Torrent *torrent)
        {
            const QString prefix = trackerKey(torrent, {});
            m_lastTrackerContact.removeIf([&prefix](const auto &item) { return item.key().startsWith(prefix); });
            if (torrent == m_torrent)
            {
                setTorrent(nullptr);
                emit closeRequested();
            }
        });
        connect(session, &BitTorrent::Session::torrentsUpdated, this, [this](const QList<BitTorrent::Torrent *> &torrents)
        {
            if (m_torrent && isVisible() && torrents.contains(m_torrent))
                refresh();
        });
        connect(session, &BitTorrent::Session::torrentMetadataReceived, this, [this](const BitTorrent::Torrent *torrent)
        {
            if (torrent != m_torrent)
                return;

            m_fileList->reloadFiles();
            refresh();
        });
        connect(session, &BitTorrent::Session::torrentContentFileRenamed, this, [this](const BitTorrent::Torrent *torrent)
        {
            if (torrent == m_torrent)
                m_fileList->reloadFiles();
        });
        connect(session, &BitTorrent::Session::torrentContentFolderRenamed, this, [this](const BitTorrent::Torrent *torrent)
        {
            if (torrent == m_torrent)
                m_fileList->reloadFiles();
        });

        const auto refreshTrackersOf = [this](const BitTorrent::Torrent *torrent)
        {
            if ((torrent == m_torrent) && isVisible() && (m_currentTab == Tab::Trackers))
                refreshTrackers();
        };
        connect(session, &BitTorrent::Session::trackersAdded, this, refreshTrackersOf);
        connect(session, &BitTorrent::Session::trackersRemoved, this, refreshTrackersOf);
        connect(session, &BitTorrent::Session::trackersReset, this, refreshTrackersOf);
        connect(session, &BitTorrent::Session::trackerEntryStatusesUpdated, this, refreshTrackersOf);
        connect(session, &BitTorrent::Session::trackerSuccess, this, [this](const BitTorrent::Torrent *torrent, const QString &tracker)
        {
            m_lastTrackerContact[trackerKey(torrent, tracker)] = QDateTime::currentDateTime();
        });
    }

    connect(MinimalTheme::notifier(), &MinimalTheme::themeChanged, this, qOverload<>(&QWidget::update));
    showCurrentPage();
}

DetailsPane::~DetailsPane() = default;

void DetailsPane::setTorrent(BitTorrent::Torrent *torrent)
{
    if (torrent == m_torrent)
        return;

    m_torrent = torrent;
    m_stalledSeconds = 0;
    m_hasPeerData = false;
    m_shownFacts.clear();
    m_peerList->setRows({});
    m_peerList->hide();
    m_peerNote->setText({});
    m_scrollArea->verticalScrollBar()->setValue(0);

    if (m_speedHistory)
        m_speedHistory->setWatchedTorrent(m_torrent ? m_torrent->id() : BitTorrent::TorrentID());
    m_fileList->setTorrent(m_torrent);

    if (!m_torrent)
    {
        m_peerTimer->stop();
        m_nameLabel->setText({});
        m_statusLabel->setText({});
        m_stateBadge->setText({});
        m_progressBar->setValue(0);
        m_progressBar->setIndeterminate(false);
        m_banner->hide();
        m_errorDetailLabel->hide();
        m_recheckButton->hide();
        m_facts->setItems({});
        m_trackerList->setRows({});
        return;
    }

    const MinimalUtils::TorrentSummary summary = MinimalUtils::summarize(m_torrent);
    // A torrent that is shown for the first time and has no seeds gets its banner at once.
    if ((summary.state == SimpleState::Stalled) && (summary.seeds == 0))
        m_stalledSeconds = STALLED_SECONDS_BEFORE_BANNER;

    showCurrentPage();
}

BitTorrent::Torrent *DetailsPane::torrent() const
{
    return m_torrent;
}

void DetailsPane::setCurrentTab(const Tab tab)
{
    // the tab control calls back and shows the page
    m_tabs->setCurrentValue(static_cast<int>((tab == Tab::Overview) ? Tab::Files : tab));
}

DetailsPane::Tab DetailsPane::currentTab() const
{
    return m_currentTab;
}

void DetailsPane::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(MinimalTheme::color(MinimalTheme::Border), 1));
    painter.setBrush(MinimalTheme::color(MinimalTheme::Background));
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), PANE_RADIUS, PANE_RADIUS);
}

void DetailsPane::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
    if (m_torrent && (m_currentTab == Tab::Peers))
    {
        fetchPeers();
        m_peerTimer->start();
    }
}

QWidget *DetailsPane::createOverview()
{
    auto *overview = new QWidget(this);

    m_facts = new KeyValueList(overview);
    m_facts->setColumnCount(2);

    // "Speed graph" and the range next to it, then the graph
    auto *chartTitle = new ThemedLabel(tr("Speed graph"), MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, overview);
    m_rangeControl = new SegmentedControl(SegmentedControl::Variant::Segments, overview);
    m_rangeControl->setSize(SegmentedControl::Size::Small);
    m_rangeControl->setAccessibleName(tr("Speed graph range"));
    m_rangeControl->addOption(static_cast<int>(SpeedTimeline::Range::LastMinute), tr("Last minute"));
    m_rangeControl->addOption(static_cast<int>(SpeedTimeline::Range::LastHour), tr("Last hour"));
    m_rangeControl->addOption(static_cast<int>(SpeedTimeline::Range::SinceAdded), tr("Since added"));
    m_rangeControl->setCurrentValue(static_cast<int>(m_range));
    connect(m_rangeControl, &SegmentedControl::valueChanged, this, [this](const QVariant &value)
    {
        m_range = static_cast<SpeedTimeline::Range>(value.toInt());
        refresh();
    });

    // the range goes under the title when both do not fit on one line
    auto *chartHeader = new FlowLayout(12);
    chartHeader->setContentsMargins(0, 0, 0, 0);
    chartHeader->addWidget(chartTitle);
    chartHeader->addWidget(m_rangeControl);

    m_chart = new SpeedChart(overview);
    m_chart->setCompact(true);

    m_noChartLabel = createNoteLabel(overview);
    m_noChartLabel->setText(tr("Not running in the last minute. Pick “Last hour” or “Since added” to see earlier speeds."));
    m_noChartLabel->hide();

    m_banner->setParent(overview);
    m_errorDetailLabel->setParent(overview);
    m_recheckButton->setParent(overview);
    auto *recheckLayout = new QHBoxLayout;
    recheckLayout->setContentsMargins(0, 0, 0, 0);
    recheckLayout->addWidget(m_recheckButton);
    recheckLayout->addStretch(1);

    auto *layout = new QVBoxLayout(overview);
    layout->setContentsMargins((SIDE_PADDING + SIDE_INSET), 2, (SIDE_PADDING + SIDE_INSET), 14);
    layout->setSpacing(12);
    layout->addWidget(m_banner);
    layout->addWidget(m_errorDetailLabel);
    layout->addLayout(recheckLayout);
    layout->addWidget(m_facts);
    layout->addLayout(chartHeader);
    layout->addWidget(m_chart);
    layout->addWidget(m_noChartLabel);
    return overview;
}

QWidget *DetailsPane::createFilesPage()
{
    auto *page = new QWidget(this);

    // "13 files in 5 folders · all selected, 1.2 GB" with "Restore my 12" and "Select none" on the right
    m_filesHeader = new QWidget(page);
    m_filesCountLabel = createNoteLabel(m_filesHeader);
    m_filesCountLabel->setTabularFigures(true);
    m_restoreButton = new PillButton({}, PillButton::Variant::Text, m_filesHeader);
    m_restoreButton->setSize(PillButton::Size::Small);
    m_restoreButton->hide();
    m_selectAllButton = new PillButton(tr("Select all"), PillButton::Variant::Text, m_filesHeader);
    m_selectAllButton->setSize(PillButton::Size::Small);
    auto *headerLayout = new QHBoxLayout(m_filesHeader);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(2);
    headerLayout->addWidget(m_filesCountLabel, 1, Qt::AlignVCenter);
    headerLayout->addWidget(m_restoreButton, 0, Qt::AlignVCenter);
    headerLayout->addWidget(m_selectAllButton, 0, Qt::AlignVCenter);

    m_noSelectionText = new DetailsWrapLabel(MinimalTheme::FontRole::Small, MinimalTheme::Foreground);
    m_noSelectionNotice = new NoticeBox(m_noSelectionText, page);
    m_noSelectionNotice->hide();

    m_fileList = new DetailsFileList(m_speedHistory, page);
    connect(m_fileList, &DetailsFileList::toastRequested, this, &DetailsPane::toastRequested);
    connect(m_fileList, &DetailsFileList::undoToastRequested, this, &DetailsPane::undoToastRequested);
    connect(m_fileList, &DetailsFileList::selectionChanged, this, &DetailsPane::refreshFilesHeader);
    connect(m_selectAllButton, &QAbstractButton::clicked, m_fileList, &DetailsFileList::selectAllOrNone);
    connect(m_restoreButton, &QAbstractButton::clicked, m_fileList, &DetailsFileList::restoreSelection);

    // how the list works, under it
    m_filesHint = createNoteLabel(page);

    m_noFilesLabel = createNoteLabel(page);
    m_noFilesLabel->setText(tr("The file list shows when sTorrent has the torrent details. This needs at least one peer."));
    m_noFilesLabel->hide();

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    layout->addLayout(inset(m_filesHeader));
    layout->addLayout(inset(m_noSelectionNotice));
    layout->addLayout(inset(m_noFilesLabel));
    layout->addWidget(m_fileList, 1);
    layout->addLayout(inset(m_filesHint));
    layout->addStretch(0);
    return page;
}

QWidget *DetailsPane::createPeersPage()
{
    auto *page = new QWidget(this);

    m_peerList = new DetailsRowList(page);
    m_peerList->setPreferredMaximumHeight(320);
    m_peerList->setAccessibleName(tr("Peers"));
    m_peerList->hide();
    connect(m_peerList, &DetailsRowList::copied, this, [this](const QString &text)
    {
        emit toastRequested(tr("Address copied"), text);
    });

    m_peerNote = createNoteLabel(page);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(SIDE_INSET, 0, SIDE_INSET, 0);
    layout->setSpacing(10);
    layout->addWidget(m_peerList, 1);
    layout->addWidget(m_peerNote);
    layout->addStretch(0);
    return page;
}

QWidget *DetailsPane::createTrackersPage()
{
    auto *page = new QWidget(this);

    m_trackerList = new DetailsRowList(page);
    m_trackerList->setPreferredMaximumHeight(280);
    m_trackerList->setAccessibleName(tr("Trackers"));
    m_trackerList->hide();
    connect(m_trackerList, &DetailsRowList::copied, this, [this](const QString &text)
    {
        emit toastRequested(tr("Address copied"), text);
    });

    m_trackerNote = createNoteLabel(page);

    m_askForPeersButton = new PillButton(tr("Ask for peers now"), PillButton::Variant::Outline, page);
    m_askForPeersButton->setSize(PillButton::Size::Small);
    m_askForPeersButton->setLeadingIcon(MinimalTheme::Icon::Wifi);
    m_askForPeersButton->setToolTip(tr("Normally sTorrent asks on its own every few minutes"));
    m_askForPeersButton->hide();
    connect(m_askForPeersButton, &QAbstractButton::clicked, this, &DetailsPane::askForPeers);

    auto *askLayout = new QHBoxLayout;
    askLayout->setContentsMargins(0, 0, 0, 0);
    askLayout->addStretch(1);
    askLayout->addWidget(m_askForPeersButton);

    m_addTrackersButton = new PillButton(tr("Add trackers"), PillButton::Variant::Outline, page);
    m_addTrackersButton->setSize(PillButton::Size::Small);
    m_addTrackersButton->setLeadingIcon(MinimalTheme::Icon::Plus);
    connect(m_addTrackersButton, &QAbstractButton::clicked, this, [this]
    {
        if (m_torrent)
            emit addTrackersRequested(m_torrent, false);
    });

    m_addToAllButton = new PillButton(tr("Add to all torrents"), PillButton::Variant::Ghost, page);
    m_addToAllButton->setSize(PillButton::Size::Small);
    connect(m_addToAllButton, &QAbstractButton::clicked, this, [this]
    {
        emit addTrackersRequested(m_torrent, true);
    });

    auto *buttonLayout = new FlowLayout(8);
    buttonLayout->addWidget(m_addTrackersButton);
    buttonLayout->addWidget(m_addToAllButton);

    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(SIDE_INSET, 0, SIDE_INSET, 0);
    layout->setSpacing(12);
    layout->addLayout(askLayout);
    layout->addWidget(m_trackerList, 1);
    layout->addWidget(m_trackerNote);
    layout->addLayout(buttonLayout);
    layout->addStretch(0);
    return page;
}

void DetailsPane::handleTick()
{
    if (!m_torrent)
        return;

    const MinimalUtils::TorrentSummary summary = MinimalUtils::summarize(m_torrent);
    if ((summary.state == SimpleState::Stalled) && (summary.seeds == 0))
        ++m_stalledSeconds;
    else
        m_stalledSeconds = 0;

    if (isVisible())
        refresh();
}

void DetailsPane::refresh()
{
    if (!m_torrent)
        return;

    const MinimalUtils::TorrentSummary summary = MinimalUtils::summarize(m_torrent);
    refreshHeader(summary);
    refreshOverview(summary);
    switch (m_currentTab)
    {
    case Tab::Overview:
    case Tab::Files:
        refreshFiles();
        break;
    case Tab::Peers:
        if (!m_hasPeerData)
            updatePeerNote(0, 0);
        break;
    case Tab::Trackers:
        refreshTrackers();
        break;
    }
}

void DetailsPane::refreshHeader(const MinimalUtils::TorrentSummary &summary)
{
    m_nameLabel->setText(summary.name);

    // badge
    Badge::Tone tone = Badge::Tone::Secondary;
    switch (summary.state)
    {
    case SimpleState::Downloading:
    case SimpleState::Checking:
    case SimpleState::FetchingMetadata:
        tone = Badge::Tone::Soft;
        break;
    case SimpleState::Seeding:
        tone = Badge::Tone::Success;
        break;
    case SimpleState::Stalled:
        tone = Badge::Tone::Warning;
        break;
    case SimpleState::Error:
        tone = Badge::Tone::Danger;
        break;
    case SimpleState::Paused:
    case SimpleState::Queued:
        break;
    }
    const QString word = MinimalUtils::stateWord(summary.state);
    if (m_stateBadge->text() != word)
        m_stateBadge->setText(word);
    m_stateBadge->setTone(tone);

    // The badge already says the state, so the line does not repeat it.
    QString line = MinimalUtils::statusLine(summary);
    if (summary.state == SimpleState::Error)
        line = upperFirst(summary.errorText);
    else if (const QString prefix = word + u", "; line.startsWith(prefix))
        line = upperFirst(line.mid(prefix.size()));
    m_statusLabel->setText(line);

    m_progressBar->setTone(progressBarTone(summary.state));
    m_progressBar->setIndeterminate(summary.state == SimpleState::FetchingMetadata);
    m_progressBar->setValue(summary.progress * 100);

    // banner
    const bool hasError = summary.state == SimpleState::Error;
    const bool waitsForSeeds = (summary.state == SimpleState::Stalled) && (m_stalledSeconds >= STALLED_SECONDS_BEFORE_BANNER);
    QString detail;
    if (hasError)
    {
        m_banner->setTone(Banner::Tone::Danger);
        if (m_torrent->hasMissingFiles())
        {
            m_banner->setTitle(tr("Files are missing"));
            // the line next to the badge already names the folder
            m_banner->setText(tr("Reconnect the drive, then check the files again."));
        }
        else
        {
            m_banner->setTitle(tr("The download stopped"));
            m_banner->setText(tr("sTorrent could not read or write the files. Check that the drive is connected and has free space, then check the files again."));
            detail = m_torrent->error().trimmed();
        }
    }
    else if (waitsForSeeds)
    {
        m_banner->setTone(Banner::Tone::Warning);
        m_banner->setTitle(tr("Waiting for seeds"));
        m_banner->setText(tr("No seeds are online right now. The download continues when one appears."));
    }
    const bool hasProblem = hasError || waitsForSeeds;
    m_banner->setVisible(hasProblem);
    // A button that disappears while it has the focus hands the focus to its neighbour without a fuss.
    if (!hasProblem && m_recheckButton->hasFocus())
        m_toggleButton->setFocus(Qt::OtherFocusReason);
    m_recheckButton->setVisible(hasProblem);
    m_errorDetailLabel->setText(detail);
    m_errorDetailLabel->setVisible(!detail.isEmpty());

    // buttons
    const bool isRunning = MinimalUtils::isRunning(summary.state);
    const QString toggleText = isRunning ? tr("Pause") : tr("Resume");
    if (m_toggleButton->accessibleName() != toggleText)
    {
        m_toggleButton->setLabel(toggleText);
        m_toggleButton->setIconType(isRunning ? MinimalTheme::Icon::Pause : MinimalTheme::Icon::Play);
    }
}

void DetailsPane::refreshOverview(const MinimalUtils::TorrentSummary &summary)
{
    // The first fact has the whole width; the others go two by two.
    QList<std::pair<QString, QString>> facts;
    if (MinimalUtils::isRunning(summary.state))
    {
        facts.append({tr("Speed"), (MinimalUtils::DOWN_ARROW + MinimalUtils::formatSpeed(summary.downloadSpeed)
                + u" · "_s + MinimalUtils::UP_ARROW + MinimalUtils::formatSpeed(summary.uploadSpeed))});
    }
    facts.append({tr("Save to"), summary.savePath});
    // A magnet link has no file list yet, so its size is not known.
    const QString sizeText = (m_torrent && !m_torrent->hasMetadata())
            ? tr("Not known yet")
            : tr("%1 of %2", "selected size of total size")
                    .arg(MinimalUtils::formatSize(summary.wantedSize), MinimalUtils::formatSize(summary.totalSize));
    facts.append({tr("Size"), sizeText});
    facts.append({tr("Ratio"), MinimalUtils::formatRatio(summary.ratio)});
    facts.append({tr("Seeds"), MinimalUtils::formatCount(summary.seeds, summary.totalSeeds)});
    facts.append({tr("Peers"), MinimalUtils::formatCount(summary.peers, summary.totalPeers)});
    facts.append({tr("Added"), MinimalUtils::formatDateTime(summary.addedOn, QDate::currentDate())});
    // The list builds its lines anew, so do it only when a value has changed.
    if (facts != m_shownFacts)
    {
        m_shownFacts = facts;
        m_facts->setItems(facts);
    }

    SpeedTimeline::Series series;
    if (m_speedHistory)
        series = m_speedHistory->series(m_torrent->id(), m_range);

    // Over the last minute, a torrent that does not run, or that is stuck and never moved data, has nothing to show.
    const bool hadSpeed = std::ranges::any_of(series.download, [](const qint64 value) { return value > 0; })
            || std::ranges::any_of(series.upload, [](const qint64 value) { return value > 0; });
    const bool isQuiet = !MinimalUtils::isRunning(summary.state) || ((summary.state == SimpleState::Stalled) && !hadSpeed);
    const bool showChart = (m_range != SpeedTimeline::Range::LastMinute) || !isQuiet;
    if (showChart)
        m_chart->setSeries(series, m_range);
    if (m_chart->isHidden() == showChart)
    {
        m_chart->setVisible(showChart);
        m_noChartLabel->setVisible(!showChart);
    }
}

void DetailsPane::refreshFiles()
{
    const bool hasFiles = m_torrent && m_torrent->hasMetadata();
    m_filesHint->setVisible(hasFiles);
    m_fileList->setVisible(hasFiles);
    m_noFilesLabel->setVisible(!hasFiles);
    if (hasFiles)
        m_fileList->refresh();
    refreshFilesHeader();
}

void DetailsPane::refreshFilesHeader()
{
    const bool hasFiles = m_torrent && m_torrent->hasMetadata() && (m_fileList->fileCount() > 0);
    const int fileCount = m_fileList->fileCount();
    const int tickedCount = m_fileList->tickedCount();
    const int restoreCount = m_fileList->restorableCount();

    m_filesHeader->setVisible(hasFiles);
    m_noSelectionNotice->setVisible(hasFiles && (tickedCount == 0));
    if (!hasFiles)
        return;

    m_filesCountLabel->setText(MinimalUtils::filesHeaderText(fileCount, m_fileList->folderCount(), tickedCount, m_fileList->tickedSize()));
    const QString selectText = MinimalUtils::selectAllText(fileCount, tickedCount);
    if (m_selectAllButton->text() != selectText)
    {
        m_selectAllButton->setText(selectText);
        m_selectAllButton->updateGeometry();
    }
    // The focus stays in the header when the button it is on goes away.
    if ((restoreCount <= 0) && m_restoreButton->hasFocus())
        m_selectAllButton->setFocus(Qt::OtherFocusReason);
    m_restoreButton->setVisible(restoreCount > 0);
    if (restoreCount > 0)
    {
        m_restoreButton->setText(MinimalUtils::restoreButtonText(restoreCount));
        m_restoreButton->setToolTip(MinimalUtils::restoreButtonToolTip(restoreCount));
        m_restoreButton->updateGeometry();
    }
    m_noSelectionText->setText(MinimalUtils::noFilesSelectedNotice(restoreCount));
    m_filesHint->setText(MinimalUtils::filesHelpText(m_fileList->folderCount() > 0));
}

void DetailsPane::refreshTrackers()
{
    if (!m_torrent)
        return;

    const QList<BitTorrent::TrackerEntryStatus> trackers = m_torrent->trackers();
    const bool isStopped = m_torrent->isStopped();
    const auto now = BitTorrent::AnnounceTimePoint::clock::now();
    const QDateTime currentTime = QDateTime::currentDateTime();

    QList<DetailsRow> rows;
    rows.reserve(trackers.size());
    bool hasBrokenTracker = false;
    for (const BitTorrent::TrackerEntryStatus &tracker : trackers)
    {
        DetailsRow row;
        row.title = tracker.url;

        const qint64 secondsToNext = std::chrono::duration_cast<std::chrono::seconds>(tracker.nextAnnounceTime - now).count();
        if (isStopped)
        {
            row.badge = tr("Paused");
            row.badgeTone = Badge::Tone::Secondary;
            row.note = tr("Not in use while the torrent is paused");
        }
        else
        {
            switch (tracker.state)
            {
            case BitTorrent::TrackerEndpointState::Working:
                {
                    row.badge = tr("Working");
                    row.badgeTone = Badge::Tone::Soft;
                    const QDateTime lastContact = m_lastTrackerContact.value(trackerKey(m_torrent, tracker.url));
                    if (lastContact.isValid())
                    {
                        const qint64 secondsAgo = lastContact.secsTo(currentTime);
                        row.note = (secondsAgo < 60) ? tr("Last contact just now") : tr("Last contact %1 ago").arg(durationText(secondsAgo));
                    }
                    else if (secondsToNext > 0)
                    {
                        row.note = tr("Next contact in %1").arg(durationText(secondsToNext));
                    }
                }
                break;
            case BitTorrent::TrackerEndpointState::NotWorking:
            case BitTorrent::TrackerEndpointState::TrackerError:
            case BitTorrent::TrackerEndpointState::Unreachable:
                {
                    hasBrokenTracker = true;
                    row.badge = tr("Not working");
                    row.badgeTone = Badge::Tone::Danger;
                    row.note = (tracker.state == BitTorrent::TrackerEndpointState::TrackerError)
                            ? tr("The tracker refused the request.") : tr("The tracker did not answer.");
                    if (secondsToNext > 0)
                        row.note += u' ' + tr("Next try in %1").arg(durationText(secondsToNext));
                    // the text of the engine comes after the plain sentence
                    const QString message = tracker.message.trimmed();
                    if (!message.isEmpty())
                    {
                        row.note += u" · "_s + message;
                        row.toolTip = message;
                    }
                }
                break;
            case BitTorrent::TrackerEndpointState::NotContacted:
                row.badge = tr("Not contacted yet");
                row.badgeTone = Badge::Tone::Secondary;
                row.note = tr("Waiting for its turn");
                break;
            }
            if (tracker.isUpdating)
                row.note = tr("Contacting now");
        }
        rows.append(row);
    }

    m_trackerList->setRows(rows);
    m_trackerList->setVisible(!rows.isEmpty());

    const bool isPrivate = m_torrent->isPrivate();
    QString note;
    if (rows.isEmpty())
    {
        note = isPrivate ? tr("No trackers. A private torrent finds peers only through its own tracker.")
                : tr("No trackers. This torrent finds peers through DHT only. Add trackers to find more.");
    }
    else if (isPrivate)
    {
        note = tr("This is a private torrent. It uses only its own trackers, so you cannot add more to it.");
    }
    else if (hasBrokenTracker)
    {
        const bool hasDHT = BitTorrent::Session::instance()->isDHTEnabled();
        if (rows.size() > 1)
            note = hasDHT ? tr("Other trackers and DHT still find peers.") : tr("Other trackers still find peers.");
        else if (hasDHT)
            note = tr("DHT still finds peers.");
    }
    m_trackerNote->setText(note);
    m_trackerNote->setVisible(!note.isEmpty());
    m_addTrackersButton->setEnabled(!isPrivate);

    const bool canAsk = MinimalUtils::canAskForPeers(MinimalUtils::simpleState(m_torrent->state()));
    // A button that disappears while it has the focus hands the focus to its neighbour without a fuss.
    if (!canAsk && m_askForPeersButton->hasFocus())
        m_addTrackersButton->setFocus(Qt::OtherFocusReason);
    m_askForPeersButton->setVisible(canAsk);
}

void DetailsPane::fetchPeers()
{
    if (!m_torrent || !isVisible())
        return;

    m_torrent->fetchPeerInfo().then(this, [this, torrent = QPointer<BitTorrent::Torrent>(m_torrent)](const QList<BitTorrent::PeerInfo> &peers)
    {
        if (torrent && (torrent == m_torrent))
            showPeers(peers);
    });
}

void DetailsPane::showPeers(const QList<BitTorrent::PeerInfo> &peers)
{
    QList<BitTorrent::PeerInfo> sorted = peers;
    std::stable_sort(sorted.begin(), sorted.end(), [](const BitTorrent::PeerInfo &left, const BitTorrent::PeerInfo &right)
    {
        return (left.payloadDownSpeed() + left.payloadUpSpeed()) > (right.payloadDownSpeed() + right.payloadUpSpeed());
    });

    QList<DetailsRow> rows;
    const qsizetype shownCount = std::min<qsizetype>(sorted.size(), MAX_SHOWN_PEERS);
    rows.reserve(shownCount);
    for (qsizetype i = 0; i < shownCount; ++i)
    {
        const BitTorrent::PeerInfo &peer = sorted.at(i);
        DetailsRow row;
        row.title = peer.useI2PSocket() ? peer.I2PAddress() : peer.address().toString();
        row.note = peer.client().trimmed();
        if (row.note.isEmpty())
            row.note = tr("Unknown program");
        if (peer.payloadDownSpeed() > 0)
            row.trailing.append(MinimalUtils::DOWN_ARROW + MinimalUtils::formatSpeed(peer.payloadDownSpeed()));
        if (peer.payloadUpSpeed() > 0)
            row.trailing.append(MinimalUtils::UP_ARROW + MinimalUtils::formatSpeed(peer.payloadUpSpeed()));
        if (row.trailing.isEmpty())
            row.trailing.append(tr("Idle"));
        rows.append(row);
    }

    m_hasPeerData = true;
    m_peerList->setRows(rows);
    m_peerList->setVisible(!rows.isEmpty());
    updatePeerNote(static_cast<int>(shownCount), static_cast<int>(peers.size()));
}

void DetailsPane::updatePeerNote(const int shownCount, const int totalCount)
{
    if (!m_torrent)
        return;

    if (shownCount > 0)
    {
        if (totalCount == 1)
            m_peerNote->setText(tr("Showing the 1 connected peer."));
        else
            m_peerNote->setText(tr("Showing %1 of %2 connected peers.").arg(shownCount).arg(totalCount));
        return;
    }

    const SimpleState state = MinimalUtils::simpleState(m_torrent->state());
    m_peerNote->setText(MinimalUtils::isRunning(state) ? tr("No peers yet. Still looking.")
            : tr("No peers while the torrent is not running."));
}

void DetailsPane::showCurrentPage()
{
    {
        const QSignalBlocker blocker {m_tabs};
        m_tabs->setCurrentValue(static_cast<int>(m_currentTab));
    }
    const qsizetype shownPage = static_cast<qsizetype>((m_currentTab == Tab::Overview) ? Tab::Files : m_currentTab) - 1;
    for (qsizetype i = 0; i < m_pages.size(); ++i)
        m_pages.at(i)->setVisible(i == shownPage);

    const bool showsPeers = m_torrent && (m_currentTab == Tab::Peers);
    if (showsPeers && isVisible())
    {
        fetchPeers();
        m_peerTimer->start();
    }
    else
    {
        m_peerTimer->stop();
    }

    refresh();
}

void DetailsPane::openFolder()
{
    if (!m_torrent)
        return;

    // Opens the save folder with the file or the folder of this torrent selected.
    // When nothing is on the disk yet, the save folder alone opens.
    const Path contentPath = m_torrent->contentPath();
    if (contentPath.exists())
        Utils::Gui::openFolderSelect(contentPath);
    else
        Utils::Gui::openPath(m_torrent->savePath());
    emit toastRequested(tr("Folder opened"), m_torrent->savePath().toString());
}

void DetailsPane::toggleRunning()
{
    if (!m_torrent)
        return;

    const QString name = m_torrent->name();
    if (MinimalUtils::isRunning(MinimalUtils::simpleState(m_torrent->state())))
    {
        m_torrent->stop();
        emit toastRequested(MinimalUtils::pausedToastTitle(1), name);
    }
    else
    {
        m_torrent->start();
        emit toastRequested(MinimalUtils::resumedToastTitle(1), name);
    }
    refresh();
}

void DetailsPane::askForPeers()
{
    if (!m_torrent)
        return;

    const int trackerCount = MinimalUtils::askForPeers(m_torrent);
    emit toastRequested(MinimalUtils::askedForPeersToastTitle(trackerCount), m_torrent->name());
    refresh();
}

void DetailsPane::checkFilesAgain()
{
    if (!m_torrent)
        return;

    m_torrent->forceRecheck();
    emit toastRequested(tr("Checking files again"), m_torrent->name());
    refresh();
}
