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

#include <QList>
#include <QString>
#include <QVariant>
#include <QWidget>

// A row of choices where exactly one is selected: the "List / Table" switch and the tab strip of the details pane.
// Left, Right, Home and End move the selection.
class SegmentedControl final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(SegmentedControl)

public:
    enum class Variant
    {
        Segments,  // as wide as its labels
        Tabs  // takes the full width, all parts have the same width
    };

    enum class Size
    {
        Medium,  // 40 px high
        Small  // 32 px high
    };

    explicit SegmentedControl(Variant variant = Variant::Segments, QWidget *parent = nullptr);

    void addOption(const QVariant &value, const QString &label);
    void clear();
    int count() const;

    QVariant currentValue() const;
    // Does nothing when no option has this value.
    void setCurrentValue(const QVariant &value);
    int currentIndex() const;
    void setCurrentIndex(int index);

    void setVariant(Variant variant);
    void setSize(Size size);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    // Emitted when the user or the program selects another option.
    void valueChanged(const QVariant &value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    struct Option
    {
        QVariant value;
        QString label;
    };

    int controlHeight() const;
    int segmentPadding() const;
    QFont textFont() const;
    QList<QRectF> segmentRects() const;
    int indexAt(const QPointF &pos) const;

    QList<Option> m_options;
    Variant m_variant;
    Size m_size = Size::Medium;
    int m_current = -1;
    int m_hovered = -1;
    bool m_focusVisible = false;
};
