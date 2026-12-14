// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "JingleButton.h"

#include "Theme.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTextLayout>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

QString formatRemaining(double seconds)
{
    const int total = static_cast<int>(std::ceil(std::max(0.0, seconds)));
    return QStringLiteral("-%1:%2").arg(total / 60).arg(total % 60, 2, 10, QLatin1Char('0'));
}

// Draws text centered in `rect`, wrapped on up to `maxLines` lines and
// elided on the last one.
void drawWrapped(QPainter &painter, const QRectF &rect, const QString &text, int maxLines)
{
    const QFontMetricsF metrics(painter.font());
    QTextLayout layout(text, painter.font());
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(option);
    QStringList lines;
    layout.beginLayout();
    for (;;) {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(rect.width());
        if (lines.size() == maxLines - 1) {
            lines.append(metrics.elidedText(text.mid(line.textStart()).simplified(), Qt::ElideRight, rect.width()));
            break;
        }
        lines.append(text.mid(line.textStart(), line.textLength()).trimmed());
    }
    layout.endLayout();

    const double lineHeight = metrics.lineSpacing();
    double y = rect.center().y() - lineHeight * lines.size() / 2.0;
    for (const QString &line : lines) {
        painter.drawText(QRectF(rect.left(), y, rect.width(), lineHeight), Qt::AlignCenter, line);
        y += lineHeight;
    }
}

// Mime type of a button being dragged: the number of its slot.
const QString kButtonMime = QStringLiteral("application/x-openjp-button");

bool hasLocalFiles(const QMimeData *mime)
{
    if (!mime || !mime->hasUrls())
        return false;
    const QList<QUrl> urls = mime->urls();
    return std::any_of(urls.begin(), urls.end(), [](const QUrl &u) { return u.isLocalFile(); });
}

} // namespace

