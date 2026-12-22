// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "DisplayPanel.h"

#include "Theme.h"

#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

QString formatCountdown(double seconds)
{
    seconds = std::max(0.0, seconds);
    const int tenths = static_cast<int>(std::floor(seconds * 10.0));
    const int minutes = tenths / 600;
    const int secs = (tenths / 10) % 60;
    return QStringLiteral("-%1:%2.%3")
        .arg(minutes)
        .arg(secs, 2, 10, QLatin1Char('0'))
        .arg(tenths % 10);
}

QString formatMinutes(double seconds)
{
    const int whole = static_cast<int>(std::floor(std::max(0.0, seconds)));
    return QStringLiteral("%1:%2").arg(whole / 60).arg(whole % 60, 2, 10, QLatin1Char('0'));
}

QFont monoFont(double pointSize, bool bold)
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(pointSize);
    font.setBold(bold);
    return font;
}

// Seven-segment digits: bit 0..6 = segments a (top), b, c, d (bottom), e, f, g (middle).
constexpr unsigned char kDigitSegments[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};

// A bar of the display between two points, with pointed ends.
QPolygonF segmentShape(bool horizontal, double x, double y, double length, double thickness)
{
    const double half = thickness / 2.0;
    QPolygonF shape;
    if (horizontal)
        shape << QPointF(x, y) << QPointF(x + half, y - half) << QPointF(x + length - half, y - half)
              << QPointF(x + length, y) << QPointF(x + length - half, y + half) << QPointF(x + half, y + half);
    else
        shape << QPointF(x, y) << QPointF(x + half, y + half) << QPointF(x + half, y + length - half)
              << QPointF(x, y + length) << QPointF(x - half, y + length - half) << QPointF(x - half, y + half);
    return shape;
}

