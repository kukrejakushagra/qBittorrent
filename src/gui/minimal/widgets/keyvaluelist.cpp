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

#include "keyvaluelist.h"

#include <algorithm>
#include <cmath>

#include <QFontMetrics>
#include <QGridLayout>
#include <QLayoutItem>
#include <QPainter>
#include <QResizeEvent>
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

#include "gui/minimal/minimaltheme.h"
#include "themedlabel.h"

namespace
{
    // QLabel breaks lines only between words, so a long path would be cut. This widget breaks anywhere when it must.
    // On one line, a long value is shortened in the middle and shows in full as a tooltip.
    class WrapText final : public QWidget
    {
    public:
        WrapText(const QString &text, const bool singleLine, QWidget *parent)
            : QWidget(parent)
            , m_text {text}
            , m_singleLine {singleLine}
        {
            QSizePolicy policy {QSizePolicy::Expanding, QSizePolicy::Minimum};
            policy.setHeightForWidth(true);
            setSizePolicy(policy);
            MinimalTheme::follow(this);
        }

        bool hasHeightForWidth() const override
        {
            return true;
        }

        int heightForWidth(const int width) const override
        {
            if (m_singleLine)
                return QFontMetrics(textFont()).lineSpacing();

            QTextLayout textLayout {m_text, textFont()};
            return doLayout(textLayout, width);
        }

        QSize sizeHint() const override
        {
            const int width = std::min(MinimalTheme::textWidth(textFont(), m_text), 240);
            return {width, heightForWidth(width)};
        }

        QSize minimumSizeHint() const override
        {
            return {40, QFontMetrics(textFont()).lineSpacing()};
        }

    protected:
        void resizeEvent(QResizeEvent *event) override
        {
            QWidget::resizeEvent(event);
            if (m_singleLine)
                setToolTip((MinimalTheme::textWidth(textFont(), m_text) > width()) ? m_text : QString());
        }

        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setPen(MinimalTheme::color(MinimalTheme::Foreground));
            const bool hasArrow = m_text.contains(QChar(0x2193)) || m_text.contains(QChar(0x2191));
            if (hasArrow && (MinimalTheme::textWidth(textFont(), m_text) <= width()))
            {
                // a speed: the arrows become icons
                painter.setFont(textFont());
                MinimalTheme::paintSpeedText(&painter, QRectF(0, 0, width(), QFontMetrics(textFont()).lineSpacing())
                        , (Qt::AlignLeft | Qt::AlignVCenter), m_text);
                return;
            }

            if (m_singleLine)
            {
                const QFontMetrics metrics {textFont()};
                painter.setFont(textFont());
                painter.drawText(QRect(0, 0, width(), metrics.lineSpacing()), (Qt::AlignLeft | Qt::AlignVCenter)
                        , metrics.elidedText(m_text, Qt::ElideMiddle, width()));
                return;
            }

            QTextLayout textLayout {m_text, textFont()};
            doLayout(textLayout, width());
            textLayout.draw(&painter, QPointF(0, 0));
        }

    private:
        static QFont textFont()
        {
            return MinimalTheme::font(MinimalTheme::FontRole::Small, true);
        }

        static int doLayout(QTextLayout &textLayout, const int width)
        {
            QTextOption option;
            option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            textLayout.setTextOption(option);

            qreal height = 0;
            textLayout.beginLayout();
            while (true)
            {
                QTextLine line = textLayout.createLine();
                if (!line.isValid())
                    break;
                line.setLineWidth(std::max(width, 1));
                line.setPosition(QPointF(0, height));
                height += line.height();
            }
            textLayout.endLayout();
            return static_cast<int>(std::ceil(height));
        }

        QString m_text;
        bool m_singleLine = false;
    };
}

KeyValueList::KeyValueList(QWidget *parent)
    : QWidget(parent)
    , m_layout {new QGridLayout(this)}
{
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setHorizontalSpacing(12);
    m_layout->setVerticalSpacing(8);
    m_layout->setColumnMinimumWidth(0, m_termWidth);
    m_layout->setColumnStretch(1, 1);
}

void KeyValueList::setItems(const QList<std::pair<QString, QString>> &items)
{
    m_items = items;
    while (QLayoutItem *item = m_layout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }

    const bool twoColumns = (m_columnCount == 2);
    m_layout->setColumnMinimumWidth(0, (twoColumns ? 0 : m_termWidth));
    m_layout->setColumnStretch(1, 1);
    m_layout->setColumnStretch(3, (twoColumns ? 1 : 0));
    m_layout->setVerticalSpacing(twoColumns ? 6 : 8);

    for (qsizetype i = 0; i < items.size(); ++i)
    {
        const auto &[term, value] = items.at(i);
        auto *termLabel = new ThemedLabel(term, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
        if (!twoColumns)
        {
            termLabel->setFixedWidth(m_termWidth);
            termLabel->setWordWrap(true);
        }
        termLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

        // In two columns, the values stay on one line so that the pairs line up.
        auto *valueLabel = new WrapText(value, twoColumns, this);
        valueLabel->setAccessibleName(term);
        valueLabel->setAccessibleDescription(value);

        if (!twoColumns)
        {
            m_layout->addWidget(termLabel, static_cast<int>(i), 0, Qt::AlignTop);
            m_layout->addWidget(valueLabel, static_cast<int>(i), 1);
        }
        else if (i == 0)
        {
            m_layout->addWidget(termLabel, 0, 0, Qt::AlignTop);
            m_layout->addWidget(valueLabel, 0, 1, 1, 3);
        }
        else
        {
            const int row = static_cast<int>((i + 1) / 2);
            const int column = ((i % 2) != 0) ? 0 : 2;
            m_layout->addWidget(termLabel, row, column, Qt::AlignTop);
            m_layout->addWidget(valueLabel, row, (column + 1));
        }
    }
}

void KeyValueList::setTermWidth(const int width)
{
    m_termWidth = width;
    m_layout->setColumnMinimumWidth(0, width);
    for (int row = 0; row < m_layout->rowCount(); ++row)
    {
        if (QLayoutItem *item = m_layout->itemAtPosition(row, 0); item && item->widget())
            item->widget()->setFixedWidth(width);
    }
}

void KeyValueList::setColumnCount(const int count)
{
    const int columns = std::clamp(count, 1, 2);
    if (columns == m_columnCount)
        return;

    m_columnCount = columns;
    setItems(m_items);
}
