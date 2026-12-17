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

#include "minimalwindow.h"

#include <algorithm>
#include <cstdlib>
#include <functional>

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLinearGradient>
#include <QMimeData>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QSplitter>
#include <QTimer>
#include <QFileInfo>
#include <QUrl>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "base/bittorrent/session.h"
#include "base/bittorrent/sessionstatus.h"
#include "base/bittorrent/torrent.h"
#include "base/global.h"
#include "base/path.h"
#include "base/preferences.h"
#include "base/utils/misc.h"
#include "base/version.h"
#include "gui/interfaces/iguiapplication.h"
#include "gui/transferlistmodel.h"
#include "gui/uithememanager.h"
#include "gui/utils.h"
#include "detailspane.h"
#include "minimaladdtrackersdialog.h"
#include "minimalaboutdialog.h"
#include "minimalfiltermodel.h"
#include "minimalremovedialog.h"
#include "minimalsharedialog.h"
#include "minimalsettingsdialog.h"
#include "minimaltheme.h"
#include "minimaltray.h"
#include "miniwindow.h"
#include "speedhistory.h"
#include "torrentadder.h"
#include "torrentlistview.h"
#include "torrentsummary.h"
#include "torrenttableview.h"
#include "widgets/banner.h"
#include "widgets/cardframe.h"
#include "widgets/emptystate.h"
#include "widgets/filterchip.h"
#include "widgets/floatingactionbutton.h"
#include "widgets/iconbutton.h"
#include "widgets/keyvaluelist.h"
#include "widgets/minimaldialog.h"
#include "widgets/minimalmenu.h"
#include "widgets/pillbutton.h"
#include "widgets/searchfield.h"
#include "widgets/segmentedcontrol.h"
#include "widgets/speeddial.h"
#include "widgets/themedlabel.h"
#include "widgets/toastwidget.h"

namespace
{
    const QString VIEW_LIST = u"list"_s;
    const QString VIEW_TABLE = u"table"_s;

    const int WINDOW_PADDING = 20;
    const int DETAILS_MIN_WIDTH = 360;
    const int DETAILS_MAX_WIDTH = 420;
    const int SEARCH_MIN_WIDTH = 260;
    const int LOGO_SIZE = 24;
    // The "+" button keeps this distance from the bottom right corner of the list column.
    const int FLOATING_BUTTON_MARGIN = 24;
    // Room under the list in a card that reaches the "+" button: its height, its margin and a gap.
    const int LIST_BOTTOM_PADDING = 88;
    // The window says "No connection" only after the session has not listened for this many updates in a row.
    const int NOT_LISTENING_LIMIT = 4;
    const int NOTICE_DURATION = 20000;  // milliseconds
    const int OPEN_ADDED_WINDOW = 15000;  // milliseconds

    QString settingsKey(const QString &name)
    {
        return u"MinimalUI/"_s + name;
    }

    // A widget that fills itself with one theme colour.
    class TokenPanel final : public QWidget
    {
    public:
        explicit TokenPanel(const MinimalTheme::Token token, QWidget *parent = nullptr)
            : QWidget(parent)
            , m_token {token}
        {
            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.fillRect(rect(), MinimalTheme::color(m_token));
        }

    private:
        MinimalTheme::Token m_token;
    };

    void clearLayout(QLayout *layout)
    {
        // The widgets stay alive; only the layout items go.
        while (QLayoutItem *item = layout->takeAt(0))
            delete item;
    }

    QString nativePath(const Path &path)
    {
        return path.toString();
    }

    QList<BitTorrent::TorrentID> idsOf(const QList<BitTorrent::Torrent *> &torrents)
    {
        QList<BitTorrent::TorrentID> result;
        result.reserve(torrents.size());
        for (const BitTorrent::Torrent *torrent : torrents)
            result.append(torrent->id());
        return result;
    }

    MinimalTheme::Icon filterIcon(const MinimalUtils::FilterGroup group)
    {
        switch (group)
        {
        case MinimalUtils::FilterGroup::All:
            return MinimalTheme::Icon::List;
        case MinimalUtils::FilterGroup::Downloading:
            return MinimalTheme::Icon::Download;
        case MinimalUtils::FilterGroup::Seeding:
            return MinimalTheme::Icon::ArrowUpToLine;
        case MinimalUtils::FilterGroup::Paused:
            return MinimalTheme::Icon::Pause;
        case MinimalUtils::FilterGroup::Errors:
            return MinimalTheme::Icon::AlertCircle;
        }
        return MinimalTheme::Icon::None;
    }

    MinimalTheme::Icon sortFieldIcon(const MinimalUtils::SortField field)
    {
        switch (field)
        {
        case MinimalUtils::SortField::DateAdded:
            return MinimalTheme::Icon::Calendar;
        case MinimalUtils::SortField::Name:
            return MinimalTheme::Icon::Text;
        case MinimalUtils::SortField::Size:
            return MinimalTheme::Icon::HardDrive;
        case MinimalUtils::SortField::Progress:
            return MinimalTheme::Icon::PieChart;
        case MinimalUtils::SortField::Status:
            return MinimalTheme::Icon::Info;
        case MinimalUtils::SortField::DownloadSpeed:
            return MinimalTheme::Icon::Download;
        case MinimalUtils::SortField::UploadSpeed:
            return MinimalTheme::Icon::ArrowUpToLine;
        case MinimalUtils::SortField::Ratio:
            return MinimalTheme::Icon::Percent;
        }
        return MinimalTheme::Icon::None;
    }

    // A soft fade from transparent to the background colour, over the edge of a row that scrolls sideways.
    class EdgeFade final : public QWidget
    {
    public:
        EdgeFade(const Qt::Edge edge, QWidget *parent)
            : QWidget(parent)
            , m_edge {edge}
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);
            MinimalTheme::follow(this);
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            const bool towardsLeft = (m_edge == Qt::LeftEdge);
            QLinearGradient gradient {QPointF((towardsLeft ? width() : 0), 0), QPointF((towardsLeft ? 0 : width()), 0)};
            gradient.setColorAt(0, MinimalTheme::color(MinimalTheme::Background, 0));
            gradient.setColorAt(1, MinimalTheme::color(MinimalTheme::Background));
            painter.fillRect(rect(), gradient);
        }

    private:
        Qt::Edge m_edge;
    };

    QList<BitTorrent::Torrent *> torrentsOf(const QList<BitTorrent::TorrentID> &ids)
    {
        QList<BitTorrent::Torrent *> result;
        result.reserve(ids.size());
        for (const BitTorrent::TorrentID &id : ids)
        {
            if (BitTorrent::Torrent *torrent = BitTorrent::Session::instance()->getTorrent(id))
                result.append(torrent);
        }
        return result;
    }
}

// What the window shows while files or a magnet link are dragged over it.
class MinimalWindow::DropOverlay final : public QWidget
{
public:
    explicit DropOverlay(QWidget *parent)
        : QWidget(parent)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        MinimalTheme::follow(this);
        hide();
    }

    void setTexts(const QString &title, const QString &text)
    {
        m_title = title;
        m_text = text;
        update();
    }

protected:
    void paintEvent([[maybe_unused]] QPaintEvent *event) override
    {
        QPainter painter {this};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), MinimalTheme::color(MinimalTheme::Background, 0.8));

        const QRectF box = QRectF(rect()).adjusted(WINDOW_PADDING, WINDOW_PADDING, -WINDOW_PADDING, -WINDOW_PADDING);
        QPen pen {MinimalTheme::color(MinimalTheme::Brand), 2, Qt::DashLine};
        pen.setDashPattern({4, 3});
        painter.setPen(pen);
        painter.setBrush(MinimalTheme::color(MinimalTheme::BrandSoft));
        painter.drawRoundedRect(box, 14, 14);

        const QFont titleFont = MinimalTheme::font(MinimalTheme::FontRole::BodyMedium);
        const QFont textFont = MinimalTheme::font(MinimalTheme::FontRole::Small);
        const QRectF titleRect {box.left(), (box.center().y() - 24), box.width(), 20};
        const QRectF textRect {box.left(), (box.center().y() + 4), box.width(), 16};
        painter.setPen(MinimalTheme::color(MinimalTheme::Foreground));
        painter.setFont(titleFont);
        painter.drawText(titleRect, (Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextSingleLine), m_title);
        painter.setFont(textFont);
        painter.drawText(textRect, (Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextSingleLine), m_text);
    }

private:
    QString m_title;
    QString m_text;
};

// The filter chips, in one line that never wraps. When the chips do not fit, the line scrolls sideways (the
// mouse wheel scrolls it too) and a soft fade shows the side where more chips are hidden. It has no scroll bar.
class MinimalWindow::ChipStrip final : public QScrollArea
{
public:
    explicit ChipStrip(QWidget *parent)
        : QScrollArea(parent)
        , m_content {new QWidget(this)}
        , m_layout {new QHBoxLayout(m_content)}
        , m_leftFade {new EdgeFade(Qt::LeftEdge, this)}
        , m_rightFade {new EdgeFade(Qt::RightEdge, this)}
    {
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setWidgetResizable(true);
        setFocusPolicy(Qt::NoFocus);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        viewport()->setAutoFillBackground(false);

        m_content->setAutoFillBackground(false);
        m_layout->setContentsMargins(0, 0, 0, 0);
        m_layout->setSpacing(8);
        m_layout->addStretch(1);
        setWidget(m_content);

        m_leftFade->hide();
        m_rightFade->hide();
        connect(horizontalScrollBar(), &QScrollBar::valueChanged, this, [this] { updateFades(); });
        connect(horizontalScrollBar(), &QScrollBar::rangeChanged, this, [this] { updateFades(); });
    }

