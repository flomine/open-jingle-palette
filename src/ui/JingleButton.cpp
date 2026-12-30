// SPDX-License-Identifier: GPL-3.0-or-later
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
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

enum class Badge { Loop, Stop, Repeat, Hold, Keep, Cue, Volume, Level, Effects, Duck, Output, List, Random };

// Draws one indicator icon in the unit square, in the pen and brush already set.
void drawBadgeIcon(QPainter &painter, Badge badge, const QRectF &rect)
{
    painter.save();
    painter.translate(rect.topLeft());
    painter.scale(rect.width(), rect.height());
    const QColor ink(255, 255, 255, 240);
    QPen pen(ink, 0.13, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    auto filled = [&] {
        painter.setPen(Qt::NoPen);
        painter.setBrush(ink);
    };
    switch (badge) {
    case Badge::List:
        // The lines of a list, and a triangle that plays them.
        painter.drawLine(QPointF(0.14, 0.24), QPointF(0.86, 0.24));
        painter.drawLine(QPointF(0.14, 0.5), QPointF(0.46, 0.5));
        painter.drawLine(QPointF(0.14, 0.76), QPointF(0.46, 0.76));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.6, 0.42), QPointF(0.6, 0.88), QPointF(0.92, 0.65)});
        break;
    case Badge::Random:
        // The face of a die.
        painter.drawRoundedRect(QRectF(0.14, 0.14, 0.72, 0.72), 0.14, 0.14);
        filled();
        painter.drawEllipse(QPointF(0.33, 0.33), 0.06, 0.06);
        painter.drawEllipse(QPointF(0.5, 0.5), 0.06, 0.06);
        painter.drawEllipse(QPointF(0.67, 0.67), 0.06, 0.06);
        break;
    case Badge::Loop: {
        // A circular arrow: an arc of 280 degrees with a head at its end.
        const QRectF circle(0.14, 0.14, 0.72, 0.72);
        painter.drawArc(circle, 40 * 16, 280 * 16);
        const double angle = 320.0 * 3.14159265358979323846 / 180.0;
        const QPointF end(0.5 + 0.36 * std::cos(angle), 0.5 - 0.36 * std::sin(angle));
        const QPointF tangent(-std::sin(angle), -std::cos(angle));
        const QPointF normal(-tangent.y(), tangent.x());
        filled();
        painter.drawPolygon(QPolygonF{end + tangent * 0.2, end + normal * 0.17, end - normal * 0.17});
        break;
    }
    case Badge::Stop:
        filled();
        painter.drawRect(QRectF(0.25, 0.25, 0.5, 0.5));
        break;
    case Badge::Repeat:
        // Back to the start: a bar and a triangle pointing at it.
        painter.drawLine(QPointF(0.22, 0.2), QPointF(0.22, 0.8));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.82, 0.2), QPointF(0.82, 0.8), QPointF(0.34, 0.5)});
        break;
    case Badge::Hold:
        // Press and keep down: an arrow onto a bar.
        painter.drawLine(QPointF(0.5, 0.12), QPointF(0.5, 0.45));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.26, 0.42), QPointF(0.74, 0.42), QPointF(0.5, 0.72)});
        painter.setPen(pen);
        painter.drawLine(QPointF(0.22, 0.86), QPointF(0.78, 0.86));
        break;
    case Badge::Keep:
        // A padlock: the sound cannot be stopped by the usual ways.
        painter.drawArc(QRectF(0.3, 0.1, 0.4, 0.56), 0, 180 * 16);
        filled();
        painter.drawRoundedRect(QRectF(0.2, 0.44, 0.6, 0.42), 0.08, 0.08);
        break;
    case Badge::Cue:
        // A flag on a pole: the sound starts further in.
        painter.drawLine(QPointF(0.26, 0.1), QPointF(0.26, 0.9));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.26, 0.12), QPointF(0.84, 0.34), QPointF(0.26, 0.56)});
        break;
    case Badge::Volume:
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.12, 0.38), QPointF(0.3, 0.38), QPointF(0.5, 0.2), QPointF(0.5, 0.8),
                                      QPointF(0.3, 0.62), QPointF(0.12, 0.62)});
        painter.setPen(QPen(ink, 0.1, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(0.36, 0.3, 0.4, 0.4), -55 * 16, 110 * 16);
        painter.drawArc(QRectF(0.3, 0.16, 0.6, 0.68), -55 * 16, 110 * 16);
        break;
    case Badge::Level:
        // Equal bars: every sound brought to the same level.
        filled();
        for (double x : {0.17, 0.43, 0.69})
            painter.drawRoundedRect(QRectF(x, 0.22, 0.14, 0.56), 0.04, 0.04);
        break;
    case Badge::Duck:
        // An arrow pointing down onto a line: the others are lowered.
        painter.drawLine(QPointF(0.5, 0.1), QPointF(0.5, 0.58));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.22, 0.46), QPointF(0.78, 0.46), QPointF(0.5, 0.78)});
        painter.setPen(QPen(ink, 0.12, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(0.2, 0.9), QPointF(0.8, 0.9));
        break;
    case Badge::Output:
        // An arrow that leaves a box: the sound goes to another output.
        painter.drawPolyline(QPolygonF{QPointF(0.5, 0.16), QPointF(0.16, 0.16), QPointF(0.16, 0.84), QPointF(0.5, 0.84)});
        painter.drawLine(QPointF(0.4, 0.5), QPointF(0.66, 0.5));
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.62, 0.26), QPointF(0.94, 0.5), QPointF(0.62, 0.74)});
        break;
    case Badge::Effects:
        // A sparkle.
        filled();
        painter.drawPolygon(QPolygonF{QPointF(0.5, 0.06), QPointF(0.6, 0.4), QPointF(0.94, 0.5), QPointF(0.6, 0.6),
                                      QPointF(0.5, 0.94), QPointF(0.4, 0.6), QPointF(0.06, 0.5), QPointF(0.4, 0.4)});
        break;
    }
    painter.restore();
}

} // namespace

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
                         || view.start != m_view.start || view.end != m_view.end || view.effects != m_view.effects || view.duck != m_view.duck || view.normalized != m_view.normalized
                         || view.gainDb != m_view.gainDb || view.groupName != m_view.groupName
                         || view.outputs != m_view.outputs || view.sounds != m_view.sounds || view.randomSound != m_view.randomSound || view.preListen != m_view.preListen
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

