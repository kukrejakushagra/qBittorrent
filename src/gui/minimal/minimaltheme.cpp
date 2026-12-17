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

#include "minimaltheme.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include <QApplication>
#include <QDir>
#include <QFontMetricsF>
#include <QFontDatabase>
#include <QFontInfo>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTransform>
#include <QWidget>
#include <QtMath>

#include "base/global.h"
#include "base/settingvalue.h"
#include "minimalutils.h"

namespace
{
    struct TokenValue
    {
        QRgb light;
        QRgb dark;
        QRgb sepia;
    };

    // Keep the order of MinimalTheme::Token.
    constexpr TokenValue TOKEN_VALUES[MinimalTheme::TokenCount] =
    {
        // "Graphite + blue": zinc neutrals with black or white primary buttons, and blue for downloads,
        // selected filters, links and focus. Sepia keeps its warm paper neutrals.
        {0xffffffff, 0xff09090b, 0xfff5ecd9},  // Background
        {0xff09090b, 0xfffafafa, 0xff33261a},  // Foreground
        {0xff18181b, 0xfffafafa, 0xff33261a},  // Primary
        {0xfffafafa, 0xff18181b, 0xfffbf4e4},  // PrimaryForeground
        {0xfff4f4f5, 0xff222226, 0xffebdfc6},  // Secondary
        {0xff63636b, 0xffa1a1aa, 0xff6b5840},  // MutedForeground
        {0xfff4f4f5, 0xff222226, 0xffebdfc6},  // Accent
        {0xffe4e4e7, 0xff2a2a2e, 0xffdccdb0},  // Border
        {0xff0369a1, 0xff38bdf8, 0xff1d6688},  // Ring
        {0xff0369a1, 0xff38bdf8, 0xff1d6688},  // Brand: the blue
        {0xffffffff, 0xff04131d, 0xffffffff},  // BrandForeground
        {0xffe0f2fe, 0xff0b2a3c, 0xffd9e4df},  // BrandSoft
        {0xff15803d, 0xff4ade80, 0xff2d6a3e},  // Success
        {0xffaa5409, 0xfff6ae31, 0xff8f4406},  // Warning
        {0xfffef3dc, 0xff342514, 0xfff6e0ae},  // WarningSoft
        {0xffca2121, 0xffbb2b2b, 0xffb3261e},  // Destructive
        {0xfffafafa, 0xfffafafa, 0xfffff8ee},  // DestructiveForeground
        {0xffca2121, 0xfff87272, 0xffa8201a},  // DestructiveText
        {0xfffee1e1, 0xff391818, 0xfff3d3c4}  // DestructiveSoft
    };

    using Icon = MinimalTheme::Icon;