    void addChip(QWidget *chip)
    {
        m_layout->insertWidget((m_layout->count() - 1), chip);
    }

    // The width the chips need to show without scrolling.
    int chipsWidth() const
    {
        return m_layout->sizeHint().width();
    }

    QSize sizeHint() const override
    {
        return m_layout->sizeHint();
    }

    QSize minimumSizeHint() const override
    {
        return {FADE_WIDTH * 3, m_layout->sizeHint().height()};
    }

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        QScrollBar *bar = horizontalScrollBar();
        if (bar->maximum() <= 0)
        {
            event->ignore();
            return;
        }

        // A vertical wheel scrolls the line sideways, as does a sideways swipe on a touchpad.
        const QPoint pixels = event->pixelDelta();
        const QPoint angle = event->angleDelta();
        int amount = 0;
        if (!pixels.isNull())
            amount = (std::abs(pixels.x()) > std::abs(pixels.y())) ? pixels.x() : pixels.y();
        else
            amount = (((std::abs(angle.x()) > std::abs(angle.y())) ? angle.x() : angle.y()) * WHEEL_STEP) / 120;
        bar->setValue(bar->value() - amount);
        event->accept();
    }

    void resizeEvent(QResizeEvent *event) override
    {
        QScrollArea::resizeEvent(event);
        updateFades();
    }

private:
    static const int FADE_WIDTH = 28;
    static const int WHEEL_STEP = 60;

    void updateFades()
    {
        const QRect area = viewport()->geometry();
        const QScrollBar *bar = horizontalScrollBar();
        m_leftFade->setGeometry(area.left(), area.top(), FADE_WIDTH, area.height());
        m_rightFade->setGeometry((area.right() + 1 - FADE_WIDTH), area.top(), FADE_WIDTH, area.height());
        m_leftFade->setVisible(bar->value() > bar->minimum());
        m_rightFade->setVisible(bar->value() < bar->maximum());
        m_leftFade->raise();
        m_rightFade->raise();
    }

    QWidget *m_content = nullptr;
    QHBoxLayout *m_layout = nullptr;
    EdgeFade *m_leftFade = nullptr;
    EdgeFade *m_rightFade = nullptr;
};

MinimalWindow::MinimalWindow(IGUIApplication *app, const WindowState initialState)
    : GUIApplicationComponent(app)
    , m_storeGeometry {settingsKey(u"Geometry"_s)}
    , m_storeView {settingsKey(u"View"_s)}
    , m_storeSortField {settingsKey(u"SortField"_s)}
    , m_storeSortOrder {settingsKey(u"SortOrder"_s)}
    , m_storeDetailsTab {settingsKey(u"DetailsTab"_s)}
    , m_storeDetailsWidth {settingsKey(u"DetailsWidth"_s)}
{
    // The theme comes first: the widgets read fonts and colours from it when they are created.
    if (!qEnvironmentVariableIsSet("STORRENT_THEME"))
        MinimalTheme::setScheme(MinimalTheme::savedScheme());
    MinimalTheme::apply();
    // Not left to the application font: on Windows a window made before the theme was applied keeps the
    // system font, and the widgets inside copy it.
    setFont(MinimalTheme::font(MinimalTheme::FontRole::Body));

    setWindowTitle(u"sTorrent"_s);
    setWindowIcon(UIThemeManager::instance()->getIcon(u"qbittorrent"_s));
    setMinimumSize(720, 480);
    setAcceptDrops(true);

    m_model = new MinimalFilterModel(new TransferListModel(this), this);
    m_speedHistory = new SpeedHistory(this);
    m_adder = new TorrentAdder(this);
    m_tray = new MinimalTray(app, this);
    // The mini view is a window of its own, so that it stays when this window hides.
    m_miniWindow = new MiniWindow;

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setSingleShot(true);
    m_refreshTimer->setInterval(0);
    connect(m_refreshTimer, &QTimer::timeout, this, &MinimalWindow::refresh);

    m_noticeTimer = new QTimer(this);
    m_noticeTimer->setSingleShot(true);
    m_noticeTimer->setInterval(NOTICE_DURATION);
    connect(m_noticeTimer, &QTimer::timeout, this, &MinimalWindow::hideNotice);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(createHeader());

    auto *headerLine = new TokenPanel(MinimalTheme::Border, this);
    headerLine->setFixedHeight(1);
    layout->addWidget(headerLine);

    m_offlineBanner = new Banner(Banner::Tone::Warning, Banner::Variant::Strip, this);
    m_offlineBanner->setTitle(tr("No connection"));
    m_offlineBanner->setText(tr("Downloads and uploads resume when you are back online."));
    m_offlineBanner->hide();
    layout->addWidget(m_offlineBanner);

    layout->addWidget(createMagnetStrip());

    m_magnetError = new QWidget(this);
    auto *magnetErrorLayout = new QVBoxLayout(m_magnetError);
    magnetErrorLayout->setContentsMargins(WINDOW_PADDING, 10, WINDOW_PADDING, 0);
    auto *magnetErrorBanner = new Banner(Banner::Tone::Danger, Banner::Variant::Soft, m_magnetError);
    magnetErrorBanner->setCompact(true);
    magnetErrorBanner->setTitle(tr("This magnet link is incomplete"));
    magnetErrorBanner->setText(tr("It should start with magnet:?xt=urn:btih: followed by the hash. Copy the link again."));
    magnetErrorLayout->addWidget(magnetErrorBanner);
    m_magnetError->hide();
    layout->addWidget(m_magnetError);

    layout->addWidget(createFilterRow());
    layout->addWidget(createSelectionBar());
    layout->addWidget(createMainArea(), 1);

    m_toast = new ToastWidget(this);
    m_dropOverlay = new DropOverlay(this);
    createFloatingButton();

    createShortcuts();
    connectViews();
    connectHelpers();
    loadState();
    refresh();
    refreshSpeedLine();
    // The first focus goes to the list, not to the search box: typing there would filter at once.
    ((m_view == VIEW_TABLE) ? static_cast<QWidget *>(m_tableView) : static_cast<QWidget *>(m_listView))->setFocus(Qt::OtherFocusReason);

    if (initialState == WindowState::Normal)
        activate();
    else if (initialState == WindowState::Minimized)
        showMinimized();
}

MinimalWindow::~MinimalWindow()
{
    delete m_miniWindow;
}

void MinimalWindow::activate()
{
    if (m_miniWindow->isVisible())
        m_miniWindow->hide();

    if (isMinimized())
        showNormal();
    else
        show();
    raise();
    activateWindow();
}

void MinimalWindow::cleanup()
{
    if (m_isCleanedUp)
        return;
    m_isCleanedUp = true;

    saveState();
    m_speedHistory->save();
    m_refreshTimer->stop();
    m_noticeTimer->stop();
    m_tray->cleanup();
    m_miniWindow->cleanup();
    m_miniWindow->hide();
}

void MinimalWindow::addTorrentSources(const QStringList &sources)
{
    if (sources.isEmpty())
        return;

    activate();
    m_adder->addFromOutside(sources);
}

bool MinimalWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (((watched == m_listColumn) && (event->type() == QEvent::Resize))
        || ((watched == m_card) && (event->type() == QEvent::Move)))
    {
        updateListPadding();
    }
    return QWidget::eventFilter(watched, event);
}

void MinimalWindow::closeEvent(QCloseEvent *event)
{
    if (!m_forceExit && m_tray->isAvailable() && Preferences::instance()->closeToTray())
    {
        // The X button hides the window; the tray icon keeps the program running.
        event->ignore();
        saveState();
        QMetaObject::invokeMethod(this, &QWidget::hide, Qt::QueuedConnection);
        m_tray->notifyStillRunning();
        return;
    }

    saveState();
    event->accept();
    qApp->exit();
}

void MinimalWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrangeRows();
    m_dropOverlay->setGeometry(rect());
}

void MinimalWindow::dragEnterEvent(QDragEnterEvent *event)
{
    const QStringList sources = sourcesFromMimeData(event->mimeData());
    if (sources.isEmpty())
    {
        const Path shareable = shareableFromMimeData(event->mimeData());
        if (shareable.isEmpty())
        {
            event->ignore();
            return;
        }

        const bool isFolder = QFileInfo(shareable.data()).isDir();
        m_dropOverlay->setTexts((isFolder ? tr("Drop to share this folder") : tr("Drop to share this file"))
                , tr("sTorrent makes a torrent of it. You get a magnet link to send."));
        m_dropOverlay->setGeometry(rect());
        m_dropOverlay->raise();
        m_dropOverlay->show();
        event->acceptProposedAction();
        return;
    }

    if (sources.size() == 1)
    {
        m_dropOverlay->setTexts(tr("Drop to add this torrent"), tr("You choose the folder and the files next."));
    }
    else
    {
        m_dropOverlay->setTexts(tr("Drop to add %1 torrents").arg(sources.size())
                , tr("They start at once and save to %1.").arg(nativePath(BitTorrent::Session::instance()->savePath())));
    }
    m_dropOverlay->setGeometry(rect());
    m_dropOverlay->raise();
    m_dropOverlay->show();
    event->acceptProposedAction();
}

