// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "CueScreen.h"

#include "Theme.h"

#include <QPainter>
#include <QPushButton>

#include <algorithm>

namespace ojp {

namespace {

// Draws a text as large as it fits in the area, up to `size` pixels, and returns the height used.
double drawFitted(QPainter &painter, const QRectF &area, const QString &text, double size, bool bold,
                  const QColor &color, int flags = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap)
{
    if (text.isEmpty() || area.height() < 8.0)
        return 0.0;
    QFont font = painter.font();
    font.setBold(bold);
    QRectF used;
    for (double pixels = size;; pixels *= 0.9) {
        font.setPixelSize(std::max(9, static_cast<int>(pixels)));
        used = QFontMetricsF(font).boundingRect(area, flags, text);
        if ((used.height() <= area.height() && used.width() <= area.width()) || pixels <= 10.0)
            break;
    }
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(area, flags, text);
    return used.height();
}

} // namespace

CueScreen::CueScreen(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("cueScreen"));
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);
    m_go = new QPushButton(tr("GO"), this);
    m_go->setObjectName(QStringLiteral("screenGo"));
    m_go->setFocusPolicy(Qt::NoFocus);
    m_go->setStyleSheet(QStringLiteral(
        "QPushButton { background: #2e9e47; color: white; font-size: 44px; font-weight: bold; border-radius: 10px; }"
        "QPushButton:pressed { background: #23773a; } QPushButton:disabled { background: #2a2e35; color: #5b616b; }"));
    connect(m_go, &QPushButton::clicked, this, &CueScreen::goPressed);
    m_close = new QPushButton(tr("Close (F11)"), this);
    m_close->setFocusPolicy(Qt::NoFocus);
    connect(m_close, &QPushButton::clicked, this, &CueScreen::closed);
}

void CueScreen::setView(const View &view)
{
    if (view == m_view)
        return;
    m_view = view;
    m_go->setEnabled(view.canGo);
    update();
}

void CueScreen::resizeEvent(QResizeEvent *)
{
    const int margin = height() / 30;
    const QSize close = m_close->sizeHint();
    const int goHeight = std::max(70, height() / 7);
    const int goWidth = std::max(180, width() / 5);
    m_go->setGeometry(width() - margin - goWidth, height() - margin - goHeight, goWidth, goHeight);
    m_close->setGeometry(width() - margin - goWidth - margin - close.width(), height() - margin - close.height(),
                         close.width(), close.height());
}

void CueScreen::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), theme::kDisplay);
    const double h = height();
    const double margin = h / 30.0;
    const double left = margin;
    const double right = width() - margin;
    const double full = right - left;

    // Top: what was played, the time left and the clock.
    const double topHeight = h * 0.16;
    const double side = full * 0.3;
    drawFitted(painter, QRectF(left, margin, full - side - margin, topHeight * 0.5), m_view.now, h * 0.045, false,
               theme::kTextDim);
    drawFitted(painter, QRectF(left, margin + topHeight * 0.5, full - side - margin, topHeight * 0.45), m_view.sound,
               h * 0.045, false, theme::kDisplayText, Qt::AlignLeft | Qt::AlignTop | Qt::TextSingleLine);
    if (m_view.warning)
        painter.fillRect(QRectF(right - side, margin, side, topHeight * 0.66), QColor(0xb7, 0x1c, 0x1c));
    drawFitted(painter, QRectF(right - side, margin, side, topHeight * 0.66), m_view.countdown, h * 0.1, true,
               m_view.warning ? QColor(Qt::white) : theme::kDisplayText,
               Qt::AlignRight | Qt::AlignVCenter | Qt::TextSingleLine);
    drawFitted(painter, QRectF(right - side, margin + topHeight * 0.68, side, topHeight * 0.3), m_view.clock, h * 0.04,
               false, theme::kTextDim, Qt::AlignRight | Qt::AlignTop | Qt::TextSingleLine);
    double y = margin + topHeight + margin * 0.5;
    painter.setPen(QPen(theme::kDisplayEdge, 2.0));
    painter.drawLine(QPointF(left, y), QPointF(right, y));
    y += margin * 0.7;

    // Middle: the next cue. The line it waits for is the largest text.
    const double bottom = h - margin - std::max(70.0, h / 7.0) - margin * 0.7;
    const QString title = m_view.script.isEmpty() ? m_view.next : m_view.next + QStringLiteral("   ·   ") + m_view.script;
    y += drawFitted(painter, QRectF(left, y, full, (bottom - y) * 0.25), title, h * 0.07, true, theme::kDisplayText)
         + margin * 0.5;
    if (!m_view.follow.isEmpty())
        y += drawFitted(painter, QRectF(left, y, full, h * 0.05), m_view.follow, h * 0.035, false, theme::kAccent)
             + margin * 0.3;
    const double lineShare = m_view.note.isEmpty() ? 1.0 : 0.55;
    if (!m_view.line.isEmpty())
        y += drawFitted(painter, QRectF(left, y, full, (bottom - y) * lineShare), m_view.line, h * 0.11,
                        true, theme::kText)
             + margin * 0.6;
    drawFitted(painter, QRectF(left, y, full, bottom - y), m_view.note, h * 0.06, false, QColor(0xff, 0xc1, 0x07));

    // Bottom: the cues after it and the last message, on the left of the button.
    const double low = bottom + margin * 0.7;
    const double lowWidth = m_close->x() - left - margin;
    const double lowHeight = h - margin - low;
    drawFitted(painter, QRectF(left, low, lowWidth, lowHeight * 0.68), m_view.after.join(QLatin1Char('\n')), h * 0.032,
               false, theme::kTextDim, Qt::AlignLeft | Qt::AlignTop);
    drawFitted(painter, QRectF(left, low + lowHeight * 0.72, lowWidth, lowHeight * 0.28), m_view.message, h * 0.028,
               false, theme::kDisplayText, Qt::AlignLeft | Qt::AlignTop | Qt::TextSingleLine);
}

} // namespace ojp