QRectF JingleButton::sliderStrip() const
{
    const QRectF box = buttonBox();
    const double width = std::clamp(box.width() * 0.09, 12.0, 20.0);
    return QRectF(box.right() - width - 2.0, box.top() + 3.0, width, box.height() - 6.0);
}

QRectF JingleButton::sliderTrack() const
{
    const QRectF strip = sliderStrip();
    const double lock = strip.width();
    return QRectF(strip.left(), strip.top() + lock + 3.0, strip.width(), std::max(8.0, strip.height() - lock - 3.0));
}

void JingleButton::setGainFromPosition(double y)
{
    const QRectF track = sliderTrack();
    const double usable = std::max(1.0, track.height() - 8.0);
    const double ratio = std::clamp(1.0 - (y - track.top() - 4.0) / usable, 0.0, 1.0);
    double db = kSliderMinDb + ratio * (kSliderMaxDb - kSliderMinDb);
    db = std::round(db * 2.0) / 2.0; // half-decibel steps, which also makes 0 dB easy to hit
    if (db <= kSliderMinDb)
        db = kSliderMinDb;
    emit gainEdited(m_slot, db);
}

void JingleButton::paintSlider(QPainter &painter, bool lightFill)
{
    const QRectF strip = sliderStrip();
    const QRectF track = sliderTrack();
    const QColor ink = lightFill ? QColor(0, 0, 0, m_sliderLocked ? 90 : 190)
                                 : QColor(255, 255, 255, m_sliderLocked ? 90 : 210);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    // Padlock: a body with a shackle, closed when locked.
    const double side = strip.width();
    const QRectF body(strip.left() + side * 0.2, strip.top() + side * 0.45, side * 0.6, side * 0.45);
    painter.setPen(QPen(ink, 1.4));
    painter.setBrush(Qt::NoBrush);
    const QRectF shackle(body.left() + body.width() * 0.15, strip.top() + side * 0.1, body.width() * 0.7, side * 0.55);
    if (m_sliderLocked) {
        painter.drawArc(shackle, 0, 180 * 16);
        painter.drawLine(QPointF(shackle.left(), shackle.center().y()), QPointF(shackle.left(), body.top()));
        painter.drawLine(QPointF(shackle.right(), shackle.center().y()), QPointF(shackle.right(), body.top()));
    } else {
        painter.drawArc(shackle.translated(0, -side * 0.08), 0, 180 * 16);
        painter.drawLine(QPointF(shackle.left(), shackle.center().y() - side * 0.08),
                         QPointF(shackle.left(), body.top() - side * 0.02));
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(ink);
    painter.drawRoundedRect(body, 1.5, 1.5);
    // Track, the 0 dB mark and the handle.
    const double x = track.center().x();
    const double top = track.top() + 4.0;
    const double bottom = track.bottom() - 4.0;
    painter.setPen(QPen(ink, 2.0, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(x, top), QPointF(x, bottom));
    auto yFor = [&](double db) {
        const double ratio = std::clamp((db - kSliderMinDb) / (kSliderMaxDb - kSliderMinDb), 0.0, 1.0);
        return bottom - ratio * (bottom - top);
    };
    painter.setPen(QPen(ink, 1.0));
    painter.drawLine(QPointF(track.left() + 1.5, yFor(0.0)), QPointF(track.right() - 1.5, yFor(0.0)));
    painter.setPen(Qt::NoPen);
    painter.setBrush(m_sliderLocked ? ink : QColor(theme::kAccent));
    painter.drawRoundedRect(QRectF(track.left() + 1.0, yFor(m_view.gainDb) - 3.0, track.width() - 2.0, 6.0), 2.0, 2.0);
    painter.restore();
}

void JingleButton::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().window());

    const QRectF box = buttonBox();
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

    // Raised look: a shadow under the button, a gradient on its face, a light edge on top.
    // A pressed button or a playing one sinks: no shadow, the face moves down.
    const bool raised = m_appearance.raised && m_view.state != S::Empty;
    const bool sunk = m_down || m_view.state == S::Playing;
    const double lift = raised ? std::clamp(box.height() / 28.0, 1.5, 3.0) : 0.0;
    const QRectF face = !raised ? box : sunk ? box.adjusted(0, lift, 0, 0) : box.adjusted(0, 0, 0, -lift);
    QPainterPath path;
    path.addRoundedRect(face, radius, radius);
    if (raised) {
        if (!sunk) {
            QPainterPath shadow;
            shadow.addRoundedRect(box.adjusted(0, lift, 0, 0), radius, radius);
            painter.fillPath(shadow, QColor(0, 0, 0, 120));
        }
        QLinearGradient gradient(face.topLeft(), face.bottomLeft());
        gradient.setColorAt(0.0, sunk ? fill.darker(112) : fill.lighter(118));
        gradient.setColorAt(1.0, sunk ? fill.lighter(106) : fill.darker(118));
        painter.fillPath(path, gradient);
    } else {
        painter.fillPath(path, fill);
    }
    // While playing, a stripe keeps the custom colour visible.
    if (m_view.color.isValid() && (m_view.state == S::Playing || (m_view.state == S::Paused && m_view.blinkOn))) {
        painter.save();
        painter.setClipPath(path);
        painter.fillRect(QRectF(box.left(), box.top(), std::max(6.0, box.width() * 0.06), box.height()), m_view.color);
        painter.restore();
    }
    // Dark text on light colours: the ink with the better contrast on this background.
    const bool lightFill = theme::prefersDarkInk(fill);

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
    painter.drawRoundedRect(face.adjusted(outlineWidth / 2, outlineWidth / 2, -outlineWidth / 2, -outlineWidth / 2),
                            radius, radius);
    if (raised && !sunk && outlineWidth < 2.0) {
        // The light edge along the top of the face.
        painter.setPen(QPen(QColor(255, 255, 255, 70), 1.0));
        painter.drawLine(QPointF(face.left() + radius, face.top() + 1.5), QPointF(face.right() - radius, face.top() + 1.5));
    }

    // Small labels in the corners.
    const double small = std::clamp(box.height() / 7.0, 7.0, 12.0);
    QFont smallFont = font();
    smallFont.setPointSizeF(small);
    painter.setFont(smallFont);
    // The ink of the corner texts follows the background, so that it stays readable on any colour.
    if (m_view.state == S::Empty)
        painter.setPen(theme::kTextDim.darker(130));
    else
        painter.setPen(lightFill ? QColor(0x1b, 0x1e, 0x23, 220) : QColor(0xe8, 0xea, 0xed, 230));
    const double stripWidth = hasSlider() ? sliderStrip().width() : 0.0;
    const QRectF corner = box.adjusted(6, 3, -6 - stripWidth, -3);
    if (m_appearance.showNumbers)
        painter.drawText(corner, Qt::AlignLeft | Qt::AlignTop,
                         m_numberText.isEmpty() ? QString::number(m_slot + 1) : m_numberText);
    if (m_appearance.iconBadges) {
        QList<Badge> icons;
        if (m_view.mode == PlayMode::Normal)
            icons << Badge::Stop;
        else if (m_view.mode == PlayMode::AutoRepeat)
            icons << Badge::Repeat;
        else if (m_view.mode == PlayMode::Touch)
            icons << Badge::Hold;
        if (m_view.noStop)
            icons << Badge::Keep;
        if (m_view.start > 0.0)
            icons << Badge::Cue;
        if (m_view.customGain)
            icons << Badge::Volume;
        if (m_view.normalized)
            icons << Badge::Level;
        if (m_view.effects)
            icons << Badge::Effects;
        if (m_view.duck)
            icons << Badge::Duck;
        if (!m_view.outputs.isEmpty())
            icons << Badge::Output;
        if (!m_view.sounds.isEmpty())
            icons << (m_view.randomSound ? Badge::Random : Badge::List);
        if (m_view.loop)
            icons << Badge::Loop;
        if (!icons.isEmpty()) {
            // A dark disc behind each icon keeps it readable on any colour. They shrink
            // when there are many on a small button, and leave room for the number.
            const double room = corner.width() - (m_appearance.showNumbers ? 24.0 : 0.0);
            const double gap = 2.0;
            const double diameter = std::clamp((room - gap * (icons.size() - 1)) / icons.size(), 9.0, small * 1.7);
            double x = corner.right();
            for (int i = static_cast<int>(icons.size()) - 1; i >= 0; --i) {
                x -= diameter;
                const QRectF disc(x, corner.top(), diameter, diameter);
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0, 0, 0, 150));
                painter.drawEllipse(disc);
                drawBadgeIcon(painter, icons[i], disc.adjusted(diameter * 0.2, diameter * 0.2, -diameter * 0.2, -diameter * 0.2));
                x -= gap;
            }
            painter.setBrush(Qt::NoBrush);
            painter.setPen(lightFill ? QColor(0x1b, 0x1e, 0x23, 220) : QColor(0xe8, 0xea, 0xed, 230));
        }
    } else {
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
        if (m_view.duck)
            badges << tr("DUCK");
        if (!m_view.outputs.isEmpty())
            badges << QStringLiteral("→") + m_view.outputs;
        if (!m_view.sounds.isEmpty())
            badges << (m_view.randomSound ? QStringLiteral("?") : QStringLiteral("♫")) + m_view.sounds;
        if (m_view.loop)
            badges << QStringLiteral("⟳");
        if (!badges.isEmpty())
            painter.drawText(corner, Qt::AlignRight | Qt::AlignTop, badges.join(QLatin1Char(' ')));
    }
    if ((m_view.state == S::Playing || m_view.state == S::Paused) && m_view.duration > 0.0 && !m_view.loop) {
        painter.setPen(lightFill ? QColor(0x1b, 0x1e, 0x23) : theme::kTextOnColour);
        painter.drawText(corner, Qt::AlignRight | Qt::AlignBottom, formatRemaining(m_view.remaining));
    } else if (m_view.state == S::Ready && m_view.length > 0.0 && m_appearance.showLengths) {
        painter.drawText(corner, Qt::AlignRight | Qt::AlignBottom, formatRemaining(m_view.length).mid(1));
    }

    if (m_view.preListen) {
        // Headphones, at the top: this sound is heard by the operator only.
        const double size = small * 2.2;
        const QRectF disc(box.center().x() - size / 2.0, box.top() + 3.0, size, size);
        painter.save();
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme::kModePreListen);
        painter.drawEllipse(disc);
        painter.translate(disc.topLeft());
        painter.scale(size, size);
        painter.setPen(QPen(QColor(0x10, 0x20, 0x1e), 0.09, Qt::SolidLine, Qt::RoundCap));
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(0.24, 0.22, 0.52, 0.56), 0, 180 * 16);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0x10, 0x20, 0x1e));
        painter.drawRoundedRect(QRectF(0.18, 0.48, 0.17, 0.28), 0.06, 0.06);
        painter.drawRoundedRect(QRectF(0.65, 0.48, 0.17, 0.28), 0.06, 0.06);
        painter.restore();
    }
    if (!m_view.groupName.isEmpty()) {
        // Linked sounds: the name of the group, bottom left.
        painter.setFont(smallFont);
        painter.setPen(lightFill ? QColor(0x1b, 0x1e, 0x23, 200) : theme::kAccent.lighter(130));
        const QString name = QFontMetricsF(smallFont).elidedText(m_view.groupName, Qt::ElideRight,
                                                                   corner.width() * 0.5);
        painter.drawText(corner, Qt::AlignLeft | Qt::AlignBottom, name);
    }
    if (hasSlider())
        paintSlider(painter, lightFill);

    if (m_view.caption.isEmpty())
        return;

    // Caption, as large as the button allows.
    QFont captionFont = font();
    if (!m_appearance.fontFamily.isEmpty())
        captionFont.setFamily(m_appearance.fontFamily);
    captionFont.setBold(m_appearance.bold);
    // Keep the caption clear of the corner labels, with room for two lines.
    const double cornerLine = QFontMetricsF(smallFont).height();
    const QRectF textBox = box.adjusted(8, cornerLine + 2, -8 - stripWidth, -(cornerLine + 2));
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
    QColor textColor = lightFill ? QColor(0x1b, 0x1e, 0x23) : theme::kTextOnColour;
    if (m_view.state == S::Missing || m_view.state == S::Error)
        textColor = theme::kMissingText;
    else if (m_view.state == S::Loading)
        textColor = theme::kTextDim;
    else if (m_view.state == S::Paused && m_view.blinkOn)
        textColor = QColor(0x1b, 0x1e, 0x23);
    painter.setPen(textColor);
    const int lines = std::clamp(static_cast<int>(textBox.height() / QFontMetricsF(captionFont).lineSpacing()), 1, 3);
    drawWrapped(painter, textBox, m_view.caption, lines);
    if (m_view.state == S::Missing || m_view.state == S::Error) {
        const QString why = m_view.state == S::Missing ? tr("file not found") : tr("cannot be played");
        // Smaller rather than cut at both ends on a narrow button.
        QFont whyFont = smallFont;
        while (whyFont.pointSizeF() > 6 && QFontMetricsF(whyFont).horizontalAdvance(why) > corner.width())
            whyFont.setPointSizeF(whyFont.pointSizeF() - 0.5);
        painter.setFont(whyFont);
        painter.drawText(corner, Qt::AlignHCenter | Qt::AlignBottom,
                         QFontMetricsF(whyFont).elidedText(why, Qt::ElideRight, corner.width()));
    }
}

