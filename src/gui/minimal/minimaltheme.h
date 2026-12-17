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

#include <QColor>
#include <QFont>
#include <QIcon>
#include <QObject>
#include <QPixmap>

class QPainter;
class QRectF;
class QTemporaryDir;
class QWidget;

// Colours, fonts, icons and the application style of the minimal interface.
// All functions are static. Widgets ask for colours when they paint and
// repaint when notifier()->themeChanged() is emitted.
class MinimalTheme final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(MinimalTheme)

public:
    // Colour tokens. The values are in BUILD_PROMPT.md, section 6.
    enum Token
    {
        Background,
        Foreground,
        Primary,
        PrimaryForeground,
        Secondary,
        MutedForeground,
        Accent,
        Border,
        Ring,
        Brand,
        BrandForeground,
        BrandSoft,
        Success,
        Warning,
        WarningSoft,
        Destructive,
        DestructiveForeground,
        DestructiveText,
        DestructiveSoft,

        TokenCount
    };

    enum class Scheme
    {
        System,  // light or dark, as the system says
        Light,
        Dark,
        Sepia  // a light theme on warm paper colours
    };

    enum class FontRole
    {
        Body,  // 14 px
        BodyMedium,  // 14 px, weight 500
        Small,  // 12 px
        SmallMedium,  // 12 px, weight 500
        Button,  // 14 px, weight 500
        ButtonSmall,  // 13 px, weight 500
        Title,  // 16 px, weight 600
        Mono  // 12 px, fixed width
    };

    // Line icons, drawn on a 24 unit grid with a 1.5 px stroke.
    enum class Icon
    {
        None,
        Search,
        Close,
        Plus,
        Minus,
        File,
        Settings,
        More,
        Pause,
        Play,
        Folder,
        FolderPlus,
        Trash,
        Refresh,
        Link,
        Copy,
        OpenExternal,
        Alert,
        Info,
        Check,
        ChevronDown,
        ChevronUp,
        ChevronsUpDown,
        ArrowUp,
        ArrowDown,
        Help,
        Exit,
        WifiOff,
        Download,
        Upload,
        Maximize,
        Clock,
        MiniView,  // a small window in the corner of a big one
        List,
        Calendar,
        Text,  // a "T", for sorting by name
        HardDrive,
        PieChart,
        Gauge,
        AlertCircle,
        ArrowUpToLine,  // seeding: an arrow up to a line
        Wifi,
        ArrowsUpDown,  // sorting
        Percent,
        Video,
        Image,
        Audio,
        Document,
        Code,
        Archive,
        ChevronRight
    };

    // The object that emits themeChanged(). It exists for the whole run.
    static MinimalTheme *notifier();

    // Makes the application look like sTorrent: Fusion style, Geist font, palette and style sheet.
    // Call once, from the minimal window only. Safe to call again.
    static void apply();

    // True when the colours in use are the dark ones.
    static bool isDark();
    static Scheme scheme();
    // Chooses the theme. The STORRENT_THEME=system|light|dark|sepia variable does the same at start.
    static void setScheme(Scheme scheme);
    // The name of a scheme in the settings file: "system", "light", "dark" or "sepia".
    static QString schemeName(Scheme scheme);
    // An unknown name gives Scheme::System.
    static Scheme schemeFromName(const QString &name);
    // The theme chosen in Settings, kept in the settings file.
    static Scheme savedScheme();
    static void saveScheme(Scheme scheme);

    static QColor color(Token token);
    // `color` with the given opacity (0..1).
    static QColor color(Token token, qreal alpha);
    // A mix of two tokens: 0 gives `from`, 1 gives `to`.
    static QColor mix(Token from, Token to, qreal amount);

    // Fonts use pixel sizes. Pass tabularFigures for numbers that change, so that the text does not jump.
    static QFont font(FontRole role, bool tabularFigures = false);

    // The width of `text` in pixels, rounded up. Use it for size hints, so that the text is never cut.
    static int textWidth(const QFont &font, const QString &text);

    // Paints an icon into `rect` (it is centred and scaled to the smaller side).
    static void paintIcon(QPainter *painter, Icon icon, const QRectF &rect, const QColor &color, qreal strokeWidth = 1.5);
    // An icon in one fixed colour, sharp at every scale factor. It does not follow theme changes.
    static QIcon icon(Icon icon, const QColor &color, int size = 16);
    static QPixmap pixmap(Icon icon, const QColor &color, int size = 16, qreal devicePixelRatio = 1);

    // Speeds show their direction with an arrow character right before the number: MinimalUtils::DOWN_ARROW
    // ("↓1.6 MB/s") and MinimalUtils::UP_ARROW ("↑420 KB/s"). This paints one line of `text` with the painter's
    // font and pen, and paints each arrow as an icon: Brand for download, Warning for upload.
    // Text without arrows looks the same as with QPainter::drawText(). It does not elide; elide `text` before.
    static void paintSpeedText(QPainter *painter, const QRectF &rect, Qt::Alignment alignment, const QString &text);
    // The arrow icon of one direction, in its colour, for a speed that is not painted by paintSpeedText().
    // The stroke follows the size of `rect`.
    static void paintSpeedArrow(QPainter *painter, bool upload, const QRectF &rect);

    // Paints the keyboard focus ring just inside `rect`. With `filled` a gap in the
    // background colour separates the ring from a filled control.
    static void paintFocusRing(QPainter *painter, const QRectF &rect, qreal radius, bool filled = false);

    // Paints a soft shadow under a rounded rectangle, for controls that float above the page.
    // It reaches SHADOW_SPREAD px around `rect` and SHADOW_SPREAD + SHADOW_OFFSET px below it.
    static void paintShadow(QPainter *painter, const QRectF &rect, qreal radius);
    static constexpr int SHADOW_SPREAD = 12;
    static constexpr int SHADOW_OFFSET = 4;

    // Tells a widget whether to show its focus ring: yes when the focus came from the keyboard, no when it
    // came from the mouse. When the window or a menu gives the focus back, the answer is `previous`.
    static bool isKeyboardFocus(Qt::FocusReason reason, bool previous = false);

    // Calls widget->update() on every theme change.
    static void follow(QWidget *widget);

signals:
    void themeChanged();

private:
    MinimalTheme();
    ~MinimalTheme() override;

    void refresh();
    void syncSystemScheme();

    bool m_applied = false;
    Scheme m_scheme = Scheme::System;
    QTemporaryDir *m_imageDir = nullptr;
    int m_imageGeneration = 0;
};
