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

// The pages of the widget kit: every widget of gui/minimal/widgets in its variants and states.

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QTableView>
#include <QVBoxLayout>

#include "base/global.h"
#include "gui/minimal/minimaltheme.h"
#include "gui/minimal/widgets/badge.h"
#include "gui/minimal/widgets/banner.h"
#include "gui/minimal/widgets/cardframe.h"
#include "gui/minimal/widgets/checkrow.h"
#include "gui/minimal/widgets/emptystate.h"
#include "gui/minimal/widgets/filterchip.h"
#include "gui/minimal/widgets/iconbutton.h"
#include "gui/minimal/widgets/iconwidget.h"
#include "gui/minimal/widgets/keyvaluelist.h"
#include "gui/minimal/widgets/minimaldialog.h"
#include "gui/minimal/widgets/minimalmenu.h"
#include "gui/minimal/widgets/pillbutton.h"
#include "gui/minimal/widgets/searchfield.h"
#include "gui/minimal/widgets/segmentedcontrol.h"
#include "gui/minimal/widgets/switchbutton.h"
#include "gui/minimal/widgets/themedlabel.h"
#include "gui/minimal/widgets/thinprogressbar.h"
#include "gui/minimal/widgets/toastwidget.h"
#include "gallery.h"

namespace
{
    using Icon = MinimalTheme::Icon;

    QVBoxLayout *layoutOf(QWidget *page)
    {
        return static_cast<QVBoxLayout *>(page->layout());
    }

    PillButton *pill(const QString &text, const PillButton::Variant variant, const Icon icon = Icon::None
            , const bool small = false, const bool danger = false)
    {
        auto *button = new PillButton(text, variant);
        button->setLeadingIcon(icon);
        button->setDanger(danger);
        if (small)
            button->setSize(PillButton::Size::Small);
        return button;
    }

