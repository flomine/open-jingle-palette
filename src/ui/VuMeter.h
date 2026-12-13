// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QElapsedTimer>
#include <QWidget>

namespace ojp {

// Stereo peak meter with a decibel scale and peak hold.
class VuMeter : public QWidget {
    Q_OBJECT
public:
    explicit VuMeter(QWidget *parent = nullptr);

    // Linear peak levels (0..1) measured since the previous call.
    void addPeaks(float left, float right);

    QSize sizeHint() const override { return {64, 120}; }
    QSize minimumSizeHint() const override { return {44, 80}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Channel {
        double level = -90.0; // displayed level in dB
        double hold = -90.0;
        qint64 holdSince = 0;
    };
    void update(Channel &channel, float peak, double elapsed);

    Channel m_channels[2];
    QElapsedTimer m_clock;
    qint64 m_last = 0;
};

} // namespace ojp