    // Builds the outline (`s`) and the filled parts (`f`) of an icon on a 24 unit grid.
    void buildIcon(const Icon icon, QPainterPath &s, QPainterPath &f)
    {
        const auto line = [&s](const qreal x1, const qreal y1, const qreal x2, const qreal y2)
        {
            s.moveTo(x1, y1);
            s.lineTo(x2, y2);
        };
        const auto poly = [&s](const std::initializer_list<QPointF> points, const bool closed = false)
        {
            bool first = true;
            for (const QPointF &point : points)
            {
                if (first)
                    s.moveTo(point);
                else
                    s.lineTo(point);
                first = false;
            }
            if (closed)
                s.closeSubpath();
        };
        const auto circle = [&s](const qreal cx, const qreal cy, const qreal r)
        {
            s.addEllipse(QPointF(cx, cy), r, r);
        };
        const auto dot = [&f](const qreal cx, const qreal cy, const qreal r = 1.1)
        {
            f.addEllipse(QPointF(cx, cy), r, r);
        };
        const auto arc = [&s](const qreal cx, const qreal cy, const qreal r, const qreal start, const qreal sweep)
        {
            const QRectF rect {cx - r, cy - r, 2 * r, 2 * r};
            s.arcMoveTo(rect, start);
            s.arcTo(rect, start, sweep);
        };
        const auto folder = [&poly]
        {
            poly({{3, 5.5}, {9.5, 5.5}, {11.5, 8}, {21, 8}, {21, 19}, {3, 19}}, true);
        };

        switch (icon)
        {
        case Icon::None:
            break;
        case Icon::Search:
            circle(11, 11, 7);
            line(16.2, 16.2, 21, 21);
            break;
        case Icon::Close:
            line(6, 6, 18, 18);
            line(18, 6, 6, 18);
            break;
        case Icon::Plus:
            line(12, 5, 12, 19);
            line(5, 12, 19, 12);
            break;
        case Icon::Minus:
            line(5, 12, 19, 12);
            break;
        case Icon::File:
            poly({{5.5, 3}, {14, 3}, {19, 8}, {19, 21}, {5.5, 21}}, true);
            poly({{14, 3}, {14, 8}, {19, 8}});
            break;
        case Icon::Settings:
            {
                // a gear: eight teeth around a hole
                const int teeth = 8;
                const auto at = [](const qreal radius, const qreal degrees)
                {
                    const qreal radians = qDegreesToRadians(degrees);
                    return QPointF((12 + (radius * std::cos(radians))), (12 + (radius * std::sin(radians))));
                };
                for (int i = 0; i < teeth; ++i)
                {
                    const qreal middle = (360.0 * i) / teeth;
                    const QPointF start = at(7, (middle - 22.5));
                    if (i == 0)
                        s.moveTo(start);
                    else
                        s.lineTo(start);
                    s.lineTo(at(7, (middle - 13)));
                    s.lineTo(at(9.5, (middle - 8)));
                    s.lineTo(at(9.5, (middle + 8)));
                    s.lineTo(at(7, (middle + 13)));
                }
                s.closeSubpath();
                circle(12, 12, 3);
            }
            break;
        case Icon::More:
            dot(5, 12, 2);
            dot(12, 12, 2);
            dot(19, 12, 2);
            break;
        case Icon::Pause:
            s.addRoundedRect(QRectF(6.5, 5, 3.5, 14), 1, 1);
            s.addRoundedRect(QRectF(14, 5, 3.5, 14), 1, 1);
            break;
        case Icon::Play:
            poly({{7.5, 4.5}, {19, 12}, {7.5, 19.5}}, true);
            break;
        case Icon::Folder:
            folder();
            break;
        case Icon::FolderPlus:
            folder();
            line(12, 11, 12, 16);
            line(9.5, 13.5, 14.5, 13.5);
            break;
        case Icon::Trash:
            line(4, 7, 20, 7);
            poly({{6, 7}, {7, 20.5}, {17, 20.5}, {18, 7}});
            poly({{9, 7}, {9, 3.5}, {15, 3.5}, {15, 7}});
            line(10, 11, 10, 16.5);
            line(14, 11, 14, 16.5);
            break;
        case Icon::Refresh:
            arc(12, 12, 8, 40, 280);
            poly({{18.6, 2.5}, {18.6, 7.2}, {13.9, 7.2}});
            break;
        case Icon::Link:
            {
                QPainterPath pill;
                pill.addRoundedRect(QRectF(-5.5, -3, 11, 6), 3, 3);
                QTransform first;
                first.translate(8.4, 15.6);
                first.rotate(-45);
                s.addPath(first.map(pill));
                QTransform second;
                second.translate(15.6, 8.4);
                second.rotate(-45);
                s.addPath(second.map(pill));
            }
            break;
        case Icon::Copy:
            s.addRoundedRect(QRectF(9, 9, 11.5, 11.5), 2, 2);
            poly({{15, 5.5}, {15, 3.5}, {3.5, 3.5}, {3.5, 15}, {5.5, 15}});
            break;
        case Icon::OpenExternal:
            poly({{13.5, 4.5}, {19.5, 4.5}, {19.5, 10.5}});
            line(19.5, 4.5, 11, 13);
            poly({{17, 14}, {17, 19.5}, {4.5, 19.5}, {4.5, 7}, {10, 7}});
            break;
        case Icon::Alert:
            poly({{12, 3.5}, {21.5, 20}, {2.5, 20}}, true);
            line(12, 9.5, 12, 14);
            dot(12, 17);
            break;
        case Icon::Info:
            circle(12, 12, 9);
            line(12, 11, 12, 16.5);
            dot(12, 7.8);
            break;
        case Icon::Check:
            poly({{5, 12.5}, {10, 17.5}, {19, 7}});
            break;
        case Icon::ChevronDown:
            poly({{6, 9}, {12, 15}, {18, 9}});
            break;
        case Icon::ChevronUp:
            poly({{6, 15}, {12, 9}, {18, 15}});
            break;
        case Icon::ChevronRight:
            poly({{9, 6}, {15, 12}, {9, 18}});
            break;
        case Icon::ChevronsUpDown:
            poly({{8, 9}, {12, 5}, {16, 9}});
            poly({{8, 15}, {12, 19}, {16, 15}});
            break;
        case Icon::ArrowUp:
            line(12, 19, 12, 5);
            poly({{5, 12}, {12, 5}, {19, 12}});
            break;
        case Icon::ArrowDown:
            line(12, 5, 12, 19);
            poly({{5, 12}, {12, 19}, {19, 12}});
            break;
        case Icon::Help:
            circle(12, 12, 9);
            s.moveTo(9.3, 9.6);
            s.cubicTo(9.3, 6.4, 14.7, 6.4, 14.7, 9.6);
            s.cubicTo(14.7, 11.6, 12, 11.4, 12, 13.6);
            dot(12, 16.9);
            break;
        case Icon::Exit:
            poly({{9.5, 4}, {4.5, 4}, {4.5, 20}, {9.5, 20}});
            line(10, 12, 20, 12);
            poly({{16, 8}, {20, 12}, {16, 16}});
            break;
        case Icon::WifiOff:
            arc(12, 18.5, 4.5, 45, 90);
            arc(12, 18.5, 9, 45, 90);
            arc(12, 18.5, 13.5, 45, 90);
            dot(12, 18.5, 1.3);
            line(4, 3.5, 20, 21);
            break;
        case Icon::Download:
            line(12, 4, 12, 15);
            poly({{7, 10}, {12, 15}, {17, 10}});
            line(5, 20, 19, 20);
            break;
        case Icon::Upload:
            line(12, 15, 12, 4);
            poly({{7, 9}, {12, 4}, {17, 9}});
            line(5, 20, 19, 20);
            break;
        case Icon::Maximize:
            poly({{14, 4}, {20, 4}, {20, 10}});
            poly({{10, 20}, {4, 20}, {4, 14}});
            line(20, 4, 14, 10);
            line(4, 20, 10, 14);
            break;
        case Icon::Clock:
            circle(12, 12, 9);
            poly({{12, 7}, {12, 12}, {15.5, 14}});
            break;
        case Icon::MiniView:
            s.addRoundedRect(QRectF(3, 4.5, 18, 15), 2, 2);
            s.addRoundedRect(QRectF(12, 12, 6, 4.5), 1, 1);
            break;
        case Icon::List:
            line(8, 6, 21, 6);
            line(8, 12, 21, 12);
            line(8, 18, 21, 18);
            dot(3.5, 6, 1.2);
            dot(3.5, 12, 1.2);
            dot(3.5, 18, 1.2);
            break;
        case Icon::Calendar:
            s.addRoundedRect(QRectF(3, 4, 18, 18), 2, 2);
            line(16, 2, 16, 6);
            line(8, 2, 8, 6);
            line(3, 10, 21, 10);
            break;
        case Icon::Text:
            poly({{4, 7}, {4, 4}, {20, 4}, {20, 7}});
            line(9, 20, 15, 20);
            line(12, 4, 12, 20);
            break;
        case Icon::HardDrive:
            line(22, 12, 2, 12);
            s.moveTo(5.45, 5.11);
            s.lineTo(2, 12);
            s.lineTo(2, 18);
            s.quadTo(2, 20, 4, 20);
            s.lineTo(20, 20);
            s.quadTo(22, 20, 22, 18);
            s.lineTo(22, 12);
            s.lineTo(18.55, 5.11);
            s.quadTo(18, 4, 16.76, 4);
            s.lineTo(7.24, 4);
            s.quadTo(6, 4, 5.45, 5.11);
            s.closeSubpath();
            dot(6, 16);
            dot(10, 16);
            break;
        case Icon::PieChart:
            // a circle with the top right quarter cut out and drawn apart
            arc(12, 12, 10, -22.9, -223.5);
            s.moveTo(22, 12);
            s.arcTo(QRectF(2, 2, 20, 20), 0, 90);
            s.lineTo(12, 12);
            s.closeSubpath();
            break;
        case Icon::Gauge:
            line(12, 14, 16, 10);
            arc(12, 14, 10, 210, -240);
            break;
        case Icon::AlertCircle:
            circle(12, 12, 9);
            line(12, 8, 12, 12);
            dot(12, 16);
            break;
        case Icon::ArrowUpToLine:
            line(12, 20, 12, 9);
            poly({{7, 14}, {12, 9}, {17, 14}});
            line(5, 4, 19, 4);
            break;
        case Icon::Wifi:
            arc(12, 19.98, 15, 131.8, -83.6);
            arc(12, 19.74, 10, 134.4, -88.8);
            arc(12, 19.97, 5, 134.4, -88.8);
            dot(12, 20, 1.2);
            break;
        case Icon::ArrowsUpDown:
            poly({{21, 16}, {17, 20}, {13, 16}});
            line(17, 20, 17, 4);
            poly({{3, 8}, {7, 4}, {11, 8}});
            line(7, 4, 7, 20);
            break;
        case Icon::Percent:
            line(19, 5, 5, 19);
            circle(6.5, 6.5, 2.5);
            circle(17.5, 17.5, 2.5);
            break;
        case Icon::Video:
            s.addRoundedRect(QRectF(2, 5, 14, 14), 2, 2);
            poly({{16, 10}, {22, 6.5}, {22, 17.5}, {16, 14}});
            break;
        case Icon::Image:
            s.addRoundedRect(QRectF(3, 3, 18, 18), 2, 2);
            circle(9, 9, 2);
            poly({{21, 15}, {16, 10}, {5, 21}});
            break;
        case Icon::Audio:
            poly({{9, 18}, {9, 5}, {21, 3}, {21, 16}});
            circle(6, 18, 3);
            circle(18, 16, 3);
            break;
        case Icon::Document:
            poly({{5.5, 3}, {14, 3}, {19, 8}, {19, 21}, {5.5, 21}}, true);
            poly({{14, 3}, {14, 8}, {19, 8}});
            line(8.5, 13, 15.5, 13);
            line(8.5, 17, 13, 17);
            break;
        case Icon::Code:
            poly({{16, 18}, {22, 12}, {16, 6}});
            poly({{8, 6}, {2, 12}, {8, 18}});
            break;
        case Icon::Archive:
            s.addRoundedRect(QRectF(3, 3, 18, 5), 1, 1);
            s.moveTo(5, 8);
            s.lineTo(5, 19);
            s.quadTo(5, 21, 7, 21);
            s.lineTo(17, 21);
            s.quadTo(19, 21, 19, 19);
            s.lineTo(19, 8);
            line(10, 12, 14, 12);
            break;
        }
    }