void MinimalWindow::dragMoveEvent(QDragMoveEvent *event)
{
    if (m_dropOverlay->isVisible())
        event->acceptProposedAction();
    else
        event->ignore();
}

void MinimalWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    m_dropOverlay->hide();
    QWidget::dragLeaveEvent(event);
}

void MinimalWindow::dropEvent(QDropEvent *event)
{
    m_dropOverlay->hide();
    const QStringList sources = sourcesFromMimeData(event->mimeData());
    if (sources.isEmpty())
    {
        const Path shareable = shareableFromMimeData(event->mimeData());
        if (shareable.isEmpty())
        {
            event->ignore();
            return;
        }

        event->acceptProposedAction();
        QMetaObject::invokeMethod(this, [this, shareable]() { shareSource(shareable); }, Qt::QueuedConnection);
        return;
    }

    event->acceptProposedAction();
    // The drop event must return before a dialog opens, or the source program stays blocked.
    QMetaObject::invokeMethod(this, [this, sources]() { m_adder->addFromOutside(sources); }, Qt::QueuedConnection);
}

QWidget *MinimalWindow::createHeader()
{
    auto *header = new QWidget(this);
    auto *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(WINDOW_PADDING, 12, WINDOW_PADDING, 12);
    headerLayout->setSpacing(12);

    m_headerTopRow = new QHBoxLayout;
    m_headerTopRow->setSpacing(12);
    headerLayout->addLayout(m_headerTopRow);

    auto *secondRowHolder = new QWidget(header);
    m_headerSecondRow = new QHBoxLayout(secondRowHolder);
    m_headerSecondRow->setContentsMargins(0, 0, 0, 0);
    m_headerSecondRow->setSpacing(12);
    secondRowHolder->hide();
    headerLayout->addWidget(secondRowHolder);

    m_logoLabel = new QLabel(header);
    m_logoLabel->setPixmap(QIcon(u":/icons/qbittorrent.svg"_s).pixmap(QSize(LOGO_SIZE, LOGO_SIZE)));
    m_logoLabel->setFixedSize(LOGO_SIZE, LOGO_SIZE);
    m_logoLabel->setAccessibleName(u"sTorrent"_s);
    m_titleLabel = new ThemedLabel(u"sTorrent"_s, MinimalTheme::FontRole::Title, MinimalTheme::Foreground, header);

    m_searchField = new SearchField(header);
    m_searchField->setPlaceholderText(tr("Search torrents and files, or paste a magnet link"));
    m_searchField->setAccessibleName(tr("Search torrents and files, or paste a magnet link"));
    m_searchField->setMinimumWidth(160);
    connect(m_searchField, &QLineEdit::textChanged, this, &MinimalWindow::handleSearchTextChanged);
    connect(m_searchField, &QLineEdit::returnPressed, this, [this]()
    {
        const QString text = m_searchField->text().trimmed();
        if (!MinimalUtils::isFullMagnetLink(text))
            return;

        m_adder->addNow({text});
        m_searchField->clear();
    });

    m_viewSwitch = new SegmentedControl(SegmentedControl::Variant::Segments, header);
    m_viewSwitch->setAccessibleName(tr("View"));
    m_viewSwitch->addOption(VIEW_LIST, tr("List"));
    m_viewSwitch->addOption(VIEW_TABLE, tr("Table"));
    connect(m_viewSwitch, &SegmentedControl::valueChanged, this, [this](const QVariant &value)
    {
        setView(value.toString());
    });

    m_moreButton = new IconButton(MinimalTheme::Icon::More, tr("More"), header);
    connect(m_moreButton, &QAbstractButton::clicked, this, &MinimalWindow::showMoreMenu);

    return header;
}

QWidget *MinimalWindow::createMagnetStrip()
{
    m_magnetStrip = new TokenPanel(MinimalTheme::BrandSoft, this);
    auto *layout = new QHBoxLayout(m_magnetStrip);
    layout->setContentsMargins(WINDOW_PADDING, 10, WINDOW_PADDING, 10);
    layout->setSpacing(8);

    auto *label = new ThemedLabel(tr("Magnet link found. Add it to your downloads?"), MinimalTheme::FontRole::BodyMedium
            , MinimalTheme::Foreground, m_magnetStrip);
    layout->addWidget(label, 1);

    auto *addNowButton = new PillButton(tr("Add now"), PillButton::Variant::Brand, m_magnetStrip);
    addNowButton->setSize(PillButton::Size::Small);
    addNowButton->setLeadingIcon(MinimalTheme::Icon::Plus);
    connect(addNowButton, &QAbstractButton::clicked, this, [this]()
    {
        const QString link = m_searchField->text().trimmed();
        m_searchField->clear();
        m_adder->addNow({link});
    });
    layout->addWidget(addNowButton);

    auto *chooseButton = new PillButton(tr("Choose files first"), PillButton::Variant::Outline, m_magnetStrip);
    chooseButton->setSize(PillButton::Size::Small);
    connect(chooseButton, &QAbstractButton::clicked, this, [this]()
    {
        const QString link = m_searchField->text().trimmed();
        m_searchField->clear();
        m_adder->showAddDialog(link);
    });
    layout->addWidget(chooseButton);

    m_magnetStrip->hide();
    return m_magnetStrip;
}

QWidget *MinimalWindow::createFilterRow()
{
    auto *row = new QWidget(this);
    auto *rowLayout = new QVBoxLayout(row);
    rowLayout->setContentsMargins(WINDOW_PADDING, 12, WINDOW_PADDING, 12);
    rowLayout->setSpacing(8);

    m_filterTopRow = new QHBoxLayout;
    m_filterTopRow->setSpacing(8);
    rowLayout->addLayout(m_filterTopRow);

    auto *secondRowHolder = new QWidget(row);
    m_filterSecondRow = new QHBoxLayout(secondRowHolder);
    m_filterSecondRow->setContentsMargins(0, 0, 0, 0);
    m_filterSecondRow->setSpacing(8);
    secondRowHolder->hide();
    rowLayout->addWidget(secondRowHolder);

    m_chipStrip = new ChipStrip(row);
    const QList<MinimalUtils::FilterGroup> groups {MinimalUtils::FilterGroup::All, MinimalUtils::FilterGroup::Downloading
            , MinimalUtils::FilterGroup::Seeding, MinimalUtils::FilterGroup::Paused, MinimalUtils::FilterGroup::Errors};
    for (const MinimalUtils::FilterGroup group : groups)
    {
        auto *chip = new FilterChip(MinimalUtils::filterLabel(group), m_chipStrip);
        chip->setIconType(filterIcon(group));
        chip->setProperty("filterGroup", static_cast<int>(group));
        connect(chip, &QAbstractButton::clicked, this, [this, group]()
        {
            m_model->setFilterGroup(group);
            refresh();
        });
        m_chipStrip->addChip(chip);
        m_chips.append(chip);
    }

    m_speedLabel = new ThemedLabel({}, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, row);
    m_speedLabel->setFontRole(MinimalTheme::FontRole::Small, true);
    m_speedLabel->setToolTip(tr("Download and upload speed of all torrents"));

    m_sortButton = new IconButton(MinimalTheme::Icon::ArrowsUpDown, tr("Sort"), row);
    m_sortButton->setSize(IconButton::Size::Small);
    connect(m_sortButton, &QAbstractButton::clicked, this, &MinimalWindow::showSortMenu);

    return row;
}

QWidget *MinimalWindow::createSelectionBar()
{
    m_selectionBar = new QWidget(this);
    auto *holderLayout = new QVBoxLayout(m_selectionBar);
    holderLayout->setContentsMargins(WINDOW_PADDING, 0, WINDOW_PADDING, 12);

    auto *bar = new CardFrame(14, m_selectionBar);
    bar->setFillToken(MinimalTheme::Secondary);
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(16, 8, 8, 8);
    layout->setSpacing(8);

    m_selectionLabel = new ThemedLabel({}, MinimalTheme::FontRole::BodyMedium, MinimalTheme::Foreground, bar);
    layout->addWidget(m_selectionLabel, 1);

    auto *pauseButton = new PillButton(tr("Pause"), PillButton::Variant::Outline, bar);
    pauseButton->setSize(PillButton::Size::Small);
    pauseButton->setLeadingIcon(MinimalTheme::Icon::Pause);
    connect(pauseButton, &QAbstractButton::clicked, this, [this]() { pauseTorrents(m_model->pickedTorrents(), true); });
    layout->addWidget(pauseButton);

    auto *resumeButton = new PillButton(tr("Resume"), PillButton::Variant::Outline, bar);
    resumeButton->setSize(PillButton::Size::Small);
    resumeButton->setLeadingIcon(MinimalTheme::Icon::Play);
    connect(resumeButton, &QAbstractButton::clicked, this, [this]() { resumeTorrents(m_model->pickedTorrents(), true); });
    layout->addWidget(resumeButton);

    auto *removeButton = new PillButton(tr("Remove"), PillButton::Variant::Outline, bar);
    removeButton->setSize(PillButton::Size::Small);
    removeButton->setLeadingIcon(MinimalTheme::Icon::Trash);
    removeButton->setDanger(true);
    connect(removeButton, &QAbstractButton::clicked, this, [this]() { removeTorrents(m_model->pickedTorrents()); });
    layout->addWidget(removeButton);

    auto *clearButton = new PillButton(tr("Clear selection"), PillButton::Variant::Ghost, bar);
    clearButton->setSize(PillButton::Size::Small);
    connect(clearButton, &QAbstractButton::clicked, m_model, &MinimalFilterModel::clearPicked);
    layout->addWidget(clearButton);

    holderLayout->addWidget(bar);
    m_selectionBar->hide();
    return m_selectionBar;
}

