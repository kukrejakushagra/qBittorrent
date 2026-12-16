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

#include "miniwindow.h"

#include <algorithm>

#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/settingsstorage.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/torrentsummary.h"
#include "gui/minimal/widgets/iconbutton.h"
#include "gui/minimal/widgets/themedlabel.h"
#include "gui/minimal/widgets/thinprogressbar.h"

namespace
{
    const int WINDOW_WIDTH = 380;
    const int DEFAULT_HEIGHT = 360;
    const int MIN_HEIGHT = 200;
    const int MAX_HEIGHT = 1200;
    const int SCREEN_MARGIN = 24;
    // The strip at the bottom edge that changes the height when it is dragged.
    const int RESIZE_EDGE = 8;
    const int SIDE_PADDING = 16;

    // Row: 8 px, the name line (18 px), 4 px, the bar (4 px), 8 px, and a 1 px line.
    const int ROW_PADDING = 8;
    const int NAME_LINE_HEIGHT = 18;
    const int BAR_GAP = 4;
    const int BAR_HEIGHT = 4;
    const int ROW_HEIGHT = ROW_PADDING + NAME_LINE_HEIGHT + BAR_GAP + BAR_HEIGHT + ROW_PADDING + 1;
    const int NAME_STATE_GAP = 12;
    // Free room above the first and below the last row.
    const int LIST_PADDING = 4;

    const QString KEY_POSITION = u"sTorrent/MiniWindow/Position"_s;
    const QString KEY_HEIGHT = u"sTorrent/MiniWindow/Height"_s;

    ProgressTone barTone(const MinimalUtils::SimpleState state)
    {
        switch (MinimalUtils::progressTone(state))
        {
        case MinimalUtils::ProgressTone::Brand:
            return ProgressTone::Brand;
        case MinimalUtils::ProgressTone::Success:
            return ProgressTone::Success;
        case MinimalUtils::ProgressTone::Warning:
            return ProgressTone::Warning;
        case MinimalUtils::ProgressTone::Danger:
            return ProgressTone::Danger;
        case MinimalUtils::ProgressTone::Muted:
            return ProgressTone::Muted;
        }
        return ProgressTone::Brand;
    }
}

// The lines of the mini view. It paints all rows itself, so a long list costs nothing while it is not on screen.
class MiniWindow::RowList final : public QWidget
{
public:
    explicit RowList(QWidget *parent)
        : QWidget(parent)
    {
        setAccessibleName(MiniWindow::tr("Torrents"));
        MinimalTheme::follow(this);
    }

    void setRows(const QList<MinimalUtils::TorrentSummary> &rows, const bool offline)
    {
        const bool countChanged = (rows.size() != m_rows.size());
        m_rows = rows;
        m_offline = offline;
        if (countChanged)
            updateGeometry();
        update();
    }

    QSize sizeHint() const override
    {
        // The last row has no line below it.
        if (m_rows.isEmpty())
            return {(WINDOW_WIDTH - 2), 0};
        return {(WINDOW_WIDTH - 2), static_cast<int>((m_rows.size() * ROW_HEIGHT) - 1 + (2 * LIST_PADDING))};
    }