JingleButton::JingleButton(int slot, QWidget *parent)
    : QWidget(parent)
    , m_slot(slot)
{
    setFocusPolicy(Qt::StrongFocus);
    setAcceptDrops(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void JingleButton::setView(const View &view)
{
    const bool changed = view.caption != m_view.caption || view.state != m_view.state
                         || view.fadingOut != m_view.fadingOut || view.loop != m_view.loop
                         || view.customGain != m_view.customGain || view.warning != m_view.warning
                         || view.modeBadge != m_view.modeBadge || view.noStop != m_view.noStop
                         || view.blinkOn != m_view.blinkOn || view.modeColor != m_view.modeColor
                         || view.color != m_view.color
                         || std::abs(view.position - m_view.position) > 0.04 || view.duration != m_view.duration
                         || view.start != m_view.start || view.end != m_view.end || view.effects != m_view.effects || view.normalized != m_view.normalized
                         || std::abs(view.remaining - m_view.remaining) > 0.04 || view.length != m_view.length;
    if (view.toolTip != m_view.toolTip)
        setToolTip(view.toolTip);
    m_view = view;
    if (changed)
        update();
}

void JingleButton::setAppearance(const Appearance &appearance)
{
    if (appearance == m_appearance)
        return;
    m_appearance = appearance;
    update();
}

void JingleButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().window());

    const QRectF box = QRectF(rect()).adjusted(2.5, 2.5, -2.5, -2.5);
    const double radius = std::min(8.0, box.height() / 6.0);
    using S = Player::SlotState;

    QColor fill;
    switch (m_view.state) {
    case S::Empty:
        fill = theme::kButtonEmpty;
        break;
    case S::Missing:
    case S::Error:
        fill = theme::kButtonMissing;
        break;
    case S::Playing:
        fill = m_view.fadingOut ? theme::kButtonFading : theme::kButtonPlaying;
        break;
    case S::Paused:
        fill = m_view.blinkOn ? theme::kButtonPaused : theme::kButtonReady;
        break;
    case S::Loading:
    case S::Ready:
        fill = m_view.color.isValid() ? m_view.color : theme::kButtonReady;
        break;
    }
    if (m_view.state == S::Paused && !m_view.blinkOn && m_view.color.isValid())
        fill = m_view.color;
    if (m_down && m_view.state != S::Playing)
        fill = fill.darker(125);

    QPainterPath path;
    path.addRoundedRect(box, radius, radius);
    painter.fillPath(path, fill);
    // While playing, a stripe keeps the custom colour visible.
    if (m_view.color.isValid() && (m_view.state == S::Playing || (m_view.state == S::Paused && m_view.blinkOn))) {
        painter.save();
        painter.setClipPath(path);
        painter.fillRect(QRectF(box.left(), box.top(), std::max(6.0, box.width() * 0.06), box.height()), m_view.color);
        painter.restore();
    }
    // Dark text on light colours.
    const bool lightFill = 0.299 * fill.red() + 0.587 * fill.green() + 0.114 * fill.blue() > 150.0;

    // Progress: the played part is darker.
    if ((m_view.state == S::Playing || m_view.state == S::Paused) && m_view.end > m_view.start) {
        const double ratio =
            std::clamp((m_view.position - m_view.start) / (m_view.end - m_view.start), 0.0, 1.0);
        painter.save();
        painter.setClipPath(path);
        painter.fillRect(QRectF(box.left(), box.top(), box.width() * ratio, box.height()), QColor(0, 0, 0, 70));
        painter.restore();
    }

    // Outline: focus, drop target, selection mode, end warning.
    QColor outline = QColor(255, 255, 255, 30);
    double outlineWidth = 1.0;
    if (m_view.modeColor.isValid()) {
        outline = m_view.modeColor;
        outlineWidth = 3.0;
    }
    if (m_view.warning) {
        outline = QColor(0xe5, 0x39, 0x35);
        outlineWidth = 4.0;
    }
    if (m_dropHover) {
        outline = theme::kAccent;
        outlineWidth = 3.0;
    }
    if (hasFocus() && outlineWidth < 2.0) {
        outline = QColor(255, 255, 255, 140);
        outlineWidth = 1.5;
    }
    painter.setPen(QPen(outline, outlineWidth));
    painter.drawRoundedRect(box.adjusted(outlineWidth / 2, outlineWidth / 2, -outlineWidth / 2, -outlineWidth / 2),
                            radius, radius);

    // Small labels in the corners.
    const double small = std::clamp(box.height() / 7.0, 7.0, 12.0);
    QFont smallFont = font();
    smallFont.setPointSizeF(small);
    painter.setFont(smallFont);
    painter.setPen(m_view.state == S::Empty ? theme::kTextDim.darker(130) : theme::kTextDim.lighter(115));
    const QRectF corner = box.adjusted(6, 3, -6, -3);
    if (lightFill)
        painter.setPen(QColor(0, 0, 0, 150));
    if (m_appearance.showNumbers)
        painter.drawText(corner, Qt::AlignLeft | Qt::AlignTop,
                         m_numberText.isEmpty() ? QString::number(m_slot + 1) : m_numberText);
    QStringList badges;
    if (!m_view.modeBadge.isEmpty())
        badges << m_view.modeBadge;
    if (m_view.noStop)
        badges << tr("KEEP");
    if (m_view.start > 0.0)
        badges << tr("CUE");
    if (m_view.customGain)
        badges << (m_appearance.volumeInPercent ? QStringLiteral("%") : QStringLiteral("dB"));
    if (m_view.normalized)
        badges << QStringLiteral("LU");
    if (m_view.effects)
        badges << QStringLiteral("FX");
    if (m_view.loop)
        badges << QStringLiteral("⟳");
    if (!badges.isEmpty())
        painter.drawText(corner, Qt::AlignRight | Qt::AlignTop, badges.join(QLatin1Char(' ')));
    if ((m_view.state == S::Playing || m_view.state == S::Paused) && m_view.duration > 0.0 && !m_view.loop) {
        painter.setPen(lightFill ? QColor(0x1b, 0x1e, 0x23) : theme::kText);
        painter.drawText(corner, Qt::AlignRight | Qt::AlignBottom, formatRemaining(m_view.remaining));
    } else if (m_view.state == S::Ready && m_view.duration > 0.0 && m_appearance.showLengths) {
        painter.drawText(corner, Qt::AlignRight | Qt::AlignBottom, formatRemaining(m_view.length).mid(1));
    }

    if (m_view.caption.isEmpty())
        return;

    // Caption, as large as the button allows.
    QFont captionFont = font();
    if (!m_appearance.fontFamily.isEmpty())
        captionFont.setFamily(m_appearance.fontFamily);
    captionFont.setBold(m_appearance.bold);
    // Keep the caption clear of the corner labels, with room for two lines.
    const double cornerLine = QFontMetricsF(smallFont).height();
    const QRectF textBox = box.adjusted(8, cornerLine + 2, -8, -(cornerLine + 2));
    const double maxPixels = std::max(9.0, m_appearance.maxPointSize * logicalDpiY() / 72.0);
    captionFont.setPixelSize(static_cast<int>(
        std::clamp(std::min(textBox.height() / 2.5, box.width() / 8.5), 9.0, maxPixels)));
    // Shrink the text rather than cut a long word in two.
    const QStringList words = m_view.caption.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    while (captionFont.pixelSize() > 9) {
        const QFontMetricsF metrics(captionFont);
        const bool fits = std::all_of(words.begin(), words.end(), [&](const QString &word) {
            return metrics.horizontalAdvance(word) <= textBox.width();
        });
        if (fits)
            break;
        captionFont.setPixelSize(captionFont.pixelSize() - 1);
    }
    painter.setFont(captionFont);
    QColor textColor = lightFill ? QColor(0x1b, 0x1e, 0x23) : theme::kText;
    if (m_view.state == S::Missing || m_view.state == S::Error)
        textColor = QColor(0xff, 0x9a, 0x9a);
    else if (m_view.state == S::Loading)
        textColor = theme::kTextDim;
    else if (m_view.state == S::Paused && m_view.blinkOn)
        textColor = QColor(0x1b, 0x1e, 0x23);
    painter.setPen(textColor);
    const int lines = std::clamp(static_cast<int>(textBox.height() / QFontMetricsF(captionFont).lineSpacing()), 1, 3);
    drawWrapped(painter, textBox, m_view.caption, lines);
    if (m_view.state == S::Missing || m_view.state == S::Error) {
        painter.setFont(smallFont);
        painter.drawText(corner, Qt::AlignHCenter | Qt::AlignBottom,
                         m_view.state == S::Missing ? tr("file not found") : tr("cannot be played"));
    }
}