QWidget *MinimalWindow::createMainArea()
{
    auto *area = new QWidget(this);
    auto *areaLayout = new QHBoxLayout(area);
    areaLayout->setContentsMargins(WINDOW_PADDING, 0, WINDOW_PADDING, WINDOW_PADDING);

    m_splitter = new QSplitter(Qt::Horizontal, area);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->setHandleWidth(WINDOW_PADDING);
    m_splitter->setStyleSheet(u"QSplitter::handle { background: transparent; image: none; }"_s);
    areaLayout->addWidget(m_splitter);

    // left: notice, the card with the list or the table, or an empty state
    auto *column = new QWidget(m_splitter);
    m_listColumn = column;
    column->installEventFilter(this);
    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 0, 0, 0);
    columnLayout->setSpacing(12);

    m_notice = new Banner(Banner::Tone::Info, Banner::Variant::Soft, column);
    m_notice->hide();
    connect(m_notice, &Banner::primaryActionTriggered, this, &MinimalWindow::handleNoticePrimaryAction);
    connect(m_notice, &Banner::secondaryActionTriggered, this, &MinimalWindow::handleNoticeSecondaryAction);
    columnLayout->addWidget(m_notice);

    m_card = new CardFrame(18, column);
    auto *cardLayout = new QVBoxLayout(m_card);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    cardLayout->setSpacing(0);
    m_listView = new TorrentListView(m_model, m_card);
    m_tableView = new TorrentTableView(m_model, m_card);
    cardLayout->addWidget(m_listView);
    cardLayout->addWidget(m_tableView);
    columnLayout->addWidget(m_card);
    m_card->installEventFilter(this);

    // The "+" button is the only call to action of the empty list.
    m_noTorrentsState = new EmptyState(MinimalTheme::Icon::Download, tr("No torrents yet")
            , tr("Click + to add a torrent or share your own files. You can also paste a magnet link in the search box, or drop .torrent files here.")
            , column);
    m_noTorrentsState->hide();
    columnLayout->addWidget(m_noTorrentsState);

    m_noMatchState = new EmptyState(MinimalTheme::Icon::Search, tr("Nothing matches")
            , tr("No torrent or file name contains what you typed. Try fewer letters, or show all torrents.")
            , column);
    m_noMatchState->setPrimaryAction(tr("Clear search and filters"));
    connect(m_noMatchState, &EmptyState::primaryActionTriggered, this, &MinimalWindow::clearSearchAndFilters);
    m_noMatchState->hide();
    columnLayout->addWidget(m_noMatchState);

    columnLayout->addStretch(1);

    // right: the details pane, as tall as the list column
    m_detailsHolder = new QWidget(m_splitter);
    m_detailsHolder->setMinimumWidth(DETAILS_MIN_WIDTH);
    m_detailsHolder->setMaximumWidth(DETAILS_MAX_WIDTH);
    auto *detailsLayout = new QVBoxLayout(m_detailsHolder);
    detailsLayout->setContentsMargins(0, 0, 0, 0);
    m_details = new DetailsPane(m_speedHistory, m_detailsHolder);
    detailsLayout->addWidget(m_details);
    m_detailsHolder->hide();

    m_splitter->addWidget(column);
    m_splitter->addWidget(m_detailsHolder);
    m_splitter->setStretchFactor(0, 1);
    m_splitter->setStretchFactor(1, 0);
    connect(m_splitter, &QSplitter::splitterMoved, this, [this]()
    {
        if (m_detailsHolder->isVisible())
            m_storeDetailsWidth = m_detailsHolder->width();
    });

    return area;
}

void MinimalWindow::createFloatingButton()
{
    m_addButton = new FloatingActionButton(tr("Add or share"), this);
    m_addButton->setAnchor(m_listColumn, FLOATING_BUTTON_MARGIN);

    // From the top down; "Add torrent", the main action, is next to the button.
    m_speedDial = new SpeedDial(m_addButton, this);
    connect(m_speedDial->addAction(tr("Share a folder"), MinimalTheme::Icon::Folder), &QAbstractButton::clicked
            , this, &MinimalWindow::shareFolder);
    connect(m_speedDial->addAction(tr("Share a file"), MinimalTheme::Icon::File), &QAbstractButton::clicked
            , this, &MinimalWindow::shareFile);
    connect(m_speedDial->addAction(tr("Add torrent"), MinimalTheme::Icon::Plus, true), &QAbstractButton::clicked
            , this, [this]() { m_adder->showAddDialog(); });

    m_addButton->raise();
}

void MinimalWindow::createShortcuts()
{
    const auto addShortcut = [this](const QKeySequence &keys, const auto &handler)
    {
        auto *shortcut = new QShortcut(keys, this);
        connect(shortcut, &QShortcut::activated, this, handler);
    };

    addShortcut((Qt::CTRL | Qt::Key_F), [this]()
    {
        m_searchField->setFocus(Qt::ShortcutFocusReason);
        m_searchField->selectAll();
    });
    addShortcut((Qt::CTRL | Qt::Key_N), [this]() { m_adder->showAddDialog(); });
    addShortcut((Qt::CTRL | Qt::Key_O), [this]() { m_adder->openFiles(); });
    addShortcut((Qt::CTRL | Qt::Key_A), [this]() { m_model->pickAllShown(); });
    addShortcut((Qt::CTRL | Qt::Key_M), [this]() { showMiniView(); });
    addShortcut((Qt::CTRL | Qt::Key_Comma), [this]() { showSettings(); });
    addShortcut((Qt::CTRL | Qt::Key_Q), [this]() { exitApplication(); });
    addShortcut(Qt::Key_Escape, [this]() { handleEscape(); });
    addShortcut(QKeySequence::Paste, [this]() { pasteFromClipboard(); });
}

void MinimalWindow::connectViews()
{
    connect(m_listView, &TorrentListView::openRequested, this, &MinimalWindow::toggleDetails);
    connect(m_listView, &TorrentListView::toggleRequested, this, [this](BitTorrent::Torrent *torrent)
    {
        toggleTorrents({torrent});
    });
    connect(m_listView, &TorrentListView::menuRequested, this, &MinimalWindow::showTorrentMenu);
    connect(m_listView, &TorrentListView::toggleSelectionRequested, this, [this](BitTorrent::Torrent *focusedTorrent)
    {
        toggleTorrents(selectionOr(focusedTorrent));
    });
    connect(m_listView, &TorrentListView::removeSelectionRequested, this, [this](BitTorrent::Torrent *focusedTorrent)
    {
        removeTorrents(selectionOr(focusedTorrent));
    });

    connect(m_tableView, &TorrentTableView::openRequested, this, &MinimalWindow::toggleDetails);
    connect(m_tableView, &TorrentTableView::menuRequested, this, &MinimalWindow::showTorrentMenu);
    connect(m_tableView, &TorrentTableView::toggleSelectionRequested, this, [this](BitTorrent::Torrent *focusedTorrent)
    {
        toggleTorrents(selectionOr(focusedTorrent));
    });
    connect(m_tableView, &TorrentTableView::removeSelectionRequested, this, [this](BitTorrent::Torrent *focusedTorrent)
    {
        removeTorrents(selectionOr(focusedTorrent));
    });
    connect(m_tableView, &TorrentTableView::sortColumnClicked, this, [this](const int column)
    {
        MinimalUtils::SortField field {};
        if (!MinimalFilterModel::sortFieldOfColumn(column, field))
            return;

        // The first click on a heading sorts in the usual order of the field, the next one reverses it.
        if (field == m_model->sortField())
            setSorting(field, ((m_model->sortingOrder() == Qt::AscendingOrder) ? Qt::DescendingOrder : Qt::AscendingOrder));
        else
            setSorting(field, MinimalUtils::defaultOrder(field));
    });

    connect(m_model, &QAbstractItemModel::rowsInserted, this, &MinimalWindow::scheduleRefresh);
    connect(m_model, &QAbstractItemModel::rowsRemoved, this, &MinimalWindow::scheduleRefresh);
    connect(m_model, &QAbstractItemModel::modelReset, this, &MinimalWindow::scheduleRefresh);
    connect(m_model, &QAbstractItemModel::layoutChanged, this, &MinimalWindow::scheduleRefresh);
    connect(m_model, &QAbstractItemModel::dataChanged, this, &MinimalWindow::scheduleRefresh);
    connect(m_model, &MinimalFilterModel::pickedChanged, this, &MinimalWindow::scheduleRefresh);
    // Torrents that are filtered out change the counts on the chips too.
    connect(m_model->sourceModel(), &QAbstractItemModel::dataChanged, this, &MinimalWindow::scheduleRefresh);
    connect(m_model->sourceModel(), &QAbstractItemModel::rowsInserted, this, &MinimalWindow::scheduleRefresh);
    connect(m_model->sourceModel(), &QAbstractItemModel::rowsRemoved, this, &MinimalWindow::scheduleRefresh);
}