    QSize minimumSizeHint() const override
    {
        return {0, sizeHint().height()};
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        QPainter painter {this};
        painter.setRenderHint(QPainter::Antialiasing);

        if (m_rows.isEmpty())
        {
            painter.setFont(MinimalTheme::font(MinimalTheme::FontRole::Small));
            painter.setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
            painter.drawText(rect().adjusted(SIDE_PADDING, 0, -SIDE_PADDING, 0), (Qt::AlignCenter | Qt::TextWordWrap)
                    , MiniWindow::tr("Nothing to show yet. Add torrents in the full window."));
            return;
        }

        const QFont nameFont = MinimalTheme::font(MinimalTheme::FontRole::ButtonSmall);
        const QFont stateFont = MinimalTheme::font(MinimalTheme::FontRole::Small, true);
        const QFontMetrics nameMetrics {nameFont};
        const QColor foreground = MinimalTheme::color(MinimalTheme::Foreground);
        const QColor muted = MinimalTheme::color(MinimalTheme::MutedForeground);
        const QColor errorColor = MinimalTheme::color(MinimalTheme::DestructiveText);
        const QColor lineColor = MinimalTheme::color(MinimalTheme::Border);

        const int left = SIDE_PADDING;
        const int contentWidth = width() - (2 * SIDE_PADDING);
        const int first = std::max(0, ((event->rect().top() - LIST_PADDING) / ROW_HEIGHT));
        const int last = std::min(static_cast<int>(m_rows.size() - 1), ((event->rect().bottom() - LIST_PADDING) / ROW_HEIGHT));

        for (int i = first; i <= last; ++i)
        {
            const MinimalUtils::TorrentSummary &row = m_rows.at(i);
            const int top = LIST_PADDING + (i * ROW_HEIGHT);

            const QString state = MinimalUtils::miniStateText(row, m_offline);
            const int stateWidth = MinimalTheme::textWidth(stateFont, state);
            const QRect lineRect {left, (top + ROW_PADDING), contentWidth, NAME_LINE_HEIGHT};

            painter.setFont(stateFont);
            painter.setPen((row.state == MinimalUtils::SimpleState::Error) ? errorColor : muted);
            painter.drawText(lineRect, (Qt::AlignRight | Qt::AlignVCenter), state);

            const int nameWidth = contentWidth - stateWidth - NAME_STATE_GAP;
            painter.setFont(nameFont);
            painter.setPen(foreground);
            painter.drawText(QRect(left, lineRect.top(), nameWidth, NAME_LINE_HEIGHT), (Qt::AlignLeft | Qt::AlignVCenter)
                    , nameMetrics.elidedText(row.name, Qt::ElideRight, nameWidth));

            const QRectF barRect {qreal(left), qreal(lineRect.bottom() + 1 + BAR_GAP), qreal(contentWidth), qreal(BAR_HEIGHT)};
            paintThinProgressBar(&painter, barRect, (row.progress * 100), barTone(row.state));

            if (i < (m_rows.size() - 1))
                painter.fillRect(left, (top + ROW_HEIGHT - 1), contentWidth, 1, lineColor);
        }
    }

private:
    QList<MinimalUtils::TorrentSummary> m_rows;
    bool m_offline = false;
};

