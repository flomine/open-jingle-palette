// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QColor>
#include <QWidget>

namespace ojp {

// The "digital display": remaining time of the jingle on air, current
// palette, clock, date and week number.
class DisplayPanel : public QWidget {
    Q_OBJECT
public:
    explicit DisplayPanel(QWidget *parent = nullptr);

    struct View {
        QString palette;
        QString title;
        bool active = false;
        bool looping = false;
        double remaining = 0.0;
        bool warning = false;
        QColor warningColor;
        QString clock;
        QString date;
        QString week;
        QString announce;  // time announce status, empty if off
        QString stream;    // stream status, empty if off
    };
    void setView(const View &view);

    QSize sizeHint() const override { return {720, 120}; }
    QSize minimumSizeHint() const override { return {420, 96}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    View m_view;
};

} // namespace ojp