void MinimalWindow::connectHelpers()
{
    const BitTorrent::Session *session = BitTorrent::Session::instance();
    connect(session, &BitTorrent::Session::statsUpdated, this, &MinimalWindow::refreshSpeedLine);
    connect(session, &BitTorrent::Session::torrentAdded, this, [this](BitTorrent::Torrent *torrent)
    {
        if (m_openNextAdded && m_openNextAddedClock.isValid() && (m_openNextAddedClock.elapsed() < OPEN_ADDED_WINDOW))
        {
            m_openNextAdded = false;
            m_lastAddedClock.invalidate();
            // The model learns about the torrent from the same signal; wait until it has the row.
            QTimer::singleShot(0, this, [this, id = torrent->id()]()
            {
                if (BitTorrent::Torrent *added = BitTorrent::Session::instance()->getTorrent(id))
                    revealTorrent(added);
            });
            return;
        }

        m_lastAddedID = torrent->id();
        m_lastAddedClock.start();
    });
    connect(session, &BitTorrent::Session::torrentAboutToBeRemoved, this, [this](BitTorrent::Torrent *torrent)
    {
        if (torrent == m_model->openTorrent())
            closeDetails();
        if ((m_noticeKind != NoticeKind::None) && (torrent->id() == m_noticeTorrentID))
            hideNotice();
    });

    // adding torrents
    connect(m_adder, &TorrentAdder::added, this, [this](const int count, const QString &savePath)
    {
        if (m_noticeKind == NoticeKind::AddFailed)
            hideNotice();
        showToast(MinimalUtils::addedToastTitle(count), MinimalUtils::addedToastText(savePath));
        if (count != 1)
            return;

        // "The new torrent opens in the details pane." The engine may report the new torrent
        // just before or some time after the adder does.
        if (m_lastAddedClock.isValid() && (m_lastAddedClock.elapsed() < 1000))
        {
            m_lastAddedClock.invalidate();
            if (BitTorrent::Torrent *torrent = BitTorrent::Session::instance()->getTorrent(m_lastAddedID))
            {
                revealTorrent(torrent);
                return;
            }
        }
        m_openNextAdded = true;
        m_openNextAddedClock.start();
    });
    connect(m_adder, &TorrentAdder::failed, this
            , [this](const int failedCount, const int totalCount, const QString &firstName, const QString &reason)
    {
        QString title;
        QString text;
        if (totalCount <= 1)
        {
            title = tr("The torrent could not be added");
            text = tr("%1 is damaged or is not a torrent file.").arg(firstName);
        }
        else
        {
            title = tr("%1 of %2 files could not be added").arg(failedCount).arg(totalCount);
            const int addedCount = totalCount - failedCount;
            if (failedCount == 1)
                text = tr("%1 is damaged or is not a torrent file.").arg(firstName);
            else
                text = tr("%1 and %2 more are damaged or are not torrent files.").arg(firstName).arg(failedCount - 1);

            if (addedCount == 1)
                text += u' ' + tr("The other one was added.");
            else if (addedCount > 1)
                text += u' ' + tr("The other %1 were added.").arg(addedCount);
        }
        if (!reason.isEmpty())
            text += u" (%1)"_s.arg(reason);

        m_notice->setTone(Banner::Tone::Danger);
        showNotice(NoticeKind::AddFailed, title, text, {}, tr("Close"));
    });
    connect(m_adder, &TorrentAdder::duplicate, this, [this](const BitTorrent::TorrentID &id)
    {
        m_noticeTorrentID = id;
        m_notice->setTone(Banner::Tone::Info);
        showNotice(NoticeKind::Duplicate, tr("You already have this torrent")
                , tr("Nothing was added twice. New trackers from the link were added to it.")
                , tr("Show it"), tr("Close"));
    });
    connect(m_adder, &TorrentAdder::notEnoughSpace, this
            , [this](const BitTorrent::TorrentID &id, const qint64 neededBytes, const qint64 freeBytes, const QString &volume)
    {
        m_noticeTorrentID = id;
        m_notice->setTone(Banner::Tone::Warning);
        showNotice(NoticeKind::NotEnoughSpace, tr("%1 is almost full").arg(volume)
                , tr("This torrent needs %1 and %2 has %3 free. It is paused until there is room.")
                    .arg(MinimalUtils::formatSize(neededBytes), volume, MinimalUtils::formatSize(freeBytes))
                , tr("Save somewhere else"), tr("Choose fewer files"));
    });

    // details pane
    connect(m_details, &DetailsPane::closeRequested, this, &MinimalWindow::closeDetails);
    connect(m_details, &DetailsPane::addTrackersRequested, this, [this](BitTorrent::Torrent *torrent, const bool toAllTorrents)
    {
        addTrackers((torrent ? QList<BitTorrent::Torrent *> {torrent} : QList<BitTorrent::Torrent *> {}), toAllTorrents);
    });
    connect(m_details, &DetailsPane::toastRequested, this, &MinimalWindow::showToast);
    connect(m_details, &DetailsPane::undoToastRequested, this, [this](const QString &title, const std::function<void ()> &undo)
    {
        m_toast->showMessage(title, tr("Undo"), undo);
    });

    // tray and mini view
    connect(m_tray, &MinimalTray::openRequested, this, &MinimalWindow::activate);
    connect(m_tray, &MinimalTray::miniViewRequested, this, &MinimalWindow::showMiniView);
    connect(m_miniWindow, &MiniWindow::backToFullRequested, this, &MinimalWindow::leaveMiniView);
    connect(m_miniWindow, &MiniWindow::closeToTrayRequested, this, [this]()
    {
        if (!m_tray->isAvailable())
        {
            // Without a tray icon nothing would be left to bring the program back.
            leaveMiniView();
            return;
        }

        m_miniWindow->hide();
        m_tray->notifyStillRunning();
    });
}

void MinimalWindow::loadState()
{
    const QByteArray geometry = m_storeGeometry;
    if (geometry.isEmpty() || !restoreGeometry(geometry))
        resize(1280, 800);

    const int storedField = m_storeSortField.get(static_cast<int>(MinimalUtils::SortField::DateAdded));
    MinimalUtils::SortField field = MinimalUtils::SortField::DateAdded;
    for (const MinimalUtils::SortField known : MinimalUtils::sortFields())
    {
        if (static_cast<int>(known) == storedField)
            field = known;
    }
    const int storedOrder = m_storeSortOrder.get(-1);
    const Qt::SortOrder order = (storedOrder == Qt::AscendingOrder) ? Qt::AscendingOrder
            : ((storedOrder == Qt::DescendingOrder) ? Qt::DescendingOrder : MinimalUtils::defaultOrder(field));
    m_model->setSorting(field, order);
    setSorting(field, order);

    const QString view = m_storeView.get(VIEW_LIST);
    setView((view == VIEW_TABLE) ? VIEW_TABLE : VIEW_LIST);

    const int tab = m_storeDetailsTab.get(static_cast<int>(DetailsPane::Tab::Files));
    if ((tab >= static_cast<int>(DetailsPane::Tab::Overview)) && (tab <= static_cast<int>(DetailsPane::Tab::Trackers)))
        m_details->setCurrentTab(static_cast<DetailsPane::Tab>(tab));
}

void MinimalWindow::saveState()
{
    // The geometry of a window that was never shown is not worth keeping.
    if (testAttribute(Qt::WA_WState_Created))
        m_storeGeometry = saveGeometry();
    m_storeView = m_view;
    m_storeSortField = static_cast<int>(m_model->sortField());
    m_storeSortOrder = static_cast<int>(m_model->sortingOrder());
    m_storeDetailsTab = static_cast<int>(m_details->currentTab());
}

void MinimalWindow::scheduleRefresh()
{
    if (!m_refreshTimer->isActive())
        m_refreshTimer->start();
}

void MinimalWindow::refresh()
{
    const int total = m_model->totalCount();
    const int shown = m_model->rowCount();

    // chips
    const QList<MinimalUtils::FilterChip> chips = MinimalUtils::filterChips(m_model->allStates(), m_model->filterGroup());
    for (FilterChip *chipWidget : asConst(m_chips))
    {
        const auto group = static_cast<MinimalUtils::FilterGroup>(chipWidget->property("filterGroup").toInt());
        const auto iter = std::ranges::find_if(chips, [group](const MinimalUtils::FilterChip &chip)
        {
            return chip.group == group;
        });
        if (iter == chips.cend())
        {
            chipWidget->hide();
            continue;
        }

        chipWidget->setCount(iter->count);
        chipWidget->setChecked(iter->selected);
        chipWidget->show();
    }

    m_sortButton->setVisible(total >= 2);

    // selection bar
    const int picked = m_model->pickedCount();
    m_selectionBar->setVisible(picked > 0);
    if (picked > 0)
        m_selectionLabel->setText(MinimalUtils::selectionLabel(picked));

    // list, table or an empty state
    const bool isTable = (m_view == VIEW_TABLE);
    m_card->setVisible(shown > 0);
    m_listView->setVisible(!isTable);
    m_tableView->setVisible(isTable);
    m_noTorrentsState->setVisible(total == 0);
    m_noMatchState->setVisible((total > 0) && (shown == 0));
    // With no torrents at all the button says what it does.
    m_addButton->setExtended(total == 0);

    arrangeRows();
    updateListPadding();
}

void MinimalWindow::refreshSpeedLine()
{
    const BitTorrent::Session *session = BitTorrent::Session::instance();

    // The session needs a moment to open its ports; do not call that "no connection".
    if (session->isListening())
        m_notListeningCount = 0;
    else
        ++m_notListeningCount;
    const bool offline = (m_notListeningCount >= NOT_LISTENING_LIMIT);
    if (offline != m_offline)
    {
        m_offline = offline;
        m_offlineBanner->setVisible(offline);
        m_model->setOffline(offline);
        m_miniWindow->setOffline(offline);
    }

    const BitTorrent::SessionStatus &status = session->status();
    const QString speedLine = MinimalUtils::speedLine(status.payloadDownloadRate, status.payloadUploadRate, m_offline);
    m_speedLabel->setText(speedLine);
    m_speedLabel->setAccessibleName(MinimalUtils::spokenText(speedLine));
    arrangeRows();
}