MiniWindow::MiniWindow(QWidget *parent)
    : QWidget(parent, (Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint))
    , m_summaryLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_speedLabel {new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this)}
    , m_header {new QWidget(this)}
    , m_scrollArea {new QScrollArea(this)}
    , m_refreshTimer {new QTimer(this)}
{
    setFont(MinimalTheme::font(MinimalTheme::FontRole::Body));  // see MinimalWindow
    setWindowTitle(tr("sTorrent mini view"));
    setFixedWidth(WINDOW_WIDTH);
    setMinimumHeight(MIN_HEIGHT);
    setMaximumHeight(MAX_HEIGHT);
    resize(WINDOW_WIDTH, DEFAULT_HEIGHT);
    // The pointer changes over the bottom edge, so the window must hear about every move.
    setMouseTracking(true);
    setAutoFillBackground(true);
    MinimalTheme::follow(this);

    // Header: the name and the summary on the left, the two buttons on the right. Dragging it moves the window.
    auto *titleLabel = new QLabel(u"sTorrent"_s, m_header);
    QFont titleFont = MinimalTheme::font(MinimalTheme::FontRole::Body);
    titleFont.setWeight(QFont::DemiBold);
    titleLabel->setFont(titleFont);

    m_summaryLabel->setParent(m_header);
    m_summaryLabel->setFontRole(MinimalTheme::FontRole::Small, true);

    auto *backButton = new IconButton(MinimalTheme::Icon::Maximize, tr("Back to the full window"), m_header);
    backButton->setDiameter(36);
    auto *closeButton = new IconButton(MinimalTheme::Icon::Close, tr("Close to the tray"), m_header);
    closeButton->setDiameter(36);

    auto *titleLayout = new QVBoxLayout;
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(0);
    titleLayout->addWidget(titleLabel);
    titleLayout->addWidget(m_summaryLabel);

    auto *headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(SIDE_PADDING, 6, 6, 6);
    headerLayout->setSpacing(4);
    headerLayout->addLayout(titleLayout, 1);
    headerLayout->addWidget(backButton);
    headerLayout->addWidget(closeButton);

    // Body: the rows, in a scroll area.
    m_rowList = new RowList(m_scrollArea);
    m_scrollArea->setWidget(m_rowList);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setFocusPolicy(Qt::StrongFocus);
    m_scrollArea->setAccessibleName(tr("Torrents"));
    m_scrollArea->viewport()->setAutoFillBackground(false);
    m_rowList->setAutoFillBackground(false);

    // Footer: the total speeds. The window itself owns the strip below it, for resizing.
    m_speedLabel->setFontRole(MinimalTheme::FontRole::Small, true);
    m_speedLabel->setContentsMargins(SIDE_PADDING, 8, SIDE_PADDING, 0);
    m_speedLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto *layout = new QVBoxLayout(this);
    // 1 px on each side for the outline of the window.
    layout->setContentsMargins(1, 1, 1, RESIZE_EDGE);
    layout->setSpacing(0);
    layout->addWidget(m_header);
    layout->addSpacing(1);
    layout->addWidget(m_scrollArea, 1);
    layout->addSpacing(1);
    layout->addWidget(m_speedLabel);

    connect(backButton, &QAbstractButton::clicked, this, &MiniWindow::backToFullRequested);
    connect(closeButton, &QAbstractButton::clicked, this, &MiniWindow::closeToTrayRequested);

    m_refreshTimer->setInterval(1000);
    connect(m_refreshTimer, &QTimer::timeout, this, &MiniWindow::refresh);

    setContent({}, 0, 0);
}

void MiniWindow::cleanup()
{
    m_refreshTimer->stop();
    if (m_placed)
        saveGeometry();
}

void MiniWindow::setContent(const QList<MinimalUtils::TorrentSummary> &summaries, const qint64 downloadSpeed, const qint64 uploadSpeed)
{
    QList<MinimalUtils::TorrentSummary> rows = summaries;
    std::ranges::stable_sort(rows, &MinimalUtils::miniSortsBefore);

    QList<MinimalUtils::SimpleState> states;
    states.reserve(rows.size());
    for (const MinimalUtils::TorrentSummary &row : asConst(rows))
        states.append(row.state);

    m_summaryLabel->setText(MinimalUtils::miniSummaryLine(MinimalUtils::countStates(states)));
    const QString speedLine = MinimalUtils::speedLine(downloadSpeed, uploadSpeed, m_offline);
    m_speedLabel->setText(speedLine);
    m_speedLabel->setAccessibleName(MinimalUtils::spokenText(speedLine));
    m_rowList->setRows(rows, m_offline);
}

void MiniWindow::setOffline(const bool offline)
{
    if (m_offline == offline)
        return;

    m_offline = offline;
    if (isVisible())
        refresh();
}

void MiniWindow::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    const QColor lineColor = MinimalTheme::color(MinimalTheme::Border);
    painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Background));
    // The lines under the header and above the footer.
    painter.fillRect(1, m_header->geometry().bottom() + 1, (width() - 2), 1, lineColor);
    painter.fillRect(1, m_scrollArea->geometry().bottom() + 1, (width() - 2), 1, lineColor);
    // The outline. A window without a frame has no other edge.
    painter.setPen(lineColor);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

void MiniWindow::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    if (!m_placed)
    {
        restoreGeometry();
        m_placed = true;
    }
    refresh();
    m_refreshTimer->start();
}

