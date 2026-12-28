// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "OutputsPanel.h"

#include "Theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {
constexpr double kFloorDb = -60.0;
constexpr double kFallPerSecond = 26.0; // dB, like the main meter
}

LevelBar::LevelBar(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(12);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_clock.start();
}

void LevelBar::addPeaks(float left, float right)
{
    const double elapsed = std::min(1.0, m_clock.restart() / 1000.0);
    bool changed = false;
    const float peaks[2] = {left, right};
    for (int c = 0; c < 2; ++c) {
        const double db = peaks[c] > 1e-5f ? 20.0 * std::log10(static_cast<double>(peaks[c])) : -90.0;
        const double level = std::max(db, std::max(-90.0, m_level[c] - kFallPerSecond * elapsed));
        changed = changed || std::max(kFloorDb, level) != std::max(kFloorDb, m_level[c]);
        m_level[c] = level;
    }
    if (changed)
        update();
}

void LevelBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const double half = (height() - 2) / 2.0;
    for (int c = 0; c < 2; ++c) {
        const QRectF track(0.0, c * (half + 2.0), width(), half);
        painter.fillRect(track, theme::kDisplay);
        const double part = std::clamp((m_level[c] - kFloorDb) / -kFloorDb, 0.0, 1.0);
        const QColor color = m_level[c] > -3.0 ? QColor(0xe5, 0x39, 0x35)
                             : m_level[c] > -12.0 ? QColor(0xf9, 0xa8, 0x25)
                                                  : QColor(0x43, 0xa0, 0x47);
        painter.fillRect(QRectF(track.left(), track.top(), track.width() * part, track.height()), color);
    }
}

OutputsPanel::OutputsPanel(QWidget *parent)
    : QWidget(parent)
    , m_layout(new QVBoxLayout(this))
{
    m_layout->setSpacing(10);
    m_layout->addStretch(1);
    auto *help = new QLabel(tr("The outputs are set up in Settings, Outputs tab. The menu of a button says which ones its "
                               "sound goes to."),
                            this);
    help->setWordWrap(true);
    help->setStyleSheet(QStringLiteral("color: %1").arg(theme::kTextDim.name()));
    m_layout->addWidget(help);
}

void OutputsPanel::setLines(const QVector<Line> &lines)
{
    for (const Row &row : std::as_const(m_rows))
        delete row.box;
    m_rows.clear();
    for (const Line &line : lines) {
        Row row;
        row.output = line.output;
        row.name = line.name;
        row.box = new QWidget(this);
        auto *column = new QVBoxLayout(row.box);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(4);
        row.title = new QLabel(line.name, row.box);
        column->addWidget(row.title);
        row.level = new LevelBar(row.box);
        column->addWidget(row.level);
        auto *bottom = new QHBoxLayout;
        row.volume = new QSlider(Qt::Horizontal, row.box);
        row.volume->setObjectName(QStringLiteral("outputVolume%1").arg(line.output + 1));
        row.volume->setRange(0, 100);
        row.volume->setFocusPolicy(Qt::NoFocus);
        row.volume->setValue(line.volume);
        row.percent = new QLabel(QStringLiteral("%1 %").arg(line.volume), row.box);
        row.percent->setMinimumWidth(40);
        connect(row.volume, &QSlider::valueChanged, this, [this, output = line.output, percent = row.percent](int value) {
            percent->setText(QStringLiteral("%1 %").arg(value));
            emit volumeChanged(output, value);
        });
        bottom->addWidget(row.volume, 1);
        bottom->addWidget(row.percent);
        column->addLayout(bottom);
        m_layout->insertWidget(static_cast<int>(m_rows.size()), row.box);
        m_rows.append(row);
    }
}

OutputsPanel::Row *OutputsPanel::rowOf(int output)
{
    for (Row &row : m_rows) {
        if (row.output == output)
            return &row;
    }
    return nullptr;
}

void OutputsPanel::addPeaks(int output, float left, float right)
{
    if (Row *row = rowOf(output))
        row->level->addPeaks(left, right);
}

void OutputsPanel::setReady(int output, bool ready)
{
    Row *row = rowOf(output);
    if (!row || row->ready == ready)
        return;
    row->ready = ready;
    row->title->setText(ready ? row->name : tr("%1 (missing)").arg(row->name));
    row->title->setStyleSheet(ready ? QString() : QStringLiteral("color: #e53935;"));
}

void OutputsPanel::setVolume(int output, int percent)
{
    if (Row *row = rowOf(output)) {
        const QSignalBlocker blocker(row->volume);
        row->volume->setValue(percent);
        row->percent->setText(QStringLiteral("%1 %").arg(percent));
    }
}

} // namespace ojp