void MinimalWindow::arrangeRows()
{
    if (!m_headerTopRow || !m_filterTopRow || !m_sortButton)
        return;

    const int available = width() - (2 * WINDOW_PADDING);

    // --- header: the search box moves to a second row when the window is narrow.
    const int headerSpacing = m_headerTopRow->spacing();
    const int buttonsWidth = LOGO_SIZE + m_titleLabel->sizeHint().width() + m_viewSwitch->sizeHint().width()
            + m_moreButton->sizeHint().width() + (3 * headerSpacing);
    const bool headerIsNarrow = (available < (buttonsWidth + headerSpacing + SEARCH_MIN_WIDTH));

    if ((headerIsNarrow != m_headerIsNarrow) || (m_headerTopRow->count() == 0))
    {
        m_headerIsNarrow = headerIsNarrow;
        // Moving the search box to another row must not take the keyboard focus away from it.
        const bool searchHadFocus = m_searchField->hasFocus();

        clearLayout(m_headerTopRow);
        clearLayout(m_headerSecondRow);
        // the logo and the name, then the search box takes all the room that is left
        m_headerTopRow->addWidget(m_logoLabel);
        m_headerTopRow->addSpacing(2);
        m_headerTopRow->addWidget(m_titleLabel);
        if (headerIsNarrow)
        {
            m_headerSecondRow->addWidget(m_searchField);
            m_headerTopRow->addStretch(1);
        }
        else
        {
            m_headerTopRow->addWidget(m_searchField, 1);
        }
        m_headerTopRow->addWidget(m_viewSwitch);
        m_headerTopRow->addWidget(m_moreButton);
        m_headerSecondRow->parentWidget()->setVisible(headerIsNarrow);

        // keyboard order follows the reading order
        if (headerIsNarrow)
        {
            setTabOrder(m_moreButton, m_searchField);
        }
        else
        {
            setTabOrder(m_searchField, m_viewSwitch);
            setTabOrder(m_viewSwitch, m_moreButton);
        }

        if (searchHadFocus)
            m_searchField->setFocus(Qt::OtherFocusReason);
    }

    // --- filter row: the chips scroll sideways when they do not fit. The speed line moves to a second row then.
    const int filterSpacing = m_filterTopRow->spacing();
    const bool sortIsShown = !m_sortButton->isHidden();
    const int rightWidth = m_speedLabel->sizeHint().width()
            + (sortIsShown ? (m_sortButton->sizeHint().width() + filterSpacing) : 0);
    const bool filterIsNarrow = (available < (m_chipStrip->chipsWidth() + 24 + rightWidth));

    if ((filterIsNarrow != m_filterIsNarrow) || (m_filterTopRow->count() == 0))
    {
        m_filterIsNarrow = filterIsNarrow;

        clearLayout(m_filterTopRow);
        clearLayout(m_filterSecondRow);
        m_filterTopRow->addWidget(m_chipStrip, 1);
        if (filterIsNarrow)
        {
            m_filterSecondRow->addWidget(m_speedLabel);
            m_filterSecondRow->addStretch(1);
        }
        else
        {
            m_filterTopRow->addWidget(m_speedLabel);
        }
        m_filterTopRow->addWidget(m_sortButton);
        m_filterSecondRow->parentWidget()->setVisible(filterIsNarrow);
    }
}

void MinimalWindow::updateListPadding()
{
    if (!m_listColumn || !m_card)
        return;

    // The "+" button floats over the bottom of the list column. When the card reaches down there, the
    // card gets room under the list, so that the button never covers the last row.
    const int cardBorder = 1;
    const QWidget *view = (m_view == VIEW_TABLE) ? static_cast<QWidget *>(m_tableView) : static_cast<QWidget *>(m_listView);
    const int available = m_listColumn->height() - m_card->y();
    const bool reachesButton = ((view->sizeHint().height() + (2 * cardBorder) + LIST_BOTTOM_PADDING) > available);
    const int bottom = cardBorder + (reachesButton ? LIST_BOTTOM_PADDING : 0);
    QLayout *cardLayout = m_card->layout();
    if (cardLayout->contentsMargins().bottom() != bottom)
        cardLayout->setContentsMargins(cardBorder, cardBorder, cardBorder, bottom);
}

void MinimalWindow::setView(const QString &view)
{
    m_view = (view == VIEW_TABLE) ? VIEW_TABLE : VIEW_LIST;
    if (m_viewSwitch->currentValue().toString() != m_view)
    {
        const QSignalBlocker blocker {m_viewSwitch};
        m_viewSwitch->setCurrentValue(m_view);
    }
    m_storeView = m_view;
    refresh();
}

void MinimalWindow::setSorting(const MinimalUtils::SortField field, const Qt::SortOrder order)
{
    m_model->setSorting(field, order);

    // The button is blue and has a dot when the order is not the usual one: newest first.
    const bool isDefault = (field == MinimalUtils::SortField::DateAdded) && (order == Qt::DescendingOrder);
    m_sortButton->setLabel(tr("Sort: %1, %2").arg(MinimalUtils::fieldLabel(field), MinimalUtils::orderButtonText(field, order).toLower()));
    m_sortButton->setColorToken(isDefault ? MinimalTheme::Foreground : MinimalTheme::Brand);
    m_sortButton->setDotVisible(!isDefault);
    m_tableView->showSortIndicator(MinimalFilterModel::columnOfSortField(field), order);

    m_storeSortField = static_cast<int>(field);
    m_storeSortOrder = static_cast<int>(order);
    arrangeRows();
}

void MinimalWindow::showSortMenu()
{
    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setAccessibleName(tr("Sort torrents by"));

    const MinimalUtils::SortField currentField = m_model->sortField();
    QList<MinimalMenu::Choice> fields;
    for (const MinimalUtils::SortField field : MinimalUtils::sortFields())
        fields.append({static_cast<int>(field), MinimalUtils::fieldLabel(field), sortFieldIcon(field)});
    const QActionGroup *fieldGroup = menu->addChoiceGroup(fields, static_cast<int>(currentField));
    connect(fieldGroup, &QActionGroup::triggered, this, [this](const QAction *action)
    {
        const auto field = static_cast<MinimalUtils::SortField>(action->data().toInt());
        if (field != m_model->sortField())
            setSorting(field, MinimalUtils::defaultOrder(field));
    });

    menu->addSeparator();
    const QActionGroup *orderGroup = menu->addChoiceGroup(
        {
            {static_cast<int>(Qt::DescendingOrder), MinimalUtils::orderButtonText(currentField, Qt::DescendingOrder), MinimalTheme::Icon::ArrowDown},
            {static_cast<int>(Qt::AscendingOrder), MinimalUtils::orderButtonText(currentField, Qt::AscendingOrder), MinimalTheme::Icon::ArrowUp}
        }, static_cast<int>(m_model->sortingOrder()));
    connect(orderGroup, &QActionGroup::triggered, this, [this](const QAction *action)
    {
        setSorting(m_model->sortField(), static_cast<Qt::SortOrder>(action->data().toInt()));
    });

    const QPoint bottomRight = m_sortButton->mapToGlobal(QPoint(m_sortButton->width(), (m_sortButton->height() + 4)));
    menu->popup(QPoint((bottomRight.x() - menu->sizeHint().width()), bottomRight.y()));
}

void MinimalWindow::handleSearchTextChanged(const QString &text)
{
    const QString trimmed = text.trimmed();
    m_magnetStrip->setVisible(MinimalUtils::isFullMagnetLink(trimmed));
    m_magnetError->setVisible(MinimalUtils::isIncompleteMagnetLink(trimmed));
    // A magnet link in the box does not filter; MinimalUtils::matchTorrent() takes care of that.
    m_model->setSearchText(trimmed);
    refresh();
}

void MinimalWindow::clearSearchAndFilters()
{
    m_searchField->clear();
    m_model->setFilterGroup(MinimalUtils::FilterGroup::All);
    refresh();
}

void MinimalWindow::showToast(const QString &title, const QString &text)
{
    m_toast->showMessage(title, text);
}

void MinimalWindow::openDetails(BitTorrent::Torrent *torrent)
{
    if (!torrent)
    {
        closeDetails();
        return;
    }

    m_model->setOpenTorrent(torrent);
    m_details->setTorrent(torrent);
    m_speedHistory->setWatchedTorrent(torrent->id());

    if (m_detailsHolder->isHidden())
    {
        m_detailsHolder->show();
        const int paneWidth = std::clamp(m_storeDetailsWidth.get(380), DETAILS_MIN_WIDTH, DETAILS_MAX_WIDTH);
        const int total = m_splitter->width() - m_splitter->handleWidth();
        m_splitter->setSizes({std::max(0, (total - paneWidth)), paneWidth});
    }
}

void MinimalWindow::toggleDetails(BitTorrent::Torrent *torrent)
{
    if (torrent && (torrent == m_model->openTorrent()))
        closeDetails();
    else
        openDetails(torrent);
}

