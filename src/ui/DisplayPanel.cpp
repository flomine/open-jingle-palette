// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "DisplayPanel.h"

#include "Theme.h"

#include <QFontDatabase>
#include <QPainter>
#include <QPainterPath>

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

QFont monoFont(double pointSize, bool bold)
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(pointSize);
    font.setBold(bold);
    return font;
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
    const double leftWidth = inner.width() * 0.34;
    const double rightWidth = inner.width() * 0.28;
    const QRectF left(inner.left(), inner.top(), leftWidth, inner.height());
    const QRectF right(inner.right() - rightWidth, inner.top(), rightWidth, inner.height());
    const QRectF center(left.right() + 8, inner.top(), right.left() - left.right() - 16, inner.height());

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
    for (const QString &line : {m_view.stream, m_view.announce}) {
        if (line.isEmpty())
            continue;
        painter.setPen(text);
        painter.drawText(QRectF(left.left(), y, left.width(), labelLine), Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetricsF(label).elidedText(line, Qt::ElideRight, left.width()));
        y -= labelLine;
    }

    // Center: countdown.
    QString countdown = m_view.active ? formatCountdown(m_view.remaining) : QStringLiteral("-0:00.0");
    if (m_view.active && m_view.looping)
        countdown = tr("LOOP");
    QFont big = monoFont(10, true);
    const double fit = std::min(center.height() * 0.62, center.width() / (countdown.size() * 0.62));
    big.setPixelSize(std::max(12, static_cast<int>(fit)));
    painter.setFont(big);
    QColor countdownColor = m_view.active ? text : dim;
    if (m_view.warning)
        countdownColor = Qt::white;
    painter.setPen(countdownColor);
    painter.drawText(center, Qt::AlignCenter, countdown);

    // Right: clock, date and week.
    QFont clock = monoFont(10, true);
    clock.setPixelSize(std::max(10, static_cast<int>(std::min(right.height() * 0.36, right.width() / 5.0))));
    const double clockLine = QFontMetricsF(clock).height();
    painter.setFont(clock);
    painter.setPen(text);
    painter.drawText(QRectF(right.left(), right.top(), right.width(), clockLine), Qt::AlignRight | Qt::AlignVCenter,
                     m_view.clock);
    painter.setFont(label);
    painter.setPen(dim);
    painter.drawText(QRectF(right.left(), right.top() + clockLine, right.width(), labelLine),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QFontMetricsF(label).elidedText(m_view.date, Qt::ElideLeft, right.width()));
    painter.drawText(QRectF(right.left(), right.top() + clockLine + labelLine, right.width(), labelLine),
                     Qt::AlignRight | Qt::AlignVCenter, m_view.week);
}

} // namespace ojp
