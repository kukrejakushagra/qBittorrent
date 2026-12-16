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

#include "detailstext.h"

#include <algorithm>

#include <QFontMetricsF>
#include <QPainter>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

#include "base/global.h"
#include "minimalutils.h"

int DetailsText::lineHeight(const QFont &font)
{
    const int size = font.pixelSize();
    if (size <= 12)
        return 16;
    if (size <= 14)
        return 20;
    return 24;
}

namespace
{
    // Names such as "Some.Long.Name-GROUP" have no spaces. A zero-width space after each separator lets
    // a line end there, which reads better than a break in the middle of a word.
    QString withBreakPoints(const QString &text)
    {
        QString result;
        result.reserve(text.size() + 16);
        for (qsizetype i = 0; i < text.size(); ++i)
        {
            const QChar c = text.at(i);
            result.append(c);
            const bool isSeparator = (c == u'.') || (c == u'_') || (c == u'-') || (c == u'/') || (c == u'\\') || (c == u':');
            if (isSeparator && ((i + 1) < text.size()) && !text.at(i + 1).isSpace())
                result.append(QChar(0x200B));
        }
        return result;
    }

    QString originalTextFrom(const QString &text, const qsizetype start)
    {
        return text.mid(start).remove(QChar(0x200B));
    }
}

QStringList DetailsText::breakLines(const QString &originalText, const QFont &font, const int width, const int maxLines)
{
    if (originalText.isEmpty())
        return {};

    const QString text = withBreakPoints(originalText);

    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    QTextLayout layout {text, font};
    layout.setTextOption(option);

    const qreal lineWidth = std::max(width, 1);
    QStringList lines;
    layout.beginLayout();
    while (true)
    {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;

        line.setLineWidth(lineWidth);
        const int start = line.textStart();
        if ((maxLines > 0) && (lines.size() == (maxLines - 1)) && ((start + line.textLength()) < text.size()))
        {
            // the last line that is allowed, and more text follows
            lines.append(QFontMetricsF(font).elidedText(originalTextFrom(text, start), Qt::ElideRight, lineWidth));
            break;
        }
        lines.append(text.mid(start, line.textLength()).remove(QChar(0x200B)).trimmed());
    }
    layout.endLayout();
    return lines;
}

int DetailsText::wrappedHeight(const QString &text, const QFont &font, const int width, const int maxLines)
{
    const int count = std::max<int>(breakLines(text, font, width, maxLines).size(), 1);
    return count * lineHeight(font);
}

void DetailsText::paintWrapped(QPainter *painter, const QRectF &rect, const QString &text, const QFont &font
        , const QColor &color, const int maxLines)
{
    const QStringList lines = breakLines(text, font, static_cast<int>(rect.width()), maxLines);
    const int height = lineHeight(font);

    painter->save();
    painter->setFont(font);
    painter->setPen(color);
    qreal y = rect.top();
    for (const QString &line : lines)
    {
        MinimalTheme::paintSpeedText(painter, QRectF(rect.left(), y, rect.width(), height), (Qt::AlignLeft | Qt::AlignVCenter), line);
        y += height;
    }
    painter->restore();
}

QSize DetailsText::badgeSize(const QString &text)
{
    const int textWidth = MinimalTheme::textWidth(MinimalTheme::font(MinimalTheme::FontRole::SmallMedium), text);
    return {(textWidth + 18), 22};
}

void DetailsText::paintBadge(QPainter *painter, const QRectF &rect, const QString &text, const Badge::Tone tone)
{
    MinimalTheme::Token background = MinimalTheme::BrandSoft;
    MinimalTheme::Token foreground = MinimalTheme::Brand;
    switch (tone)
    {
    case Badge::Tone::Soft:
        break;
    case Badge::Tone::Success:
        foreground = MinimalTheme::Success;
        break;
    case Badge::Tone::Secondary:
        background = MinimalTheme::Secondary;
        foreground = MinimalTheme::Foreground;
        break;
    case Badge::Tone::Warning:
        background = MinimalTheme::WarningSoft;
        foreground = MinimalTheme::Warning;
        break;
    case Badge::Tone::Danger:
        background = MinimalTheme::DestructiveSoft;
        foreground = MinimalTheme::DestructiveText;
        break;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(((tone == Badge::Tone::Success)
            ? MinimalTheme::mix(MinimalTheme::Success, MinimalTheme::Background, 0.86) : MinimalTheme::color(background)));
    painter->drawRoundedRect(rect, (rect.height() / 2), (rect.height() / 2));
    painter->setFont(MinimalTheme::font(MinimalTheme::FontRole::SmallMedium));
    painter->setPen(MinimalTheme::color(foreground));
    painter->drawText(rect, Qt::AlignCenter, text);
    painter->restore();
}

DetailsWrapLabel::DetailsWrapLabel(const MinimalTheme::FontRole role, const MinimalTheme::Token color, QWidget *parent)
    : QWidget(parent)
    , m_role {role}
    , m_color {color}
{
    QSizePolicy policy {QSizePolicy::Expanding, QSizePolicy::Fixed};
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
    MinimalTheme::follow(this);
}

QString DetailsWrapLabel::text() const
{
    return m_text;
}

void DetailsWrapLabel::setText(const QString &text)
{
    if (text == m_text)
        return;

    m_text = text;
    setAccessibleName(MinimalUtils::spokenText(text));
    updateToolTip();
    updateGeometry();
    update();
}

void DetailsWrapLabel::setMaxLines(const int maxLines)
{
    m_maxLines = maxLines;
    updateToolTip();
    updateGeometry();
    update();
}

void DetailsWrapLabel::setTabularFigures(const bool tabularFigures)
{
    m_tabularFigures = tabularFigures;
    updateGeometry();
    update();
}

bool DetailsWrapLabel::hasHeightForWidth() const
{
    return true;
}

int DetailsWrapLabel::heightForWidth(const int width) const
{
    return DetailsText::wrappedHeight(m_text, textFont(), width, m_maxLines);
}

QSize DetailsWrapLabel::sizeHint() const
{
    const int width = std::clamp(MinimalTheme::textWidth(textFont(), m_text), 40, 280);
    return {width, heightForWidth(width)};
}

QSize DetailsWrapLabel::minimumSizeHint() const
{
    return {40, DetailsText::lineHeight(textFont())};
}

void DetailsWrapLabel::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter {this};
    DetailsText::paintWrapped(&painter, QRectF(rect()), m_text, textFont(), MinimalTheme::color(m_color), m_maxLines);
}

void DetailsWrapLabel::resizeEvent([[maybe_unused]] QResizeEvent *event)
{
    updateToolTip();
}

QFont DetailsWrapLabel::textFont() const
{
    return MinimalTheme::font(m_role, m_tabularFigures);
}

void DetailsWrapLabel::updateToolTip()
{
    if (m_maxLines <= 0)
    {
        setToolTip({});
        return;
    }

    const bool isCut = DetailsText::breakLines(m_text, textFont(), width(), 0).size() > m_maxLines;
    setToolTip(isCut ? m_text : QString());
}
