// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QColor>
#include <QVector>
#include <QWidget>

#include <cmath>

namespace ojp {

// The "digital display": remaining time of the jingle on air (seven segments, with a progress
// bar), the cue GO would start, current palette, clock, date and week number.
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
        double duration = 0.0; // of the counted sound, 0 if unknown
        int playing = 0;       // sounds on air
        QString nextCue;       // the cue GO would start, empty without a cue list
        QVector<float> bands;  // spectrum bars, 0..1; empty: no spectrum
        QVector<float> peaks;  // the peak marks of the bars
        bool warning = false;
        QColor warningColor;
        QString clock;
        QString date;
        QString week;
        QString announce;  // time announce status, empty if off
        QString stream;    // stream status, empty if off
        bool operator==(const View &o) const
        {
            return palette == o.palette && title == o.title && active == o.active && looping == o.looping
                   && std::abs(remaining - o.remaining) < 0.04 && std::abs(duration - o.duration) < 0.04
                   && playing == o.playing && nextCue == o.nextCue && bands == o.bands && peaks == o.peaks && warning == o.warning
                   && warningColor == o.warningColor && clock == o.clock && date == o.date && week == o.week
                   && announce == o.announce && stream == o.stream;
        }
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