void drawSegment(QPainter &painter, const QPolygonF &shape, const QColor &color, bool glow)
{
    painter.setBrush(color);
    if (glow) {
        QColor halo = color;
        halo.setAlpha(70);
        painter.setPen(QPen(halo, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    } else {
        painter.setPen(Qt::NoPen);
    }
    painter.drawPolygon(shape);
}

// The bars of the spectrum, in blocks like a studio meter: green, then yellow, then red for the
// strongest levels. The blocks that are off stay faintly visible, as on the digits.
void drawSpectrum(QPainter &painter, const QRectF &area, const QVector<float> &bands, const QVector<float> &peaks)
{
    const int count = bands.size();
    if (count == 0 || area.width() < count * 3.0)
        return;
    const double gap = std::clamp(area.width() / count * 0.18, 1.0, 3.0);
    const double barWidth = (area.width() - gap * (count - 1)) / count;
    const double block = 3.0;
    const int rows = std::max(4, static_cast<int>(area.height() / (block + 1.0)));
    const double rowHeight = area.height() / rows;
    auto colorOf = [rows](int row) {
        const double t = (row + 1.0) / rows;
        return t < 0.6 ? QColor(0x4e, 0xe0, 0x78) : (t < 0.85 ? QColor(0xec, 0xcd, 0x3c) : QColor(0xe9, 0x4b, 0x3c));
    };
    painter.save();
    painter.setPen(Qt::NoPen);
    for (int b = 0; b < count; ++b) {
        const double x = area.left() + b * (barWidth + gap);
        const int lit = static_cast<int>(std::lround(std::clamp(bands[b], 0.0f, 1.0f) * rows));
        for (int row = 0; row < rows; ++row) {
            QColor color = colorOf(row);
            if (row >= lit)
                color.setAlpha(18);
            painter.setBrush(color);
            const double y = area.bottom() - (row + 1) * rowHeight;
            painter.drawRect(QRectF(x, y + 0.5, barWidth, rowHeight - 1.0));
        }
        if (b < peaks.size() && peaks[b] > 0.0f) {
            const int mark = std::clamp(static_cast<int>(std::lround(peaks[b] * rows)), 1, rows) - 1;
            if (mark >= lit) {
                painter.setBrush(QColor(235, 240, 235, 220));
                const double y = area.bottom() - (mark + 1) * rowHeight;
                painter.drawRect(QRectF(x, y + 0.5, barWidth, std::max(1.0, rowHeight * 0.4)));
            }
        }
    }
    painter.restore();
}

bool fitsSevenSegments(const QString &text)
{
    for (const QChar c : text) {
        if (!(c.isDigit() && c.unicode() < 128) && !QStringLiteral(":.- ").contains(c))
            return false;
    }
    return true;
}

// Draws `text` (digits, '-', ':', '.', ' ') in the area with a seven-segment look: the segments
// that are off stay visible, very dark, as on a real display. The text is shrunk to fit and
// aligned with `alignment`.
void drawSevenSegments(QPainter &painter, const QRectF &area, const QString &text, const QColor &on,
                       Qt::Alignment alignment)
{
    auto cellWidth = [](QChar c, double h) {
        if (c == QLatin1Char(':'))
            return h * 0.24;
        if (c == QLatin1Char('.'))
            return h * 0.2;
        if (c == QLatin1Char(' '))
            return h * 0.3;
        return h * 0.72;
    };
    auto total = [&](double h) {
        double sum = 0.0;
        for (const QChar c : text)
            sum += cellWidth(c, h);
        return sum;
    };
    double h = area.height();
    if (const double width = total(h); width > area.width() && width > 0.0)
        h *= area.width() / width;
    const double width = total(h);
    double x = area.left();
    if (alignment & Qt::AlignRight)
        x = area.right() - width;
    else if (alignment & Qt::AlignHCenter)
        x = area.left() + (area.width() - width) / 2.0;
    const double y = area.top() + (area.height() - h) / 2.0;
    const double t = h * 0.1;
    const double gap = t * 0.14;
    QColor off = on;
    off.setAlpha(13);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    for (const QChar c : text) {
        const double w = cellWidth(c, h);
        if (c == QLatin1Char(':')) {
            for (const double fy : {0.3, 0.7})
                drawSegment(painter, QPolygonF(QRectF(x + w / 2 - t / 2, y + h * fy - t / 2, t, t)), on, true);
        } else if (c == QLatin1Char('.')) {
            drawSegment(painter, QPolygonF(QRectF(x + w / 2 - t / 2, y + h - t, t, t)), on, true);
        } else if (c != QLatin1Char(' ')) {
            unsigned char lit = 0;
            if (c == QLatin1Char('-'))
                lit = 0x40;
            else if (c.isDigit())
                lit = kDigitSegments[c.digitValue()];
            const double margin = w * 0.1; // between two digits
            const double left = x + margin + t / 2, right = x + w - margin - t / 2;
            const double top = y + t / 2, middle = y + h / 2, bottom = y + h - t / 2;
            const double hLength = right - left - 2 * gap - t;
            const double vLength = (bottom - top) / 2.0 - 2 * gap - t;
            const QPolygonF shapes[7] = {
                segmentShape(true, left + gap + t / 2, top, hLength, t),                // a
                segmentShape(false, right, top + gap + t / 2, vLength, t),               // b
                segmentShape(false, right, middle + gap + t / 2, vLength, t),            // c
                segmentShape(true, left + gap + t / 2, bottom, hLength, t),              // d
                segmentShape(false, left, middle + gap + t / 2, vLength, t),             // e
                segmentShape(false, left, top + gap + t / 2, vLength, t),                // f
                segmentShape(true, left + gap + t / 2, middle, hLength, t),              // g
            };
            for (int i = 0; i < 7; ++i)
                drawSegment(painter, shapes[i], (lit >> i) & 1 ? on : off, (lit >> i) & 1);
        }
        x += w;
    }
    painter.restore();
}

} // namespace

DisplayPanel::DisplayPanel(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void DisplayPanel::setView(const View &view)
{
    if (view == m_view)
        return; // nothing to redraw: the clock only changes once a second
    m_view = view;
    update();
}

void DisplayPanel::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().window());

    const QRectF box = QRectF(rect()).adjusted(2, 2, -2, -2);
    QPainterPath path;
    path.addRoundedRect(box, 8, 8);
    QColor background = theme::kDisplay;
    if (m_view.warning && m_view.warningColor.isValid())
        background = m_view.warningColor.darker(220);
    painter.fillPath(path, background);
    painter.setPen(QPen(theme::kDisplayEdge, 1));
    painter.drawPath(path);

    const double h = box.height();
    const QRectF inner = box.adjusted(14, 8, -14, -8);
    // The spectrum bars take the room between the text and the countdown, if the panel is wide enough.
    const bool spectrum = !m_view.bands.isEmpty() && inner.width() >= 640;
    const double leftWidth = inner.width() * (spectrum ? 0.25 : 0.34);
    const double spectrumWidth = spectrum ? inner.width() * 0.2 : 0.0;
    const double rightWidth = inner.width() * 0.28;
    const QRectF left(inner.left(), inner.top(), leftWidth, inner.height());
    const QRectF bars(left.right() + 10, inner.top() + 4, std::max(0.0, spectrumWidth - 10), inner.height() - 8);
    const QRectF right(inner.right() - rightWidth, inner.top(), rightWidth, inner.height());
    const QRectF center(left.right() + spectrumWidth + 8, inner.top(), right.left() - left.right() - spectrumWidth - 16,
                        inner.height());

    const QColor text = m_view.warning ? theme::kWarningText : theme::kDisplayText;
    const QColor dim = QColor(text.red(), text.green(), text.blue(), 120);

    // Left: palette, title and status lines.
    QFont label = font();
    label.setPointSizeF(std::clamp(h / 11.0, 8.0, 12.0));
    QFont title = font();
    title.setBold(true);
    title.setPointSizeF(std::clamp(h / 7.5, 9.0, 17.0));
    const double labelLine = QFontMetricsF(label).lineSpacing();
    const double titleLine = QFontMetricsF(title).lineSpacing();
    painter.setFont(label);
    painter.setPen(dim);
    painter.drawText(QRectF(left.left(), left.top(), left.width(), labelLine), Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetricsF(label).elidedText(m_view.palette, Qt::ElideRight, left.width()));
    painter.setFont(title);
    painter.setPen(text);
    painter.drawText(QRectF(left.left(), left.top() + labelLine, left.width(), titleLine),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QFontMetricsF(title).elidedText(m_view.title, Qt::ElideRight, left.width()));
    painter.setFont(label);
    double y = left.bottom() - labelLine;
    for (const QString &line : {m_view.nextCue, m_view.stream, m_view.announce}) {
        if (line.isEmpty())
            continue;
        painter.setPen(text);
        painter.drawText(QRectF(left.left(), y, left.width(), labelLine), Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetricsF(label).elidedText(line, Qt::ElideRight, left.width()));
        y -= labelLine;
    }

    if (spectrum)
        drawSpectrum(painter, bars, m_view.bands, m_view.peaks);

    // Center: countdown in seven segments, progress bar, elapsed time.
    const QColor countdownColor = m_view.warning ? QColor(Qt::white) : (m_view.active ? text : dim);
    const double digitsHeight = std::min(center.height() * 0.5, center.width() / 6.0);
    const QRectF digits(center.left(), center.top(), center.width(), digitsHeight);
    if (m_view.active && m_view.looping) {
        QFont big = monoFont(10, true);
        big.setPixelSize(std::max(12, static_cast<int>(digitsHeight * 0.8)));
        painter.setFont(big);
        painter.setPen(countdownColor);
        painter.drawText(digits, Qt::AlignCenter, tr("LOOP"));
    } else {
        drawSevenSegments(painter, digits, m_view.active ? formatCountdown(m_view.remaining) : QStringLiteral("-0:00.0"),
                          countdownColor, Qt::AlignHCenter);
    }
    const double barY = digits.bottom() + std::max(4.0, center.height() * 0.05);
    const double barWidth = std::min(center.width(), digitsHeight * 6.0);
    const QRectF bar(center.center().x() - barWidth / 2, barY, barWidth, 4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(text.red(), text.green(), text.blue(), 38));
    painter.drawRoundedRect(bar, 2, 2);
    const bool timed = m_view.active && !m_view.looping && m_view.duration > 0.0;
    if (timed) {
        const double done = std::clamp(1.0 - m_view.remaining / m_view.duration, 0.0, 1.0);
        painter.setBrush(countdownColor);
        painter.drawRoundedRect(QRectF(bar.left(), bar.top(), std::max(4.0, bar.width() * done), bar.height()), 2, 2);
    }
    QString info;
    if (timed)
        info = tr("%1 / %2").arg(formatMinutes(m_view.duration - m_view.remaining), formatMinutes(m_view.duration));
    if (m_view.playing > 1)
        info += (info.isEmpty() ? QString() : QStringLiteral("  ·  ")) + tr("%1 playing").arg(m_view.playing);
    painter.setFont(label);
    painter.setPen(dim);
    painter.drawText(QRectF(center.left(), bar.bottom() + 2, center.width(), std::max(0.0, center.bottom() - bar.bottom() - 2)),
                     Qt::AlignHCenter | Qt::AlignTop, info);

    // Right: clock, date and week.
    const double clockLine = std::min(right.height() * 0.32, right.width() / 5.5);
    const QRectF clockArea(right.left(), right.top(), right.width(), clockLine);
    if (fitsSevenSegments(m_view.clock)) {
        drawSevenSegments(painter, clockArea, m_view.clock, text, Qt::AlignRight);
    } else {
        // A format with letters (AM/PM, month names...): the plain font.
        QFont clock = monoFont(10, true);
        clock.setPixelSize(std::max(10, static_cast<int>(std::min(clockLine * 0.9, right.width() / 5.0))));
        painter.setFont(clock);
        painter.setPen(text);
        painter.drawText(clockArea, Qt::AlignRight | Qt::AlignVCenter, m_view.clock);
    }
    painter.setFont(label);
    painter.setPen(dim);
    painter.drawText(QRectF(right.left(), right.top() + clockLine + 6, right.width(), labelLine),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QFontMetricsF(label).elidedText(m_view.date, Qt::ElideLeft, right.width()));
    painter.drawText(QRectF(right.left(), right.top() + clockLine + 6 + labelLine, right.width(), labelLine),
                     Qt::AlignRight | Qt::AlignVCenter, m_view.week);
}

} // namespace ojp