void MiniWindow::hideEvent(QHideEvent *event)
{
    m_refreshTimer->stop();
    if (m_placed)
        saveGeometry();
    QWidget::hideEvent(event);
}

void MiniWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }

    const QPoint pos = event->position().toPoint();
    if (isOnResizeEdge(pos))
    {
        // The window system resizes the window when it can. Otherwise the window follows the pointer itself.
        if (!windowHandle() || !windowHandle()->startSystemResize(Qt::BottomEdge))
            m_dragMode = DragMode::Resize;
    }
    else if (pos.y() <= m_header->geometry().bottom())
    {
        if (!windowHandle() || !windowHandle()->startSystemMove())
            m_dragMode = DragMode::Move;
    }

    m_dragStartGlobal = event->globalPosition().toPoint();
    m_dragStartWindowPos = this->pos();
    m_dragStartHeight = height();
    event->accept();
}

void MiniWindow::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint delta = event->globalPosition().toPoint() - m_dragStartGlobal;
    switch (m_dragMode)
    {
    case DragMode::Move:
        move(m_dragStartWindowPos + delta);
        break;
    case DragMode::Resize:
        resize(width(), std::clamp((m_dragStartHeight + delta.y()), MIN_HEIGHT, MAX_HEIGHT));
        break;
    case DragMode::None:
        if (isOnResizeEdge(event->position().toPoint()))
            setCursor(Qt::SizeVerCursor);
        else
            unsetCursor();
        break;
    }
}

void MiniWindow::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_dragMode = DragMode::None;
    QWidget::mouseReleaseEvent(event);
}

void MiniWindow::leaveEvent(QEvent *event)
{
    if (m_dragMode == DragMode::None)
        unsetCursor();
    QWidget::leaveEvent(event);
}

void MiniWindow::refresh()
{
    const BitTorrent::Session *session = BitTorrent::Session::instance();
    if (!session)
        return;

    const QList<BitTorrent::Torrent *> torrents = session->torrents();
    QList<MinimalUtils::TorrentSummary> summaries;
    summaries.reserve(torrents.size());
    for (const BitTorrent::Torrent *torrent : torrents)
        summaries.append(MinimalUtils::summarize(torrent));

    const BitTorrent::SessionStatus &status = session->status();
    setContent(summaries, status.payloadDownloadRate, status.payloadUploadRate);
}

void MiniWindow::restoreGeometry()
{
    const SettingsStorage *storage = SettingsStorage::instance();
    const int storedHeight = storage ? storage->loadValue<int>(KEY_HEIGHT, DEFAULT_HEIGHT) : DEFAULT_HEIGHT;
    resize(WINDOW_WIDTH, std::clamp(storedHeight, MIN_HEIGHT, MAX_HEIGHT));

    // The stored position is used only when it is still on a screen: a monitor may have been removed.
    if (storage)
    {
        const QPoint invalid {-100000, -100000};
        const QPoint stored = storage->loadValue<QPoint>(KEY_POSITION, invalid);
        const QScreen *screen = (stored != invalid) ? QGuiApplication::screenAt(stored + QPoint((WINDOW_WIDTH / 2), 20)) : nullptr;
        if (screen)
        {
            move(stored);
            return;
        }
    }

    // First time: the bottom right corner of the screen, where it is least in the way.
    if (const QScreen *screen = QGuiApplication::primaryScreen())
    {
        const QRect available = screen->availableGeometry();
        move((available.right() - WINDOW_WIDTH - SCREEN_MARGIN), (available.bottom() - height() - SCREEN_MARGIN));
    }
}

void MiniWindow::saveGeometry() const
{
    SettingsStorage *storage = SettingsStorage::instance();
    if (!storage)
        return;

    storage->storeValue(KEY_POSITION, pos());
    storage->storeValue(KEY_HEIGHT, height());
}

bool MiniWindow::isOnResizeEdge(const QPoint &pos) const
{
    return pos.y() >= (height() - RESIZE_EDGE);
}