void MinimalWindow::closeDetails()
{
    if (m_detailsHolder->isHidden() && !m_model->openTorrent())
        return;

    m_storeDetailsTab = static_cast<int>(m_details->currentTab());
    m_model->setOpenTorrent(nullptr);
    m_detailsHolder->hide();
    m_details->setTorrent(nullptr);
    m_speedHistory->setWatchedTorrent({});
}

void MinimalWindow::revealTorrent(BitTorrent::Torrent *torrent)
{
    if (!torrent)
        return;

    if (!m_model->indexOf(torrent).isValid())
        clearSearchAndFilters();

    const QModelIndex index = m_model->indexOf(torrent);
    if (index.isValid())
    {
        m_listView->setCurrentIndex(index);
        m_listView->scrollTo(index);
        m_tableView->setCurrentIndex(index);
        m_tableView->scrollTo(index);
    }
    openDetails(torrent);
}

QList<BitTorrent::Torrent *> MinimalWindow::selectionOr(BitTorrent::Torrent *focusedTorrent) const
{
    if (m_model->pickedCount() > 0)
        return m_model->pickedTorrents();
    if (focusedTorrent)
        return {focusedTorrent};
    return {};
}

void MinimalWindow::pauseTorrents(const QList<BitTorrent::Torrent *> &torrents, const bool withToast)
{
    if (torrents.isEmpty())
        return;

    for (BitTorrent::Torrent *torrent : torrents)
        torrent->stop();
    if (withToast)
        showToast(MinimalUtils::pausedToastTitle(torrents.size()));
}

void MinimalWindow::resumeTorrents(const QList<BitTorrent::Torrent *> &torrents, const bool withToast)
{
    if (torrents.isEmpty())
        return;

    for (BitTorrent::Torrent *torrent : torrents)
        torrent->start();
    if (withToast)
        showToast(MinimalUtils::resumedToastTitle(torrents.size()));
}

void MinimalWindow::toggleTorrents(const QList<BitTorrent::Torrent *> &torrents)
{
    if (torrents.isEmpty())
        return;

    // Like the row button: when anything runs, pause; otherwise resume.
    const bool anyRunning = std::ranges::any_of(torrents, [](const BitTorrent::Torrent *torrent)
    {
        return MinimalUtils::isRunning(MinimalUtils::simpleState(torrent->state()));
    });
    const bool withToast = (torrents.size() > 1);
    if (anyRunning)
        pauseTorrents(torrents, withToast);
    else
        resumeTorrents(torrents, withToast);
}

void MinimalWindow::removeTorrents(const QList<BitTorrent::Torrent *> &torrents)
{
    if (torrents.isEmpty())
        return;

    auto *dialog = new MinimalRemoveDialog(torrents, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &MinimalRemoveDialog::removed, this, [this](const int count, const bool filesDeleted)
    {
        showToast(MinimalUtils::removedToastTitle(count), MinimalUtils::removedToastText(filesDeleted));
    });
    dialog->open();
}

void MinimalWindow::openTorrentFolder(BitTorrent::Torrent *torrent)
{
    if (!torrent)
        return;

    const Path contentPath = torrent->contentPath();
    const Path savePath = torrent->savePath();
    if (!contentPath.isEmpty() && contentPath.exists())
    {
        // A single file is shown selected in its folder; a folder torrent opens its own folder.
        if (torrent->filesCount() == 1)
            Utils::Gui::openFolderSelect(contentPath);
        else
            Utils::Gui::openPath(contentPath);
        showToast(tr("Folder opened"), nativePath((torrent->filesCount() == 1) ? savePath : contentPath));
    }
    else if (savePath.exists())
    {
        Utils::Gui::openPath(savePath);
        showToast(tr("Folder opened"), nativePath(savePath));
    }
    else
    {
        showToast(tr("The folder is not there"), nativePath(savePath));
    }
}

void MinimalWindow::moveTorrents(const QList<BitTorrent::Torrent *> &torrents, const bool startAfterwards)
{
    if (torrents.isEmpty())
        return;

    auto *fileDialog = new QFileDialog(this, tr("Move to another folder"), torrents.first()->savePath().data());
    fileDialog->setAttribute(Qt::WA_DeleteOnClose);
    fileDialog->setFileMode(QFileDialog::Directory);
    fileDialog->setOptions(QFileDialog::DontConfirmOverwrite | QFileDialog::ShowDirsOnly | QFileDialog::HideNameFilterDetails);
    connect(fileDialog, &QDialog::accepted, this, [this, fileDialog, startAfterwards, ids = idsOf(torrents)]()
    {
        const QStringList selected = fileDialog->selectedFiles();
        if (selected.isEmpty())
            return;

        const Path newLocation {selected.first()};
        if (!newLocation.exists())
            return;

        const QList<BitTorrent::Torrent *> stillThere = torrentsOf(ids);
        for (BitTorrent::Torrent *torrent : stillThere)
        {
            torrent->setAutoTMMEnabled(false);
            torrent->setSavePath(newLocation);
            if (startAfterwards)
                torrent->start();
        }
        if (!stillThere.isEmpty())
            showToast(tr("Moving to the new folder"), nativePath(newLocation));
    });
    fileDialog->open();
}

void MinimalWindow::addTrackers(const QList<BitTorrent::Torrent *> &torrents, const bool toAllTorrents)
{
    auto *dialog = new MinimalAddTrackersDialog(torrents, toAllTorrents, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &MinimalAddTrackersDialog::trackersAdded, this
            , [this](const int count, const bool toAll, const QString &targetName)
    {
        showToast(MinimalUtils::trackersAddedToastTitle(count), MinimalUtils::trackersAddedToastText(toAll, targetName));
    });
    dialog->open();
}

void MinimalWindow::recheckTorrents(const QList<BitTorrent::Torrent *> &torrents)
{
    if (torrents.isEmpty())
        return;

    for (BitTorrent::Torrent *torrent : torrents)
        torrent->forceRecheck();
    showToast(tr("Checking files"), ((torrents.size() == 1) ? torrents.first()->name() : tr("%1 torrents").arg(torrents.size())));
}

void MinimalWindow::askForPeers(const QList<BitTorrent::Torrent *> &torrents)
{
    int trackerCount = 0;
    int askedCount = 0;
    QString askedName;
    for (BitTorrent::Torrent *torrent : torrents)
    {
        if (!MinimalUtils::canAskForPeers(MinimalUtils::simpleState(torrent->state())))
            continue;

        trackerCount += MinimalUtils::askForPeers(torrent);
        ++askedCount;
        askedName = torrent->name();
    }
    if (askedCount == 0)
        return;

    showToast(MinimalUtils::askedForPeersToastTitle(trackerCount), ((askedCount == 1) ? askedName : tr("%1 torrents").arg(askedCount)));
}

void MinimalWindow::showTorrentMenu(BitTorrent::Torrent *torrent, const QPoint &globalPos, const bool alignEnd)
{
    if (!torrent)
        return;

    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    const QModelIndex index = m_model->indexOf(torrent);
    const bool isMany = (m_model->pickedCount() > 1) && index.isValid() && m_model->isPicked(index);
    // The torrents may be gone when an action is chosen, so the actions keep IDs.
    const QList<BitTorrent::TorrentID> ids = isMany ? idsOf(m_model->pickedTorrents()) : QList<BitTorrent::TorrentID> {torrent->id()};
    const BitTorrent::TorrentID id = torrent->id();
    const auto one = [id]() -> BitTorrent::Torrent *
    {
        return BitTorrent::Session::instance()->getTorrent(id);
    };

    if (isMany)
    {
        const int count = ids.size();
        connect(menu->addItem(MinimalUtils::pauseManyText(count), MinimalTheme::Icon::Pause), &QAction::triggered, this
                , [this, ids]() { pauseTorrents(torrentsOf(ids), true); });
        connect(menu->addItem(MinimalUtils::resumeManyText(count), MinimalTheme::Icon::Play), &QAction::triggered, this
                , [this, ids]() { resumeTorrents(torrentsOf(ids), true); });
    }
    else
    {
        const bool isRunning = MinimalUtils::isRunning(MinimalUtils::simpleState(torrent->state()));
        connect(menu->addItem((isRunning ? tr("Pause") : tr("Resume")), (isRunning ? MinimalTheme::Icon::Pause : MinimalTheme::Icon::Play))
                , &QAction::triggered, this, [this, ids, isRunning]()
        {
            if (isRunning)
                pauseTorrents(torrentsOf(ids), false);
            else
                resumeTorrents(torrentsOf(ids), false);
        });
        connect(menu->addItem(tr("Open download folder"), MinimalTheme::Icon::Folder), &QAction::triggered, this
                , [this, one]() { openTorrentFolder(one()); });
        connect(menu->addItem(tr("Copy magnet link"), MinimalTheme::Icon::Link), &QAction::triggered, this, [this, one]()
        {
            if (const BitTorrent::Torrent *current = one())
            {
                QApplication::clipboard()->setText(current->createMagnetURI());
                showToast(tr("Magnet link copied"));
            }
        });
        connect(menu->addItem(tr("Share"), MinimalTheme::Icon::Upload), &QAction::triggered, this, [this, one]()
        {
            if (const BitTorrent::Torrent *current = one())
                shareTorrent(current);
        });
        connect(menu->addItem(tr("Copy name"), MinimalTheme::Icon::Copy), &QAction::triggered, this, [this, one]()
        {
            if (const BitTorrent::Torrent *current = one())
            {
                QApplication::clipboard()->setText(current->name());
                showToast(tr("Name copied"));
            }
        });
    }

    menu->addSeparator();
    connect(menu->addItem(tr("Move to another folder"), MinimalTheme::Icon::FolderPlus), &QAction::triggered, this
            , [this, ids]() { moveTorrents(torrentsOf(ids)); });
    connect(menu->addItem(tr("Add trackers"), MinimalTheme::Icon::Plus), &QAction::triggered, this
            , [this, ids]() { addTrackers(torrentsOf(ids), false); });
    // Only a running torrent can ask. With several torrents, one running torrent is enough; the others are left alone.
    const QList<BitTorrent::Torrent *> menuTorrents = isMany ? m_model->pickedTorrents() : QList<BitTorrent::Torrent *> {torrent};
    const bool canAsk = std::ranges::any_of(menuTorrents, [](const BitTorrent::Torrent *item)
    {
        return MinimalUtils::canAskForPeers(MinimalUtils::simpleState(item->state()));
    });
    if (canAsk)
    {
        connect(menu->addItem(tr("Ask trackers for peers now"), MinimalTheme::Icon::Wifi), &QAction::triggered, this, [this, ids]() { askForPeers(torrentsOf(ids)); });
    }
    connect(menu->addItem(tr("Check files again"), MinimalTheme::Icon::Refresh), &QAction::triggered, this
            , [this, ids]() { recheckTorrents(torrentsOf(ids)); });
    menu->addSeparator();
    connect(menu->addDestructiveItem((isMany ? MinimalUtils::removeManyText(ids.size()) : tr("Remove")), MinimalTheme::Icon::Trash)
            , &QAction::triggered, this, [this, ids]() { removeTorrents(torrentsOf(ids)); });

    QPoint pos = globalPos;
    if (alignEnd)
        pos.rx() -= menu->sizeHint().width();
    menu->popup(pos);
}