    class LineIconEngine final : public QIconEngine
    {
    public:
        LineIconEngine(const Icon icon, const QColor &color)
            : m_icon {icon}
            , m_color {color}
        {
        }

        void paint(QPainter *painter, const QRect &rect, [[maybe_unused]] const QIcon::Mode mode
                , [[maybe_unused]] const QIcon::State state) override
        {
            QColor color = m_color;
            if (mode == QIcon::Disabled)
                color.setAlphaF(color.alphaF() * 0.5f);
            MinimalTheme::paintIcon(painter, m_icon, QRectF(rect), color);
        }

        QPixmap pixmap(const QSize &size, const QIcon::Mode mode, const QIcon::State state) override
        {
            QPixmap result {size};
            result.fill(Qt::transparent);
            QPainter painter {&result};
            paint(&painter, QRect({0, 0}, size), mode, state);
            return result;
        }

        QIconEngine *clone() const override
        {
            return new LineIconEngine(*this);
        }

    private:
        Icon m_icon;
        QColor m_color;
    };

    const QString STYLE_SHEET_TEMPLATE = uR"(
QToolTip { background-color: @Foreground@; color: @Background@; border: 0; padding: 4px 8px; }
QDialog { background-color: @Background@; }

QLineEdit, QSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
    background-color: @Background@; color: @Foreground@; border: 1px solid @Border@;
    selection-background-color: @BrandSoft@; selection-color: @Foreground@;
}
QLineEdit, QSpinBox, QComboBox { min-height: 38px; border-radius: 20px; padding: 0 14px; }
QLineEdit[minimalSize="small"], QSpinBox[minimalSize="small"], QComboBox[minimalSize="small"] {
    min-height: 30px; border-radius: 16px; padding: 0 12px;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus { border: 2px solid @Ring@; padding: 0 13px; }
QLineEdit[minimalSize="small"]:focus, QSpinBox[minimalSize="small"]:focus, QComboBox[minimalSize="small"]:focus { padding: 0 11px; }
QLineEdit[minimalError="true"], QPlainTextEdit[minimalError="true"] { border: 1px solid @Destructive@; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled, QPlainTextEdit:disabled { color: @MutedForeground@; }
QPlainTextEdit, QTextEdit { border-radius: 14px; padding: 8px 10px; }
QPlainTextEdit:focus, QTextEdit:focus { border: 2px solid @Ring@; padding: 7px 9px; }

QSpinBox::up-button, QSpinBox::down-button { width: 0; height: 0; border: 0; }
QSpinBox QLineEdit, QComboBox QLineEdit {
    min-height: 0; border: 0; border-radius: 0; padding: 0; background-color: transparent;
}

QComboBox { combobox-popup: 0; padding-right: 30px; }
QComboBox:focus { padding-right: 29px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 30px; border: 0; }
QComboBox::down-arrow { image: url(@ImageDir@/chevrons.png); width: 16px; height: 16px; }
QComboBox QAbstractItemView {
    background-color: @Background@; color: @Foreground@; border: 1px solid @Border@; padding: 4px; outline: 0;
    selection-background-color: @Accent@; selection-color: @Foreground@;
}
QComboBox QAbstractItemView::item { min-height: 32px; padding: 0 8px; border-radius: 6px; }

QCheckBox { color: @Foreground@; spacing: 8px; }
QCheckBox::indicator, QTableView::indicator, QListView::indicator {
    width: 14px; height: 14px; border: 1px solid @Primary@; border-radius: 4px; background-color: @Background@;
}
QCheckBox::indicator:checked, QTableView::indicator:checked, QListView::indicator:checked {
    background-color: @Primary@; image: url(@ImageDir@/check.png);
}
QCheckBox::indicator:disabled { border-color: @Border@; }
QCheckBox::indicator:focus { border: 2px solid @Ring@; width: 12px; height: 12px; }

QMenu { background-color: @Background@; border: 1px solid @Border@; padding: 6px; }
QMenu::item { padding: 8px 14px 8px 38px; color: @Foreground@; border-radius: 8px; }
QMenu::item:selected { background-color: @Accent@; }
QMenu::item:disabled { color: @MutedForeground@; }
QMenu::separator { height: 1px; margin: 6px 4px; background-color: @Border@; }

QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle { background: @Border@; border-radius: 3px; }
QScrollBar::handle:vertical { min-height: 28px; }
QScrollBar::handle:horizontal { min-width: 28px; }
QScrollBar::handle:hover { background: @MutedForeground@; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
QAbstractScrollArea::corner { background: transparent; }

QTableView {
    background-color: @Background@; color: @Foreground@; border: 0; gridline-color: transparent; outline: 0;
    selection-background-color: @Accent@; selection-color: @Foreground@;
}
QTableView::item { padding: 0 10px; border: 0; border-bottom: 1px solid @Border@; }
QTableView::item:hover { background-color: @Accent@; }
QHeaderView { background-color: @Background@; border: 0; }
QHeaderView::section {
    background-color: @Background@; color: @MutedForeground@; border: 0; border-bottom: 1px solid @Border@;
    padding: 8px 10px; font-size: 12px; font-weight: 500;
}
QHeaderView::section:hover { color: @Foreground@; }
QHeaderView::up-arrow { image: url(@ImageDir@/arrow-up.png); width: 12px; height: 12px; subcontrol-position: center right; right: 4px; }
QHeaderView::down-arrow { image: url(@ImageDir@/arrow-down.png); width: 12px; height: 12px; subcontrol-position: center right; right: 4px; }
QTableCornerButton::section { background-color: @Background@; border: 0; border-bottom: 1px solid @Border@; }
)"_s;

    const char *const TOKEN_NAMES[MinimalTheme::TokenCount] =
    {
        "Background", "Foreground", "Primary", "PrimaryForeground", "Secondary", "MutedForeground", "Accent", "Border", "Ring"
        , "Brand", "BrandForeground", "BrandSoft", "Success", "Warning", "WarningSoft", "Destructive", "DestructiveForeground"
        , "DestructiveText", "DestructiveSoft"
    };
}

MinimalTheme::MinimalTheme()
{
    const QByteArray forced = qgetenv("STORRENT_THEME").toLower();
    if (!forced.isEmpty())
        m_scheme = schemeFromName(QString::fromLatin1(forced));
}

MinimalTheme::~MinimalTheme()
{
    delete m_imageDir;
}

MinimalTheme *MinimalTheme::notifier()
{
    static auto *instance = new MinimalTheme;  // lives as long as the process
    return instance;
}

void MinimalTheme::apply()
{
    MinimalTheme *self = notifier();
    if (!self->m_applied)
    {
        self->m_applied = true;

        for (const QString &name : {u"Geist-Regular.ttf"_s, u"Geist-Medium.ttf"_s, u"Geist-SemiBold.ttf"_s, u"GeistMono-Regular.ttf"_s})
            QFontDatabase::addApplicationFont(u":/minimal/fonts/"_s + name);

        // Queued, so that this runs after UIThemeManager has reacted to the same signal.
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, self, [self]
        {
            self->refresh();
            emit self->themeChanged();
        }, Qt::QueuedConnection);

        connect(qApp, &QCoreApplication::aboutToQuit, self, [self]
        {
            delete self->m_imageDir;
            self->m_imageDir = nullptr;
        });
    }

    self->syncSystemScheme();
    self->refresh();
}