void JingleButton::mousePressEvent(QMouseEvent *event)
{
    if (hasSlider() && sliderStrip().contains(event->position())) {
        // Right-click locks or unlocks the slider; a locked one lets the press through
        // to the button, so that it still plays.
        if (event->button() == Qt::RightButton) {
            if (m_editingLocked)
                return;
            m_sliderLocked = !m_sliderLocked;
            update();
            return;
        }
        if (event->button() == Qt::LeftButton && !m_sliderLocked && sliderTrack().contains(event->position())
            && !(event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier))) {
            m_sliding = true;
            setGainFromPosition(event->position().y());
            return;
        }
        if (event->button() == Qt::LeftButton && !m_sliderLocked)
            return; // the padlock itself does nothing on a left click
    }
    if (event->button() == Qt::LeftButton) {
        // A plain press plays at once. With Shift or Ctrl the button is picked up
        // instead, to be moved (Shift) or copied (Ctrl) by dragging it.
        if (event->modifiers() & (Qt::ShiftModifier | Qt::ControlModifier)) {
            m_dragCandidate = m_view.state != Player::SlotState::Empty && !m_editingLocked;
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
    if (m_sliding) {
        setGainFromPosition(event->position().y());
        return;
    }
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
    if (event->button() == Qt::LeftButton && m_sliding) {
        m_sliding = false;
        return;
    }
    if (event->button() == Qt::LeftButton)
        m_dragCandidate = false;
    if (event->button() == Qt::LeftButton && m_down) {
        m_down = false;
        update();
        emit released(m_slot);
    }
}

void JingleButton::wheelEvent(QWheelEvent *event)
{
    if (!hasSlider() || m_sliderLocked || !sliderStrip().contains(event->position())) {
        event->ignore(); // a locked slider ignores the wheel
        return;
    }
    const int notches = event->angleDelta().y() / 120;
    if (notches == 0)
        return;
    emit gainEdited(m_slot, std::clamp(m_view.gainDb + notches * 0.5, kSliderMinDb, kSliderMaxDb));
    event->accept();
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
