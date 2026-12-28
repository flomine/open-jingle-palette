// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class QLabel;
class QSlider;
class QVBoxLayout;

namespace ojp {

// A thin horizontal stereo meter, from -60 to 0 dB.
class LevelBar : public QWidget {
    Q_OBJECT
public:
    explicit LevelBar(QWidget *parent = nullptr);
    // Linear peaks measured since the previous call.
    void addPeaks(float left, float right);
    QSize sizeHint() const override { return {200, 14}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_level[2] = {-90.0, -90.0};
    QElapsedTimer m_clock;
};

// The Outputs tab of the main window: the level and the volume of every output in use.
class OutputsPanel : public QWidget {
    Q_OBJECT
public:
    explicit OutputsPanel(QWidget *parent = nullptr);

    struct Line {
        int output = 0;
        QString name;
        int volume = 100;
    };
    void setLines(const QVector<Line> &lines);
    void addPeaks(int output, float left, float right);
    // An output that lost its device is shown as such.
    void setReady(int output, bool ready);
    void setVolume(int output, int percent);

signals:
    void volumeChanged(int output, int percent);

private:
    struct Row {
        int output = 0;
        QString name;
        bool ready = true;
        QWidget *box = nullptr;
        QLabel *title = nullptr;
        LevelBar *level = nullptr;
        QSlider *volume = nullptr;
        QLabel *percent = nullptr;
    };
    Row *rowOf(int output);

    QVBoxLayout *m_layout = nullptr;
    QVector<Row> m_rows;
};

} // namespace ojp