bool MinimalTheme::isDark()
{
    switch (notifier()->m_scheme)
    {
    case Scheme::Light:
    case Scheme::Sepia:
        return false;
    case Scheme::Dark:
        return true;
    case Scheme::System:
        break;
    }

    return (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
}

MinimalTheme::Scheme MinimalTheme::scheme()
{
    return notifier()->m_scheme;
}

void MinimalTheme::setScheme(const Scheme scheme)
{
    MinimalTheme *self = notifier();
    if (self->m_scheme == scheme)
        return;

    self->m_scheme = scheme;
    self->syncSystemScheme();
    self->refresh();
    emit self->themeChanged();
}

QString MinimalTheme::schemeName(const Scheme scheme)
{
    switch (scheme)
    {
    case Scheme::Light:
        return u"light"_s;
    case Scheme::Dark:
        return u"dark"_s;
    case Scheme::Sepia:
        return u"sepia"_s;
    case Scheme::System:
        break;
    }

    return u"system"_s;
}

MinimalTheme::Scheme MinimalTheme::schemeFromName(const QString &name)
{
    for (const Scheme scheme : {Scheme::Light, Scheme::Dark, Scheme::Sepia})
    {
        if (name.compare(schemeName(scheme), Qt::CaseInsensitive) == 0)
            return scheme;
    }

    return Scheme::System;
}

MinimalTheme::Scheme MinimalTheme::savedScheme()
{
    return schemeFromName(SettingValue<QString>(u"MinimalUI/Theme"_s).get(schemeName(Scheme::System)));
}

void MinimalTheme::saveScheme(const Scheme scheme)
{
    SettingValue<QString>(u"MinimalUI/Theme"_s) = schemeName(scheme);
}

QColor MinimalTheme::color(const Token token)
{
    const TokenValue &value = TOKEN_VALUES[token];
    if (notifier()->m_scheme == Scheme::Sepia)
        return QColor::fromRgba(value.sepia);
    return QColor::fromRgba(isDark() ? value.dark : value.light);
}

QColor MinimalTheme::color(const Token token, const qreal alpha)
{
    QColor result = color(token);
    result.setAlphaF(static_cast<float>(alpha));
    return result;
}

QColor MinimalTheme::mix(const Token from, const Token to, const qreal amount)
{
    const QColor a = color(from);
    const QColor b = color(to);
    const auto blend = [amount](const int x, const int y)
    {
        return static_cast<int>(std::lround(x + ((y - x) * amount)));
    };
    return {blend(a.red(), b.red()), blend(a.green(), b.green()), blend(a.blue(), b.blue())};
}

QFont MinimalTheme::font(const FontRole role, const bool tabularFigures)
{
    QFont result;
    if (role == FontRole::Mono)
    {
        result.setFamilies({u"Geist Mono"_s, u"Consolas"_s, u"monospace"_s});
        result.setStyleHint(QFont::Monospace);
    }
    else
    {
        result.setFamilies({u"Geist"_s, u"Segoe UI"_s, QFontDatabase::systemFont(QFontDatabase::GeneralFont).family()});
    }

    int pixelSize = 14;
    QFont::Weight weight = QFont::Normal;
    switch (role)
    {
    case FontRole::Body:
        break;
    case FontRole::BodyMedium:
    case FontRole::Button:
        weight = QFont::Medium;
        break;
    case FontRole::Small:
    case FontRole::Mono:
        pixelSize = 12;
        break;
    case FontRole::SmallMedium:
        pixelSize = 12;
        weight = QFont::Medium;
        break;
    case FontRole::ButtonSmall:
        pixelSize = 13;
        weight = QFont::Medium;
        break;
    case FontRole::Title:
        pixelSize = 16;
        weight = QFont::DemiBold;
        result.setLetterSpacing(QFont::AbsoluteSpacing, -0.16);
        break;
    }
    result.setPixelSize(pixelSize);
    result.setWeight(weight);

#if (QT_VERSION >= QT_VERSION_CHECK(6, 7, 0))
    if (tabularFigures)
        result.setFeature(QFont::Tag("tnum"), 1);
#else
    Q_UNUSED(tabularFigures)
#endif

    return result;
}

int MinimalTheme::textWidth(const QFont &font, const QString &text)
{
    return static_cast<int>(std::ceil(QFontMetricsF(font).horizontalAdvance(text)));
}

void MinimalTheme::paintIcon(QPainter *painter, const Icon icon, const QRectF &rect, const QColor &color, const qreal strokeWidth)
{
    if (icon == Icon::None)
        return;

    QPainterPath outline;
    QPainterPath filled;
    buildIcon(icon, outline, filled);

    const qreal side = std::min(rect.width(), rect.height());
    const qreal scale = side / 24;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->translate(rect.center().x() - (side / 2), rect.center().y() - (side / 2));
    painter->scale(scale, scale);
    painter->setPen(QPen(color, (strokeWidth / scale), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(outline);
    if (!filled.isEmpty())
    {
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawPath(filled);
    }
    painter->restore();
}

QIcon MinimalTheme::icon(const Icon icon, const QColor &color, [[maybe_unused]] const int size)
{
    return QIcon(new LineIconEngine(icon, color));
}

QPixmap MinimalTheme::pixmap(const Icon icon, const QColor &color, const int size, const qreal devicePixelRatio)
{
    const int side = static_cast<int>(std::lround(size * devicePixelRatio));
    QPixmap result {side, side};
    result.fill(Qt::transparent);
    QPainter painter {&result};
    paintIcon(&painter, icon, QRectF(0, 0, side, side), color, (1.5 * devicePixelRatio));
    painter.end();
    result.setDevicePixelRatio(devicePixelRatio);
    return result;
}

void MinimalTheme::paintSpeedArrow(QPainter *painter, const bool upload, const QRectF &rect)
{
    const qreal side = std::min(rect.width(), rect.height());
    // the stroke of the design: 2.6 units of the 24 unit grid
    paintIcon(painter, (upload ? Icon::ArrowUp : Icon::ArrowDown), rect, color(upload ? Warning : Brand), (side * 2.6 / 24));
}

void MinimalTheme::paintSpeedText(QPainter *painter, const QRectF &rect, const Qt::Alignment alignment, const QString &text)
{
    const Qt::Alignment vertical = (alignment & Qt::AlignVertical_Mask) ? (alignment & Qt::AlignVertical_Mask) : Qt::AlignVCenter;
    const int flags = static_cast<int>(Qt::AlignLeft | vertical | Qt::TextSingleLine);
    const bool hasArrow = text.contains(MinimalUtils::DOWN_ARROW) || text.contains(MinimalUtils::UP_ARROW);
    if (!hasArrow)
    {
        painter->drawText(rect, static_cast<int>((alignment & Qt::AlignHorizontal_Mask) | vertical | Qt::TextSingleLine), text);
        return;
    }

    const QFontMetricsF metrics {painter->font()};
    const qreal textWidth = metrics.horizontalAdvance(text);
    qreal x = rect.left();
    if (alignment.testFlag(Qt::AlignRight))
        x = rect.right() - textWidth;
    else if (alignment.testFlag(Qt::AlignHCenter))
        x = rect.center().x() - (textWidth / 2);

    // The icon stands where the arrow character would be, centred on the height of the digits.
    qreal baseline = rect.top() + ((rect.height() - metrics.height()) / 2) + metrics.ascent();
    if (vertical.testFlag(Qt::AlignTop))
        baseline = rect.top() + metrics.ascent();
    else if (vertical.testFlag(Qt::AlignBottom))
        baseline = rect.bottom() - metrics.descent();
    const qreal iconMiddle = baseline - (metrics.capHeight() / 2);
    const int pixelSize = QFontInfo(painter->font()).pixelSize();
    const qreal iconSize = std::max(pixelSize, 10);

    qsizetype start = 0;
    const auto paintPart = [&](const qsizetype end)
    {
        if (end <= start)
            return;
        const QString part = text.mid(start, (end - start));
        const qreal partWidth = metrics.horizontalAdvance(part);
        painter->drawText(QRectF(x, rect.top(), (partWidth + 1), rect.height()), flags, part);
        x += partWidth;
    };
    for (qsizetype i = 0; i < text.size(); ++i)
    {
        const QChar c = text.at(i);
        if ((c != MinimalUtils::DOWN_ARROW) && (c != MinimalUtils::UP_ARROW))
            continue;

        paintPart(i);
        const qreal slot = metrics.horizontalAdvance(c);
        // The icon moves a little to the left in the room of the character, which leaves a small gap before the number.
        paintSpeedArrow(painter, (c == MinimalUtils::UP_ARROW)
                , QRectF((x + ((slot - iconSize) / 2) - 1), (iconMiddle - (iconSize / 2)), iconSize, iconSize));
        x += slot;
        start = i + 1;
    }
    paintPart(text.size());
}

void MinimalTheme::paintFocusRing(QPainter *painter, const QRectF &rect, const qreal radius, const bool filled)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    if (filled)
    {
        painter->setPen(QPen(color(Background), 2));
        const QRectF gap = rect.adjusted(3, 3, -3, -3);
        painter->drawRoundedRect(gap, std::max<qreal>((radius - 3), 0), std::max<qreal>((radius - 3), 0));
    }
    painter->setPen(QPen(color(Ring), 2));
    const QRectF ring = rect.adjusted(1, 1, -1, -1);
    painter->drawRoundedRect(ring, std::max<qreal>((radius - 1), 0), std::max<qreal>((radius - 1), 0));
    painter->restore();
}

void MinimalTheme::paintShadow(QPainter *painter, const QRectF &rect, const qreal radius)
{
    // Layers that grow and fade give a soft edge without a blur filter. Where all of them
    // overlap, the shadow has about the full strength.
    const int layers = 8;
    const qreal strength = isDark() ? 0.45 : 0.14;
    QColor shade {12, 8, 24};
    shade.setAlphaF(static_cast<float>(strength / layers));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(shade);
    for (int i = layers; i >= 1; --i)
    {
        const qreal spread = (static_cast<qreal>(SHADOW_SPREAD) * i) / layers;
        const QRectF layer = rect.adjusted(-spread, (SHADOW_OFFSET - spread), spread, (SHADOW_OFFSET + spread));
        painter->drawRoundedRect(layer, (radius + spread), (radius + spread));
    }
    painter->restore();
}

bool MinimalTheme::isKeyboardFocus(const Qt::FocusReason reason, const bool previous)
{
    switch (reason)
    {
    case Qt::TabFocusReason:
    case Qt::BacktabFocusReason:
    case Qt::ShortcutFocusReason:
        return true;
    case Qt::ActiveWindowFocusReason:
    case Qt::PopupFocusReason:
    case Qt::MenuBarFocusReason:
        return previous;
    default:
        return false;
    }
}

void MinimalTheme::follow(QWidget *widget)
{
    connect(notifier(), &MinimalTheme::themeChanged, widget, qOverload<>(&QWidget::update));
}

void MinimalTheme::syncSystemScheme()
{
#if (QT_VERSION >= QT_VERSION_CHECK(6, 8, 0))
    // Tells Qt which scheme the windows use, so that the parts the system draws (for example
    // the title bar on Windows) match a theme that the owner has chosen by hand.
    if (!m_applied)
        return;

    Qt::ColorScheme systemScheme = Qt::ColorScheme::Unknown;  // follow the system
    if (m_scheme == Scheme::Dark)
        systemScheme = Qt::ColorScheme::Dark;
    else if (m_scheme != Scheme::System)
        systemScheme = Qt::ColorScheme::Light;
    QGuiApplication::styleHints()->setColorScheme(systemScheme);
#endif
}

void MinimalTheme::refresh()
{
    if (!m_applied)
        return;

    QApplication::setStyle(QStyleFactory::create(u"Fusion"_s));
    QApplication::setFont(font(FontRole::Body));

    QPalette palette;
    palette.setColor(QPalette::Window, color(Background));
    palette.setColor(QPalette::WindowText, color(Foreground));
    palette.setColor(QPalette::Base, color(Background));
    palette.setColor(QPalette::AlternateBase, color(Secondary));
    palette.setColor(QPalette::Text, color(Foreground));
    palette.setColor(QPalette::Button, color(Background));
    palette.setColor(QPalette::ButtonText, color(Foreground));
    palette.setColor(QPalette::BrightText, color(DestructiveText));
    palette.setColor(QPalette::Highlight, color(BrandSoft));
    palette.setColor(QPalette::HighlightedText, color(Foreground));
    palette.setColor(QPalette::PlaceholderText, color(MutedForeground));
    palette.setColor(QPalette::ToolTipBase, color(Foreground));
    palette.setColor(QPalette::ToolTipText, color(Background));
    palette.setColor(QPalette::Link, color(Brand));
    palette.setColor(QPalette::LinkVisited, color(Brand));
    palette.setColor(QPalette::Light, color(Border));
    palette.setColor(QPalette::Midlight, color(Border));
    palette.setColor(QPalette::Mid, color(Border));
    palette.setColor(QPalette::Dark, color(MutedForeground));
    palette.setColor(QPalette::Shadow, color(Border));
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        palette.setColor(QPalette::Disabled, role, color(MutedForeground));
    QApplication::setPalette(palette);

    // Small images that the style sheet needs. A new folder name per refresh
    // defeats the image cache of the style sheet engine.
    if (!m_imageDir)
        m_imageDir = new QTemporaryDir;
    ++m_imageGeneration;
    const QString imagePath = m_imageDir->filePath(QString::number(m_imageGeneration));
    QDir().mkpath(imagePath);
    const auto saveImage = [&imagePath](const QString &name, const Icon icon, const QColor &iconColor, const int size)
    {
        pixmap(icon, iconColor, size, 1).save(u"%1/%2.png"_s.arg(imagePath, name));
        pixmap(icon, iconColor, size, 2).save(u"%1/%2@2x.png"_s.arg(imagePath, name));
    };
    saveImage(u"check"_s, Icon::Check, color(PrimaryForeground), 14);
    saveImage(u"chevrons"_s, Icon::ChevronsUpDown, color(MutedForeground), 16);
    saveImage(u"arrow-up"_s, Icon::ArrowUp, color(MutedForeground), 12);
    saveImage(u"arrow-down"_s, Icon::ArrowDown, color(MutedForeground), 12);

    QString styleSheet = STYLE_SHEET_TEMPLATE;
    styleSheet.replace(u"@ImageDir@"_s, imagePath);
    for (int i = 0; i < TokenCount; ++i)
    {
        styleSheet.replace((u'@' + QLatin1StringView(TOKEN_NAMES[i]) + u'@')
                , color(static_cast<Token>(i)).name());
    }
    qApp->setStyleSheet(styleSheet);
}