    QWidget *pillRow(QWidget *page, const int state, const bool small = false)
    {
        // state: 0 normal, 1 hover, 2 pressed, 3 disabled
        const QList<PillButton *> buttons =
        {
            pill(u"Add torrent"_s, PillButton::Variant::Primary, Icon::Plus, small),
            pill(u"Open files"_s, PillButton::Variant::Outline, Icon::File, small),
            pill(u"Cancel"_s, PillButton::Variant::Ghost, Icon::None, small),
            pill(u"Remove"_s, PillButton::Variant::Destructive, Icon::Trash, small),
            pill(u"Add now"_s, PillButton::Variant::Brand, Icon::None, small),
            pill(u"Remove"_s, PillButton::Variant::Outline, Icon::Trash, small, true)
        };
        auto *container = new QWidget(page);
        auto *layout = new QHBoxLayout(container);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);
        for (PillButton *button : buttons)
        {
            if (state == 1)
                Gallery::hover(button);
            else if (state == 2)
                button->setDown(true);
            else if (state == 3)
                button->setEnabled(false);
            layout->addWidget(button);
        }
        layout->addStretch();
        return container;
    }

    FilterChip *chip(const QString &label, const int count, const bool selected = false, const Icon icon = Icon::None)
    {
        auto *result = new FilterChip(label);
        result->setIconType(icon);
        result->setCount(count);
        result->setChecked(selected);
        return result;
    }

    SegmentedControl *segments(const SegmentedControl::Variant variant, const QStringList &labels, const int current
            , const bool small = false)
    {
        auto *control = new SegmentedControl(variant);
        for (const QString &label : labels)
            control->addOption(label, label);
        control->setCurrentIndex(current);
        if (small)
            control->setSize(SegmentedControl::Size::Small);
        return control;
    }

    SwitchButton *switchButton(const bool on, const bool enabled = true)
    {
        auto *result = new SwitchButton(u"Start with Windows"_s);
        result->setChecked(on);
        result->setEnabled(enabled);
        return result;
    }

    const GalleryPage CONTROLS_PAGE {u"controls"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(860);
        QVBoxLayout *layout = layoutOf(page);

        layout->addWidget(Gallery::heading(u"PillButton: normal, hover, pressed, disabled, small, keyboard focus"_s, page));
        layout->addWidget(pillRow(page, 0));
        layout->addWidget(pillRow(page, 1));
        layout->addWidget(pillRow(page, 2));
        layout->addWidget(pillRow(page, 3));
        layout->addWidget(pillRow(page, 0, true));
        layout->addWidget(Gallery::row(
        {
            Gallery::focusSnapshot(pill(u"Add torrent"_s, PillButton::Variant::Primary, Icon::Plus), page),
            Gallery::focusSnapshot(pill(u"Open files"_s, PillButton::Variant::Outline, Icon::File), page),
            Gallery::focusSnapshot(pill(u"Remove"_s, PillButton::Variant::Destructive), page),
            Gallery::focusSnapshot(pill(u"Cancel"_s, PillButton::Variant::Ghost, Icon::None, true), page)
        }, page));

        layout->addWidget(Gallery::heading(u"IconButton: normal, hover, checked, danger, small, disabled, focus"_s, page));
        auto *hovered = new IconButton(Icon::Pause, u"Pause"_s);
        Gallery::hover(hovered);
        auto *checked = new IconButton(Icon::More, u"More"_s);
        checked->setCheckable(true);
        checked->setChecked(true);
        auto *danger = new IconButton(Icon::Trash, u"Remove"_s);
        danger->setDanger(true);
        auto *dangerHovered = new IconButton(Icon::Trash, u"Remove"_s);
        dangerHovered->setDanger(true);
        Gallery::hover(dangerHovered);
        auto *smallOne = new IconButton(Icon::Close, u"Close details"_s);
        smallOne->setSize(IconButton::Size::Small);
        auto *smallHovered = new IconButton(Icon::Folder, u"Open folder"_s);
        smallHovered->setSize(IconButton::Size::Small);
        Gallery::hover(smallHovered);
        auto *disabled = new IconButton(Icon::Play, u"Resume"_s);
        disabled->setEnabled(false);
        layout->addWidget(Gallery::row(
        {
            new IconButton(Icon::Settings, u"Settings"_s), new IconButton(Icon::Play, u"Resume"_s), hovered, checked, danger
            , dangerHovered, smallOne, smallHovered, disabled
            , Gallery::focusSnapshot(new IconButton(Icon::Settings, u"Settings"_s), page)
        }, page));

        layout->addWidget(Gallery::heading(u"FilterChip"_s, page));
        auto *hoveredChip = chip(u"Paused"_s, 2, false, Icon::Pause);
        Gallery::hover(hoveredChip);
        layout->addWidget(Gallery::row(
        {
            chip(u"All"_s, 12, true, Icon::List), chip(u"Downloading"_s, 3, false, Icon::Download)
            , chip(u"Seeding"_s, 6, false, Icon::ArrowUpToLine), hoveredChip, chip(u"Errors"_s, 1, false, Icon::AlertCircle)
        }, page));
        layout->addWidget(Gallery::row(
        {
            Gallery::focusSnapshot(chip(u"Seeding"_s, 6, false, Icon::ArrowUpToLine), page)
            , Gallery::focusSnapshot(chip(u"All"_s, 1204, true, Icon::List), page), chip(u"No icon"_s, 4)
        }, page));

        layout->addWidget(Gallery::heading(u"SegmentedControl: segments, small, focus, tabs"_s, page));
        layout->addWidget(Gallery::row(
        {
            segments(SegmentedControl::Variant::Segments, {u"List"_s, u"Table"_s}, 0)
            , segments(SegmentedControl::Variant::Segments, {u"Normal"_s, u"High"_s, u"First"_s}, 1, true)
            , Gallery::focusSnapshot(segments(SegmentedControl::Variant::Segments, {u"List"_s, u"Table"_s}, 1), page)
        }, page));
        layout->addWidget(segments(SegmentedControl::Variant::Tabs, {u"Overview"_s, u"Files"_s, u"Peers"_s, u"Trackers"_s}, 0));
        auto *smallTabs = segments(SegmentedControl::Variant::Tabs, {u"Overview"_s, u"Files"_s, u"Peers"_s, u"Trackers"_s}, 2, true);
        smallTabs->setFixedWidth(420);
        layout->addWidget(smallTabs);

        layout->addWidget(Gallery::heading(u"SwitchButton and Badge"_s, page));
        auto *hoveredSwitch = switchButton(false);
        Gallery::hover(hoveredSwitch);
        layout->addWidget(Gallery::row(
        {
            switchButton(false), hoveredSwitch, switchButton(true), switchButton(false, false), switchButton(true, false)
            , Gallery::focusSnapshot(switchButton(true), page)
            , new Badge(u"Downloading"_s, Badge::Tone::Soft), new Badge(u"Seeding"_s, Badge::Tone::Success)
            , new Badge(u"Stalled"_s, Badge::Tone::Warning), new Badge(u"Error"_s, Badge::Tone::Danger)
        }, page));
        return page;
    }};

    ThinProgressBar *progress(const qreal value, const ProgressTone tone, const int barHeight = 6)
    {
        auto *bar = new ThinProgressBar;
        bar->setValue(value);
        bar->setTone(tone);
        bar->setBarHeight(barHeight);
        return bar;
    }

    const GalleryPage FEEDBACK_PAGE {u"feedback"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(860);
        QVBoxLayout *layout = layoutOf(page);

        layout->addWidget(Gallery::heading(u"ThinProgressBar: brand 62, success 100, warning 35, danger 20, muted 48, brand 1, 4 px, busy"_s, page));
        auto *bars = new QGridLayout;
        bars->setHorizontalSpacing(24);
        bars->setVerticalSpacing(14);
        bars->addWidget(progress(62, ProgressTone::Brand), 0, 0);
        bars->addWidget(progress(100, ProgressTone::Success), 0, 1);
        bars->addWidget(progress(35, ProgressTone::Warning), 1, 0);
        bars->addWidget(progress(20, ProgressTone::Danger), 1, 1);
        bars->addWidget(progress(48, ProgressTone::Muted), 2, 0);
        bars->addWidget(progress(1, ProgressTone::Brand), 2, 1);
        bars->addWidget(progress(75, ProgressTone::Brand, 4), 3, 0);
        auto *busy = new ThinProgressBar;
        busy->setIndeterminate(true);
        bars->addWidget(busy, 3, 1);
        layout->addLayout(bars);

        layout->addWidget(Gallery::heading(u"Banner: strip"_s, page));
        auto *offline = new Banner(Banner::Tone::Warning, Banner::Variant::Strip);
        offline->setTitle(u"No connection"_s);
        offline->setText(u"Downloads and uploads resume when you are back online."_s);
        layout->addWidget(offline);
        auto *magnet = new Banner(Banner::Tone::Info, Banner::Variant::Strip);
        magnet->setTitle(u"Magnet link found. Add it to your downloads?"_s);
        magnet->setPrimaryAction(u"Add now"_s);
        magnet->setSecondaryAction(u"Choose files first"_s);
        layout->addWidget(magnet);
        auto *broken = new Banner(Banner::Tone::Danger, Banner::Variant::Strip);
        broken->setTitle(u"1 of 3 files could not be added"_s);
        broken->setText(u"holiday.torrent is damaged or is not a torrent file. The other 2 were added."_s);
        layout->addWidget(broken);

        layout->addWidget(Gallery::heading(u"Banner: soft, and soft compact"_s, page));
        auto *missing = new Banner(Banner::Tone::Danger, Banner::Variant::Soft);
        missing->setTitle(u"Files are missing"_s);
        missing->setText(u"Reconnect the drive, then check the files again."_s);
        missing->setPrimaryAction(u"Check files again"_s);
        missing->setSecondaryAction(u"Pick the folder"_s);
        layout->addWidget(missing);
        auto *disk = new Banner(Banner::Tone::Warning, Banner::Variant::Soft);
        disk->setTitle(u"D: is almost full"_s);
        disk->setText(u"This torrent needs 5.8 GB and D: has 3.7 GB free. It is paused until there is room."_s);
        disk->setPrimaryAction(u"Save somewhere else"_s);
        disk->setSecondaryAction(u"Choose fewer files"_s);
        disk->setFixedWidth(560);
        layout->addWidget(disk);
        auto *seeds = new Banner(Banner::Tone::Warning, Banner::Variant::Soft);
        seeds->setCompact(true);
        seeds->setTitle(u"Waiting for seeds"_s);
        seeds->setText(u"No seeds are online right now. The download continues when one appears."_s);
        seeds->setPrimaryAction(u"Add trackers"_s);
        seeds->setFixedWidth(420);
        auto *already = new Banner(Banner::Tone::Info, Banner::Variant::Soft);
        already->setCompact(true);
        already->setTitle(u"You already have this torrent"_s);
        already->setFixedWidth(360);
        layout->addWidget(Gallery::row({seeds, already}, page));

        layout->addWidget(Gallery::heading(u"EmptyState in a CardFrame (18 px), and ToastWidget"_s, page));
        auto *emptyRow = new QHBoxLayout;
        emptyRow->setSpacing(16);
        auto *firstCard = new CardFrame(18);
        auto *firstLayout = new QVBoxLayout(firstCard);
        auto *noTorrents = new EmptyState(Icon::Download, u"No torrents yet"_s
                , u"Paste a magnet link in the search box, drop .torrent files anywhere in this window, or open them from your computer."_s);
        noTorrents->setPrimaryAction(u"Add torrent"_s, Icon::Plus);
        noTorrents->setSecondaryAction(u"Open files"_s, Icon::File);
        firstLayout->addWidget(noTorrents);
        emptyRow->addWidget(firstCard, 1);

        auto *secondCard = new CardFrame(18);
        auto *secondLayout = new QVBoxLayout(secondCard);
        auto *noMatch = new EmptyState(Icon::Search, u"Nothing matches"_s
                , u"No torrent or file name contains what you typed. Try fewer letters, or show all torrents."_s);
        noMatch->setPrimaryAction(u"Clear search and filters"_s);
        secondLayout->addWidget(noMatch);
        secondCard->setFixedHeight(330);
        emptyRow->addWidget(secondCard, 1);
        layout->addLayout(emptyRow);

        auto *toastHost = new QWidget;
        toastHost->setFixedSize(380, 96);
        auto *toast = new ToastWidget(toastHost);
        toast->showMessage(u"Torrent added"_s, u"Saving to D:\\Downloads"_s);
        auto *toastHost2 = new QWidget;
        toastHost2->setFixedSize(380, 96);
        auto *toast2 = new ToastWidget(toastHost2);
        toast2->showMessage(u"3 paused"_s);
        layout->addWidget(Gallery::row({toastHost, toastHost2}, page));
        return page;
    }};

    QLineEdit *lineEdit(const QString &text, const QString &placeholder, const bool small = false)
    {
        auto *edit = new QLineEdit(text);
        edit->setPlaceholderText(placeholder);
        if (small)
            edit->setProperty("minimalSize", u"small"_s);
        return edit;
    }

    const GalleryPage INPUTS_PAGE {u"inputs"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(860);
        QVBoxLayout *layout = layoutOf(page);

        layout->addWidget(Gallery::heading(u"SearchField: empty, with text, focus"_s, page));
        auto *emptySearch = new SearchField;
        emptySearch->setPlaceholderText(u"Search torrents and files, or paste a magnet link"_s);
        emptySearch->setFixedWidth(360);
        auto *filledSearch = new SearchField;
        filledSearch->setText(u"ubuntu"_s);
        filledSearch->setFixedWidth(200);
        auto *focusedSearch = new SearchField;
        focusedSearch->setText(u"debian"_s);
        focusedSearch->setFixedWidth(200);
        layout->addWidget(Gallery::row({emptySearch, filledSearch, Gallery::focusSnapshot(focusedSearch, page)}, page));

        layout->addWidget(Gallery::heading(u"QLineEdit, QSpinBox, QComboBox: 40 px, small 32 px, error, disabled, focus"_s, page));
        auto *errorEdit = lineEdit(u"magnet:?xt=urn"_s, {});
        errorEdit->setProperty("minimalError", true);
        auto *disabledEdit = lineEdit(u"D:\\Downloads"_s, {});
        disabledEdit->setEnabled(false);
        auto *spin = new QSpinBox;
        spin->setRange(0, 9999);
        spin->setValue(500);
        spin->setFixedWidth(110);
        auto *combo = new QComboBox;
        combo->addItems({u"Do nothing"_s, u"Exit sTorrent"_s, u"Put the PC to sleep"_s, u"Shut down the PC"_s});
        auto *smallCombo = new QComboBox;
        smallCombo->addItems({u"Name"_s, u"Progress"_s, u"Speed"_s});
        smallCombo->setProperty("minimalSize", u"small"_s);
        layout->addWidget(Gallery::row({lineEdit({}, u"Magnet link"_s), lineEdit(u"D:\\Downloads"_s, {}, true), errorEdit, disabledEdit}, page));
        layout->addWidget(Gallery::row({spin, combo, smallCombo, Gallery::focusSnapshot(lineEdit(u"Focus"_s, {}), page)}, page));

        layout->addWidget(Gallery::heading(u"QPlainTextEdit, QCheckBox, CheckRow"_s, page));
        auto *trackers = new QPlainTextEdit(u"udp://tracker.opentrackr.org:1337/announce\nudp://open.stealth.si:80/announce"_s);
        trackers->setFixedSize(380, 96);
        auto *checks = new QWidget;
        auto *checksLayout = new QVBoxLayout(checks);
        checksLayout->setContentsMargins(0, 0, 0, 0);
        checksLayout->setSpacing(10);
        auto *checkedBox = new QCheckBox(u"ubuntu-24.04-desktop-amd64.iso"_s);
        checkedBox->setChecked(true);
        auto *disabledBox = new QCheckBox(u"Disabled"_s);
        disabledBox->setEnabled(false);
        checksLayout->addWidget(checkedBox);
        checksLayout->addWidget(new QCheckBox(u"README.txt"_s));
        checksLayout->addWidget(disabledBox);
        auto *checkRow = new CheckRow(u"Also delete the files"_s, u"Frees 4.2 GB on D:. This cannot be undone."_s);
        checkRow->setChecked(true);
        checkRow->setFixedWidth(300);
        checksLayout->addWidget(checkRow);
        layout->addWidget(Gallery::row({trackers, checks}, page));

        layout->addWidget(Gallery::heading(u"KeyValueList in a CardFrame (24 px), QTableView in a CardFrame (18 px)"_s, page));
        auto *cards = new QHBoxLayout;
        cards->setSpacing(16);
        auto *detailsCard = new CardFrame(24);
        auto *detailsLayout = new QVBoxLayout(detailsCard);
        detailsLayout->setContentsMargins(20, 20, 20, 20);
        auto *list = new KeyValueList;
        list->setItems(
        {
            {u"Save path"_s, u"D:\\Downloads\\Linux images\\ubuntu-24.04-desktop-amd64"_s},
            {u"Size"_s, u"5.8 GB (3.6 GB done)"_s},
            {u"Speed"_s, u"3.2 MB/s down, 120 kB/s up"_s},
            {u"Time left"_s, u"11 min"_s},
            {u"Added"_s, u"12 December 2026, 10:42"_s},
            {u"Info hash"_s, u"3b245504cf5f11bbdbe1201cea6a6bf45aee1bc0"_s}
        });
        detailsLayout->addWidget(list);
        detailsLayout->addStretch();
        detailsCard->setFixedWidth(330);
        cards->addWidget(detailsCard);

        auto *tableCard = new CardFrame(18);
        auto *tableLayout = new QVBoxLayout(tableCard);
        tableLayout->setContentsMargins(1, 1, 1, 1);
        auto *model = new QStandardItemModel(8, 4, tableCard);
        model->setHorizontalHeaderLabels({u"Name"_s, u"Size"_s, u"Progress"_s, u"Speed"_s});
        const QStringList names = {u"ubuntu-24.04-desktop-amd64.iso"_s, u"debian-12.5.0-amd64-netinst.iso"_s, u"Big Buck Bunny 4K"_s
            , u"archlinux-2026.12.01-x86_64.iso"_s, u"Sintel (2010) 1080p"_s, u"fedora-workstation-41.iso"_s
            , u"Tears of Steel"_s, u"linuxmint-22-cinnamon.iso"_s};
        for (int row = 0; row < names.size(); ++row)
        {
            model->setItem(row, 0, new QStandardItem(names.at(row)));
            model->setItem(row, 1, new QStandardItem(u"%1.%2 GB"_s.arg(row + 1).arg(row * 3 % 10)));
            model->setItem(row, 2, new QStandardItem(u"%1 %"_s.arg((row * 37) % 101)));
            model->setItem(row, 3, new QStandardItem(u"%1.2 MB/s"_s.arg(row)));
        }
        auto *table = new QTableView;
        table->setModel(model);
        table->setShowGrid(false);
        table->setWordWrap(false);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->verticalHeader()->hide();
        table->verticalHeader()->setDefaultSectionSize(40);
        table->horizontalHeader()->setStretchLastSection(true);
        table->horizontalHeader()->setHighlightSections(false);
        table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        table->setColumnWidth(0, 230);
        table->setSortingEnabled(true);
        table->sortByColumn(1, Qt::AscendingOrder);
        table->selectRow(1);
        table->setFixedHeight(250);
        tableLayout->addWidget(table);
        cards->addWidget(tableCard, 1);
        layout->addLayout(cards);
        return page;
    }};

    const GalleryPage OVERLAYS_PAGE {u"overlays"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(1010);
        QVBoxLayout *layout = layoutOf(page);
        // A grey surface, so that the edges of the dialogs and of the menu are visible.
        QPalette surface = page->palette();
        surface.setColor(QPalette::Window, MinimalTheme::color(MinimalTheme::Secondary));
        page->setPalette(surface);

        layout->addWidget(Gallery::heading(u"MinimalDialog: normal with a destructive confirm button, large with a disabled confirm button"_s, page));
        auto *removeDialog = new MinimalDialog(u"Remove this torrent?"_s);
        removeDialog->setDescription(u"ubuntu-24.04-desktop-amd64.iso leaves the list. The download stops."_s);
        removeDialog->setConfirmText(u"Remove"_s);
        removeDialog->setConfirmStyle(MinimalDialog::ConfirmStyle::Destructive);
        removeDialog->addContent(new CheckRow(u"Also delete the files"_s, u"Frees 3.6 GB on D:. This cannot be undone."_s));

        auto *addDialog = new MinimalDialog(u"Add torrent"_s);
        addDialog->setDialogSize(MinimalDialog::Size::Large);
        addDialog->setDescription(u"Paste a magnet link or choose .torrent files."_s);
        addDialog->addContent(lineEdit({}, u"magnet:?xt=urn:btih:..."_s));
        auto *saveRow = Gallery::row({pill(u"Choose .torrent files"_s, PillButton::Variant::Outline, Icon::File, true)
            , pill(u"D:\\Downloads"_s, PillButton::Variant::Ghost, Icon::Folder, true)}, addDialog);
        addDialog->addContent(saveRow);
        addDialog->setConfirmText(u"Paste a link or choose files"_s);
        addDialog->setConfirmEnabled(false);
        auto *focusedDialog = new MinimalDialog(u"Remove 3 torrents?"_s);
        focusedDialog->setConfirmText(u"Remove 3"_s);
        focusedDialog->setConfirmStyle(MinimalDialog::ConfirmStyle::Destructive);
        focusedDialog->setDefaultFocus(MinimalDialog::Button::Cancel);
        focusedDialog->resize(focusedDialog->sizeHint());
        layout->addWidget(Gallery::row({Gallery::snapshot(removeDialog, page), Gallery::snapshot(addDialog, page)}, page));
        layout->addWidget(Gallery::row({Gallery::focusSnapshot(focusedDialog, page, focusedDialog->cancelButton())}, page));

        layout->addWidget(Gallery::heading(u"MinimalMenu: icons, hint, hovered item, radio group, disabled item, choice group, destructive item (also hovered)"_s, page));
        const auto buildMenu = [](const bool hoverDestructive) -> QWidget *
        {
            auto *menu = new MinimalMenu;
            menu->addItem(u"Pause"_s, Icon::Pause, u"Space"_s);
            QAction *openFolder = menu->addItem(u"Open folder"_s, Icon::Folder, u"Ctrl+O"_s);
            menu->addItem(u"Copy magnet link"_s, Icon::Link);
            QAction *recheck = menu->addItem(u"Check files again"_s, Icon::Refresh);
            recheck->setEnabled(false);
            menu->addSeparator();
            menu->addRadioGroup(u"Sort by"_s, {{1, u"Name"_s}, {2, u"Progress"_s}, {3, u"Speed"_s}}, 2);
            menu->addSeparator();
            menu->addChoiceGroup({{1, u"Date added"_s, Icon::Calendar}, {2, u"Size"_s, Icon::HardDrive}}, 2);
            menu->addSeparator();
            QAction *remove = menu->addDestructiveItem(u"Remove"_s, Icon::Trash);
            MinimalMenu::setItemHint(remove, u"Del"_s);
            menu->setActiveAction(hoverDestructive ? remove : openFolder);
            return menu;
        };
        auto *plainMenu = new QMenu;
        plainMenu->addAction(u"Undo"_s);
        plainMenu->addAction(u"Cut"_s);
        plainMenu->addAction(u"Paste"_s);
        plainMenu->addSeparator();
        plainMenu->addAction(u"Select all"_s);
        layout->addWidget(Gallery::row({Gallery::snapshot(buildMenu(false), page), Gallery::snapshot(buildMenu(true), page)
            , Gallery::snapshot(plainMenu, page)}, page));
        return page;
    }};

    // All icons at 16 px (the usual size), 24 px and 48 px.
    class IconSheet final : public QWidget
    {
    public:
        using QWidget::QWidget;

        QSize sizeHint() const override
        {
            return {(COLUMNS * CELL_WIDTH), (((COUNT + COLUMNS - 1) / COLUMNS) * CELL_HEIGHT)};
        }

    protected:
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            static const char *const NAMES[COUNT] =
            {
                "Search", "Close", "Plus", "Minus", "File", "Settings", "More", "Pause", "Play", "Folder", "FolderPlus"
                , "Trash", "Refresh", "Link", "Copy", "OpenExternal", "Alert", "Info", "Check", "ChevronDown", "ChevronUp"
                , "ChevronsUpDown", "ArrowUp", "ArrowDown", "Help", "Exit", "WifiOff", "Download", "Upload", "Maximize", "Clock"
                , "MiniView", "List", "Calendar", "Text", "HardDrive", "PieChart", "Gauge", "AlertCircle", "ArrowUpToLine", "Wifi"
                , "ArrowsUpDown", "Percent", "Video", "Image", "Audio", "Document", "Code", "Archive"
                , "ChevronRight"
            };

            QPainter painter {this};
            painter.setFont(MinimalTheme::font(MinimalTheme::FontRole::Small));
            const QColor foreground = MinimalTheme::color(MinimalTheme::Foreground);
            for (int i = 0; i < COUNT; ++i)
            {
                const auto icon = static_cast<Icon>(i + 1);
                const qreal x = (i % COLUMNS) * CELL_WIDTH;
                const qreal y = (i / COLUMNS) * CELL_HEIGHT;
                MinimalTheme::paintIcon(&painter, icon, QRectF(x, (y + 16), 16, 16), foreground);
                MinimalTheme::paintIcon(&painter, icon, QRectF((x + 26), (y + 12), 24, 24), foreground);
                MinimalTheme::paintIcon(&painter, icon, QRectF((x + 60), y, 48, 48), foreground);
                painter.setPen(MinimalTheme::color(MinimalTheme::MutedForeground));
                painter.drawText(QRectF(x, (y + 52), CELL_WIDTH, 16), (Qt::AlignLeft | Qt::AlignVCenter), QString::fromLatin1(NAMES[i]));
            }
        }

    private:
        static const int COUNT = 50;
        static const int COLUMNS = 7;
        static const int CELL_WIDTH = 124;
        static const int CELL_HEIGHT = 84;
    };

    const GalleryPage ICONS_PAGE {u"icons"_s, []() -> QWidget *
    {
        QWidget *page = Gallery::createPage(920);
        QVBoxLayout *layout = layoutOf(page);
        layout->addWidget(Gallery::heading(u"Icons at 16, 24 and 48 px; then QIcon pixmaps at scale 1 and 2, and text styles"_s, page));
        layout->addWidget(new IconSheet(page));

        auto *scaleOne = new QLabel;
        scaleOne->setPixmap(MinimalTheme::pixmap(Icon::Settings, MinimalTheme::color(MinimalTheme::Foreground), 16, 1));
        auto *scaleTwo = new QLabel;
        scaleTwo->setPixmap(MinimalTheme::icon(Icon::Settings, MinimalTheme::color(MinimalTheme::Brand)).pixmap(QSize(32, 32)));
        layout->addWidget(Gallery::row(
        {
            scaleOne, scaleTwo
            , new ThemedLabel(u"Title 16 semibold"_s, MinimalTheme::FontRole::Title)
            , new ThemedLabel(u"Body 14 regular"_s, MinimalTheme::FontRole::Body)
            , new ThemedLabel(u"Body 14 medium"_s, MinimalTheme::FontRole::BodyMedium)
            , new ThemedLabel(u"Small 12 muted 1,234.5 MB"_s, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground)
            , new ThemedLabel(u"Mono D:\\Downloads\\a.iso"_s, MinimalTheme::FontRole::Mono, MinimalTheme::MutedForeground)
        }, page));
        return page;
    }};
}