void JingleButton::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        // A plain press plays at once. With Shift or Ctrl the button is picked up
        // instead, to be moved (Shift) or copied (Ctrl) by dragging it.
        if (event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier)) {
            m_dragCandidate = m_view.state != Player::SlotState::Empty;
            m_dragStart = event->position().toPoint();
            return;
        }
        m_down = true;
        update();
        emit pressed(m_slot);
    } else if (event->button() == Qt::RightButton) {
        emit contextMenuRequested(m_slot, event->globalPosition().toPoint());
    }
}

void JingleButton::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragCandidate || !(event->buttons() & Qt::LeftButton))
        return;
    if ((event->position().toPoint() - m_dragStart).manhattanLength() < QApplication::startDragDistance())
        return;
    m_dragCandidate = false;
    const bool copy = event->modifiers() & Qt::ControlModifier;
    auto *mime = new QMimeData;
    mime->setData(kButtonMime, QByteArray::number(m_slot));
    auto *drag = new QDrag(this);
    drag->setMimeData(mime);
    drag->setPixmap(grab().scaledToWidth(std::min(width(), 140), Qt::SmoothTransformation));
    drag->setHotSpot(drag->pixmap().rect().center());
    drag->exec(Qt::MoveAction | Qt::CopyAction, copy ? Qt::CopyAction : Qt::MoveAction);
}

void JingleButton::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_dragCandidate = false;
    if (event->button() == Qt::LeftButton && m_down) {
        m_down = false;
        update();
        emit released(m_slot);
    }
}

void JingleButton::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        && !event->isAutoRepeat() && event->modifiers() == Qt::NoModifier) {
        m_down = true;
        update();
        emit pressed(m_slot);
        return;
    }
    if (event->key() == Qt::Key_Menu) {
        emit contextMenuRequested(m_slot, mapToGlobal(rect().center()));
        return;
    }
    QWidget::keyPressEvent(event);
}

void JingleButton::keyReleaseEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        && !event->isAutoRepeat() && m_down) {
        m_down = false;
        update();
        emit released(m_slot);
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void JingleButton::dragEnterEvent(QDragEnterEvent *event)
{
    const QMimeData *mime = event->mimeData();
    const bool otherButton = mime->hasFormat(kButtonMime) && mime->data(kButtonMime).toInt() != m_slot;
    if (hasLocalFiles(mime) || otherButton) {
        m_dropHover = true;
        update();
        event->acceptProposedAction();
    }
}

void JingleButton::dragLeaveEvent(QDragLeaveEvent *)
{
    m_dropHover = false;
    update();
}

void JingleButton::dropEvent(QDropEvent *event)
{
    m_dropHover = false;
    update();
    if (event->mimeData()->hasFormat(kButtonMime)) {
        const int from = event->mimeData()->data(kButtonMime).toInt();
        const bool copy = event->proposedAction() == Qt::CopyAction;
        event->setDropAction(copy ? Qt::CopyAction : Qt::MoveAction);
        event->accept();
        if (from != m_slot)
            emit buttonDropped(from, m_slot, copy);
        return;
    }
    QStringList files;
    const QList<QUrl> urls = event->mimeData()->urls();
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            files << url.toLocalFile();
    }
    if (!files.isEmpty()) {
        event->acceptProposedAction();
        emit filesDropped(m_slot, files);
    }
}

} // namespace ojp
