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

#include <QString>
#include <QStringList>
#include <QWidget>

#include "minimaltheme.h"
#include "widgets/badge.h"

class QColor;
class QFont;
class QPainter;
class QRectF;

// Text helpers of the details pane: lines that break anywhere (long names, paths and addresses
// have no spaces), and a painted badge for rows that are not widgets.
namespace DetailsText
{
    // The line height that belongs to a font of the theme: 16 px for 12 px text, 20 px for 14 px, 24 px for 16 px.
    int lineHeight(const QFont &font);
    // Breaks the text into lines of at most `width` pixels. With maxLines > 0 the last line ends with "…"
    // when the text is longer.
    QStringList breakLines(const QString &text, const QFont &font, int width, int maxLines = 0);
    int wrappedHeight(const QString &text, const QFont &font, int width, int maxLines = 0);
    void paintWrapped(QPainter *painter, const QRectF &rect, const QString &text, const QFont &font
            , const QColor &color, int maxLines = 0);

    QSize badgeSize(const QString &text);
    // Paints the same pill as the Badge widget.
    void paintBadge(QPainter *painter, const QRectF &rect, const QString &text, Badge::Tone tone);
}

// A label whose text wraps at any character when it must. It takes its font and colour from the theme.
class DetailsWrapLabel final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(DetailsWrapLabel)

public:
    explicit DetailsWrapLabel(MinimalTheme::FontRole role = MinimalTheme::FontRole::Body
            , MinimalTheme::Token color = MinimalTheme::Foreground, QWidget *parent = nullptr);

    QString text() const;
    void setText(const QString &text);
    // 0 means no limit. The full text is the tool tip when it is cut.
    void setMaxLines(int maxLines);
    void setTabularFigures(bool tabularFigures);

    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QFont textFont() const;
    void updateToolTip();

    QString m_text;
    MinimalTheme::FontRole m_role;
    MinimalTheme::Token m_color;
    int m_maxLines = 0;
    bool m_tabularFigures = false;
};