void MinimalWindow::showMoreMenu()
{
    auto *menu = new MinimalMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    connect(menu->addItem(tr("Settings"), MinimalTheme::Icon::Settings, QKeySequence(Qt::CTRL | Qt::Key_Comma).toString(QKeySequence::NativeText))
            , &QAction::triggered, this, &MinimalWindow::showSettings);
    connect(menu->addItem(tr("Mini view"), MinimalTheme::Icon::MiniView, QKeySequence(Qt::CTRL | Qt::Key_M).toString(QKeySequence::NativeText))
            , &QAction::triggered, this, &MinimalWindow::showMiniView);
    menu->addSeparator();
    connect(menu->addItem(tr("Add trackers to all torrents"), MinimalTheme::Icon::Plus), &QAction::triggered, this
            , [this]() { addTrackers({}, true); });
    connect(menu->addItem(tr("Open default download folder"), MinimalTheme::Icon::Folder), &QAction::triggered, this
            , &MinimalWindow::openDefaultFolder);
    menu->addSeparator();
    connect(menu->addItem(tr("About sTorrent"), MinimalTheme::Icon::Info), &QAction::triggered, this, &MinimalWindow::showAbout);
    connect(menu->addItem(tr("Exit"), MinimalTheme::Icon::Exit), &QAction::triggered, this, &MinimalWindow::exitApplication);

    const QPoint bottomRight = m_moreButton->mapToGlobal(QPoint(m_moreButton->width(), (m_moreButton->height() + 4)));
    menu->popup(QPoint((bottomRight.x() - menu->sizeHint().width()), bottomRight.y()));
}

void MinimalWindow::showSettings()
{
    auto *dialog = new MinimalSettingsDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &MinimalSettingsDialog::saved, this, [this]() { showToast(tr("Settings saved")); });
    connect(dialog, &MinimalSettingsDialog::aboutRequested, dialog, [dialog]()
    {
        // on top of Settings, which stays open below it
        (new MinimalAboutDialog(dialog))->open();
    });
    dialog->open();
}

void MinimalWindow::shareFile()
{
    shareSource(MinimalShareDialog::chooseFile(this));
}

void MinimalWindow::shareFolder()
{
    shareSource(MinimalShareDialog::chooseFolder(this));
}

void MinimalWindow::shareSource(const Path &path)
{
    if (path.isEmpty())
        return;

    activate();
    auto *dialog = new MinimalShareDialog(path, this);
    connectShareDialog(dialog);
    dialog->open();
}

void MinimalWindow::shareTorrent(const BitTorrent::Torrent *torrent)
{
    auto *dialog = new MinimalShareDialog(torrent, this);
    connectShareDialog(dialog);
    dialog->open();
}

void MinimalWindow::connectShareDialog(MinimalShareDialog *dialog)
{
    connect(dialog, &MinimalShareDialog::notify, this, [this](const QString &title) { showToast(title); });
    connect(dialog, &MinimalShareDialog::sharingStarted, this, [this](const QString &name)
    {
        showToast(tr("Sharing started"), name);
    });
}

void MinimalWindow::showAbout()
{
    auto *dialog = new MinimalAboutDialog(this);
    dialog->open();
}

void MinimalWindow::openDefaultFolder()
{
    const Path savePath = BitTorrent::Session::instance()->savePath();
    if (!savePath.exists())
    {
        showToast(tr("The folder is not there"), nativePath(savePath));
        return;
    }

    Utils::Gui::openPath(savePath);
    showToast(tr("Folder opened"), nativePath(savePath));
}

void MinimalWindow::showMiniView()
{
    saveState();
    m_miniWindow->show();
    m_miniWindow->raise();
    m_miniWindow->activateWindow();
    hide();
}

void MinimalWindow::leaveMiniView()
{
    activate();
}

void MinimalWindow::exitApplication()
{
    // "Exit" asks nothing. Application::cleanup() calls cleanup() of this window.
    m_forceExit = true;
    saveState();
    qApp->exit();
}

void MinimalWindow::pasteFromClipboard()
{
    const QString text = QApplication::clipboard()->text().trimmed();
    if (!MinimalUtils::looksLikeMagnet(text))
        return;

    m_searchField->setText(text);
    m_searchField->setFocus(Qt::ShortcutFocusReason);
}

void MinimalWindow::handleEscape()
{
    if (m_speedDial->isOpen())
        m_speedDial->dismiss();
    else if (!m_detailsHolder->isHidden())
        closeDetails();
    else if (!m_searchField->text().isEmpty())
        m_searchField->clear();
}

void MinimalWindow::showNotice(const NoticeKind kind, const QString &title, const QString &text
        , const QString &primaryAction, const QString &secondaryAction)
{
    m_noticeKind = kind;
    m_notice->setTitle(title);
    m_notice->setText(text);
    m_notice->setPrimaryAction(primaryAction);
    m_notice->setSecondaryAction(secondaryAction);
    m_notice->show();

    // A notice with a task to do stays until it is done.
    if (kind == NoticeKind::NotEnoughSpace)
        m_noticeTimer->stop();
    else
        m_noticeTimer->start();
}

void MinimalWindow::hideNotice()
{
    m_noticeKind = NoticeKind::None;
    m_noticeTorrentID = {};
    m_noticeTimer->stop();
    m_notice->hide();
}

void MinimalWindow::handleNoticePrimaryAction()
{
    const NoticeKind kind = m_noticeKind;
    BitTorrent::Torrent *torrent = BitTorrent::Session::instance()->getTorrent(m_noticeTorrentID);
    hideNotice();
    if (!torrent)
        return;

    if (kind == NoticeKind::Duplicate)
        revealTorrent(torrent);
    else if (kind == NoticeKind::NotEnoughSpace)
        moveTorrents({torrent}, true);
}

void MinimalWindow::handleNoticeSecondaryAction()
{
    const NoticeKind kind = m_noticeKind;
    BitTorrent::Torrent *torrent = BitTorrent::Session::instance()->getTorrent(m_noticeTorrentID);
    hideNotice();

    if ((kind == NoticeKind::NotEnoughSpace) && torrent)
    {
        // "Choose fewer files"
        m_details->setCurrentTab(DetailsPane::Tab::Files);
        revealTorrent(torrent);
    }
}

Path MinimalWindow::shareableFromMimeData(const QMimeData *mimeData)
{
    if (!mimeData || !mimeData->hasUrls())
        return {};

    const QList<QUrl> urls = mimeData->urls();
    if ((urls.size() != 1) || !urls.first().isLocalFile())
        return {};

    const QString file = urls.first().toLocalFile();
    if (file.endsWith(u".torrent", Qt::CaseInsensitive) || !QFileInfo::exists(file))
        return {};

    return Path(file);
}

QStringList MinimalWindow::sourcesFromMimeData(const QMimeData *mimeData)
{
    QStringList result;
    if (!mimeData)
        return result;

    if (mimeData->hasUrls())
    {
        const QList<QUrl> urls = mimeData->urls();
        for (const QUrl &url : urls)
        {
            if (url.isLocalFile())
            {
                const QString file = url.toLocalFile();
                if (file.endsWith(u".torrent", Qt::CaseInsensitive))
                    result.append(file);
            }
            else if (url.scheme().compare(u"magnet", Qt::CaseInsensitive) == 0)
            {
                result.append(url.toString());
            }
        }
    }

    if (result.isEmpty() && mimeData->hasText())
    {
        const QStringList lines = mimeData->text().split(u'\n', Qt::SkipEmptyParts);
        for (const QString &line : lines)
        {
            const QString trimmed = line.trimmed();
            if (MinimalUtils::isFullMagnetLink(trimmed))
                result.append(trimmed);
        }
    }

    result.removeDuplicates();
    return result;
}
