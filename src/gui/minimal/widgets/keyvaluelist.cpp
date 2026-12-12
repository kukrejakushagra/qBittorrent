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
#include <QTextLayout>
#include <QTextLine>
#include <QTextOption>

#include "gui/minimal/minimaltheme.h"
#include "themedlabel.h"

namespace
{
    // QLabel breaks lines only between words, so a long path would be cut. This widget breaks anywhere when it must.
    class WrapText final : public QWidget
    {
    public:
        WrapText(const QString &text, QWidget *parent)
            : QWidget(parent)
            , m_text {text}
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
        void paintEvent([[maybe_unused]] QPaintEvent *event) override
        {
            QPainter painter {this};
            painter.setPen(MinimalTheme::color(MinimalTheme::Foreground));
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
    while (QLayoutItem *item = m_layout->takeAt(0))
    {
        delete item->widget();
        delete item;
    }

    int row = 0;
    for (const auto &[term, value] : items)
    {
        auto *termLabel = new ThemedLabel(term, MinimalTheme::FontRole::Small, MinimalTheme::MutedForeground, this);
        termLabel->setFixedWidth(m_termWidth);
        termLabel->setWordWrap(true);
        termLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);

        auto *valueLabel = new WrapText(value, this);
        valueLabel->setAccessibleName(term);
        valueLabel->setAccessibleDescription(value);

        m_layout->addWidget(termLabel, row, 0, Qt::AlignTop);
        m_layout->addWidget(valueLabel, row, 1);
        ++row;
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
