// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "VuMeter.h"

#include "Theme.h"

#include <QLinearGradient>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {
constexpr double kMinDb = -48.0;
constexpr double kMaxDb = 3.0;
constexpr double kFallDbPerSecond = 24.0;
constexpr qint64 kHoldMs = 1500;

double toDb(float linear)
{
    return linear > 0.0f ? 20.0 * std::log10(static_cast<double>(linear)) : -90.0;
}

double ratioOf(double db)
{
    return std::clamp((db - kMinDb) / (kMaxDb - kMinDb), 0.0, 1.0);
}
} // namespace

VuMeter::VuMeter(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_clock.start();
}

void VuMeter::update(Channel &channel, float peak, double elapsed)
{
    const double db = toDb(peak);
    const double fallen = channel.level - kFallDbPerSecond * elapsed;
    channel.level = std::max(db, fallen);
    const qint64 now = m_clock.elapsed();
    if (db >= channel.hold || now - channel.holdSince > kHoldMs) {
        channel.hold = std::max(db, channel.level);
        channel.holdSince = now;
    }
}

void VuMeter::addPeaks(float left, float right)
{
    const qint64 now = m_clock.elapsed();
    const double elapsed = (now - m_last) / 1000.0;
    m_last = now;
    const Channel before[2] = {m_channels[0], m_channels[1]};
    update(m_channels[0], left, elapsed);
    update(m_channels[1], right, elapsed);
    // Silence leaves the bars where they are: no need to draw them again.
    bool changed = false;
    for (int i = 0; i < 2; ++i)
        changed = changed || std::abs(m_channels[i].level - before[i].level) > 0.05
                  || std::abs(m_channels[i].hold - before[i].hold) > 0.05;
    if (changed)
        QWidget::update();
}

void VuMeter::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().window());
    const QRectF box = QRectF(rect()).adjusted(2, 2, -2, -2);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(theme::kDisplay);
    painter.setPen(QPen(theme::kDisplayEdge, 1));
    painter.drawRoundedRect(box, 6, 6);

    QFont small = font();
    small.setPointSizeF(7.0);
    painter.setFont(small);
    const double labelHeight = QFontMetricsF(small).height();
    const QRectF meter = box.adjusted(6, 6, -6, -(labelHeight + 4));
    const double barWidth = (meter.width() - 4) / 2.0;

    QLinearGradient gradient(meter.bottomLeft(), meter.topLeft());
    gradient.setColorAt(0.0, QColor(0x2e, 0xc0, 0x55));
    gradient.setColorAt(ratioOf(-12.0), QColor(0x9a, 0xd8, 0x3a));
    gradient.setColorAt(ratioOf(-6.0), QColor(0xf0, 0xc0, 0x30));
    gradient.setColorAt(ratioOf(0.0), QColor(0xf0, 0x40, 0x30));
    gradient.setColorAt(1.0, QColor(0xff, 0x20, 0x20));

    painter.setRenderHint(QPainter::Antialiasing, false);
    for (int c = 0; c < 2; ++c) {
        const QRectF bar(meter.left() + c * (barWidth + 4), meter.top(), barWidth, meter.height());
        painter.fillRect(bar, theme::kDisplayTrack);
        const double ratio = ratioOf(m_channels[c].level);
        const QRectF lit(bar.left(), bar.bottom() - bar.height() * ratio, bar.width(), bar.height() * ratio);
        painter.fillRect(lit, gradient);
        // Segment lines give the classic LED look.
        painter.setPen(QPen(theme::kDisplay, 1));
        for (double y = bar.bottom() - 4; y > bar.top(); y -= 4)
            painter.drawLine(QPointF(bar.left(), y), QPointF(bar.right(), y));
        if (m_channels[c].hold > kMinDb) {
            const double hy = bar.bottom() - bar.height() * ratioOf(m_channels[c].hold);
            painter.fillRect(QRectF(bar.left(), hy - 1, bar.width(), 2), m_channels[c].hold > 0.0
                                                                             ? QColor(0xff, 0x40, 0x30)
                                                                             : theme::kDisplayMark);
        }
        painter.setPen(theme::kDisplayDim);
        painter.drawText(QRectF(bar.left(), meter.bottom() + 2, bar.width(), labelHeight), Qt::AlignCenter,
                         c == 0 ? QStringLiteral("L") : QStringLiteral("R"));
    }
    // 0 dB mark.
    painter.setPen(QPen(theme::kDisplayGuide, 1, Qt::DashLine));
    const double zeroY = meter.bottom() - meter.height() * ratioOf(0.0);
    painter.drawLine(QPointF(meter.left() - 3, zeroY), QPointF(meter.right() + 3, zeroY));
}

} // namespace ojp
