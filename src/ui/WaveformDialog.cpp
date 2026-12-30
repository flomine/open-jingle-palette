// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "WaveformDialog.h"

#include "Theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

constexpr double kGrab = 7.0;        // pixels around a marker that catch the mouse
constexpr double kMinRegion = 0.05;  // the played region is never shorter than this
constexpr double kMinView = 0.02;    // the closest zoom, in seconds across the view

QString seconds(double value)
{
    return QStringLiteral("%1 s").arg(QString::number(value, 'f', 2));
}

} // namespace

// ---------------------------------------------------------------------------
// WaveformView

WaveformView::WaveformView(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(150);
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void WaveformView::setAnalysis(const AnalysisQueue::Result &analysis)
{
    m_analysis = analysis;
    m_message.clear();
    zoomToFit();
}

void WaveformView::setJingle(const Jingle &jingle)
{
    m_jingle = jingle;
    update();
}

void WaveformView::setPlayhead(double secondsValue)
{
    if (std::abs(secondsValue - m_cursor) < 1e-3)
        return;
    m_cursor = secondsValue;
    update();
}

void WaveformView::setMessage(const QString &text)
{
    m_message = text;
    update();
}

double WaveformView::duration() const
{
    return m_analysis ? m_analysis->duration : 0.0;
}

double WaveformView::regionEnd() const
{
    return m_jingle.endSeconds > 0.0 ? std::min(m_jingle.endSeconds, duration()) : duration();
}

void WaveformView::setView(double start, double length)
{
    const double total = std::max(duration(), kMinView);
    length = std::clamp(length, std::min(kMinView, total), total);
    start = std::clamp(start, 0.0, total - length);
    if (start == m_viewStart && length == m_viewLength)
        return;
    m_viewStart = start;
    m_viewLength = length;
    update();
    emit viewChanged();
}

void WaveformView::zoom(double factor, double anchorSeconds)
{
    const double newLength = m_viewLength * factor;
    const double ratio = m_viewLength > 0.0 ? (anchorSeconds - m_viewStart) / m_viewLength : 0.5;
    setView(anchorSeconds - ratio * newLength, newLength);
}

void WaveformView::zoomToFit()
{
    m_viewStart = 0.0;
    m_viewLength = std::max(duration(), kMinView);
    update();
    emit viewChanged();
}

void WaveformView::zoomToRegion()
{
    const double start = m_jingle.startSeconds;
    const double end = regionEnd();
    const double margin = (end - start) * 0.05;
    setView(start - margin, end - start + 2.0 * margin);
}

double WaveformView::timeAt(double x) const
{
    return m_viewStart + x / std::max(1, width()) * m_viewLength;
}

double WaveformView::xAt(double secondsValue) const
{
    return (secondsValue - m_viewStart) / m_viewLength * width();
}

double WaveformView::handleTime(Handle handle) const
{
    switch (handle) {
    case Handle::Start:
        return m_jingle.startSeconds;
    case Handle::End:
        return regionEnd();
    case Handle::Offset:
        return m_jingle.startSeconds + m_jingle.offsetSeconds;
    case Handle::FadeIn:
        return m_jingle.startSeconds + m_jingle.effects.fadeIn;
    case Handle::FadeOut:
        return regionEnd() - m_jingle.effects.fadeOut;
    case Handle::LoopFrom:
        return m_jingle.loopFrom;
    case Handle::LoopTo:
        return m_jingle.loopTo;
    case Handle::Marker:
        return m_marker >= 0 && m_marker < m_jingle.markers.size() ? m_jingle.markers[m_marker].seconds : 0.0;
    case Handle::None:
        break;
    }
    return 0.0;
}

void WaveformView::moveHandle(Handle handle, double t)
{
    const double total = duration();
    const double start = m_jingle.startSeconds;
    const double end = regionEnd();
    switch (handle) {
    case Handle::Start: {
        // The offset and the fades keep their lengths; the region may not get too short.
        const double newStart = std::clamp(t, 0.0, end - kMinRegion);
        m_jingle.startSeconds = std::round(newStart * 100.0) / 100.0;
        break;
    }
    case Handle::End: {
        const double newEnd = std::clamp(t, start + kMinRegion, total);
        // At the very end of the file, "play to the end" is stored as 0.
        m_jingle.endSeconds = newEnd >= total - 0.005 ? 0.0 : std::round(newEnd * 100.0) / 100.0;
        break;
    }
    case Handle::Offset:
        m_jingle.offsetSeconds = std::round(std::clamp(t - start, 0.0, end - start - kMinRegion) * 100.0) / 100.0;
        break;
    case Handle::FadeIn:
        m_jingle.effects.fadeIn = std::round(std::clamp(t - start, 0.0, std::min(Effects::kMaxFadeSeconds, end - start)) * 10.0) / 10.0;
        break;
    case Handle::FadeOut:
        m_jingle.effects.fadeOut = std::round(std::clamp(end - t, 0.0, std::min(Effects::kMaxFadeSeconds, end - start)) * 10.0) / 10.0;
        break;
    case Handle::LoopFrom:
        m_jingle.loopFrom = std::round(std::clamp(t, start, std::max(start, m_jingle.loopTo - 2.0 * kMinRegion)) * 100.0) / 100.0;
        break;
    case Handle::LoopTo:
        m_jingle.loopTo = std::round(std::clamp(t, std::min(end, m_jingle.loopFrom + 2.0 * kMinRegion), end) * 100.0) / 100.0;
        break;
    case Handle::Marker:
        if (m_marker < 0 || m_marker >= m_jingle.markers.size())
            return;
        m_jingle.markers[m_marker].seconds = std::round(std::clamp(t, 0.0, total) * 100.0) / 100.0;
        break;
    case Handle::None:
        return;
    }
    update();
    emit jingleEdited();
}

WaveformView::Handle WaveformView::handleAt(const QPoint &pos) const
{
    if (!m_analysis)
        return Handle::None;
    // The fade handles live on the upper part of the view, the others on the full height.
    const bool upper = pos.y() < height() * 0.35;
    Handle best = Handle::None;
    double bestDistance = kGrab + 1.0;
    auto consider = [&](Handle handle, bool allowed) {
        if (!allowed)
            return;
        const double distance = std::abs(xAt(handleTime(handle)) - pos.x());
        if (distance < bestDistance) {
            bestDistance = distance;
            best = handle;
        }
    };
    consider(Handle::FadeIn, upper);
    consider(Handle::FadeOut, upper);
    consider(Handle::LoopFrom, m_jingle.hasLoopPart());
    consider(Handle::LoopTo, m_jingle.hasLoopPart());
    consider(Handle::Start, true);
    consider(Handle::End, true);
    consider(Handle::Offset, !upper);
    if (best == Handle::None && markerAt(pos) >= 0)
        best = Handle::Marker;
    return best;
}

int WaveformView::markerAt(const QPoint &pos) const
{
    int best = -1;
    double bestDistance = kGrab + 1.0;
    for (int i = 0; i < m_jingle.markers.size(); ++i) {
        const double distance = std::abs(xAt(m_jingle.markers[i].seconds) - pos.x());
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

void WaveformView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    m_dragging = handleAt(event->position().toPoint());
    m_marker = m_dragging == Handle::Marker ? markerAt(event->position().toPoint()) : -1;
    if (m_dragging != Handle::None)
        moveHandle(m_dragging, timeAt(event->position().x()));
}

void WaveformView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragging != Handle::None) {
        moveHandle(m_dragging, timeAt(event->position().x()));
        return;
    }
    const Handle over = handleAt(event->position().toPoint());
    setCursor(over == Handle::None ? Qt::ArrowCursor : Qt::SplitHCursor);
}

void WaveformView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const bool marker = m_dragging == Handle::Marker;
    m_dragging = Handle::None;
    m_marker = -1;
    if (marker) {
        m_jingle.sortMarkers(); // only now: its place in the list may not change under the mouse
        emit jingleEdited();
    }
}

void WaveformView::wheelEvent(QWheelEvent *event)
{
    if (!m_analysis)
        return;
    const double notches = event->angleDelta().y() / 120.0;
    if (notches == 0.0)
        return;
    if (event->modifiers() & Qt::ShiftModifier)
        setView(m_viewStart - notches * m_viewLength * 0.15, m_viewLength);
    else
        zoom(std::pow(0.8, notches), timeAt(event->position().x()));
    event->accept();
}

void WaveformView::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), theme::kDisplay);
    if (!m_analysis) {
        painter.setPen(theme::kTextDim);
        painter.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap, m_message);
        return;
    }
    const Analysis &data = *m_analysis;
    const double mid = height() / 2.0;
    const double scale = mid - 4.0;
    const double start = m_jingle.startSeconds;
    const double end = regionEnd();

    // Outside the played region the sound is dimmed.
    const double xStart = xAt(start);
    const double xEnd = xAt(end);
    painter.fillRect(QRectF(0, 0, std::max(0.0, xStart), height()), QColor(0, 0, 0, 120));
    painter.fillRect(QRectF(std::min<double>(width(), xEnd), 0, width(), height()), QColor(0, 0, 0, 120));

    if (m_jingle.hasLoopPart()) {
        const double from = xAt(m_jingle.loopFrom);
        painter.fillRect(QRectF(from, 0, xAt(m_jingle.loopTo) - from, height()), QColor(0xb3, 0x88, 0xff, 45));
    }

    // Waveform: one line per pixel column, from the lowest to the highest sample in it.
    const double bucket = data.bucketSeconds();
    const int count = static_cast<int>(data.maximum.size());
    for (int x = 0; x < width(); ++x) {
        const double t0 = timeAt(x);
        const double t1 = timeAt(x + 1);
        int first = static_cast<int>(std::floor(t0 / bucket));
        int last = static_cast<int>(std::floor(t1 / bucket));
        if (last < first)
            last = first;
        if (first >= count || last < 0)
            continue;
        first = std::max(first, 0);
        last = std::min(last, count - 1);
        float low = 0.0f;
        float high = 0.0f;
        for (int i = first; i <= last; ++i) {
            low = std::min(low, data.minimum[static_cast<size_t>(i)]);
            high = std::max(high, data.maximum[static_cast<size_t>(i)]);
        }
        const bool inside = t0 >= start && t0 <= end;
        painter.setPen(inside ? theme::kDisplayText : theme::kTextDim.darker(130));
        painter.drawLine(QPointF(x + 0.5, mid - high * scale - 0.5), QPointF(x + 0.5, mid - low * scale + 0.5));
    }
    painter.setPen(QColor(255, 255, 255, 40));
    painter.drawLine(0, static_cast<int>(mid), width(), static_cast<int>(mid));

    // Fades: the shape of the gain over the waveform.
    auto drawFade = [&](double from, double length, bool rising) {
        if (length <= 0.0)
            return;
        QPainterPath path;
        const int steps = 40;
        for (int i = 0; i <= steps; ++i) {
            const double p = static_cast<double>(i) / steps;
            const double gain = fadeGain(m_jingle.effects.fadeCurve, static_cast<float>(rising ? p : 1.0 - p));
            const QPointF point(xAt(from + p * length), height() * 0.06 + (1.0 - gain) * height() * 0.25);
            if (i == 0)
                path.moveTo(point);
            else
                path.lineTo(point);
        }
        painter.setPen(QPen(theme::kAccent, 1.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
    };
    drawFade(start, m_jingle.effects.fadeIn, true);
    drawFade(end - m_jingle.effects.fadeOut, m_jingle.effects.fadeOut, false);

    // Time ruler along the bottom.
    painter.setPen(theme::kTextDim);
    const double rawStep = m_viewLength / std::max(1.0, width() / 90.0);
    double step = std::pow(10.0, std::floor(std::log10(rawStep)));
    for (const double multiple : {1.0, 2.0, 5.0, 10.0}) {
        if (step * multiple >= rawStep) {
            step *= multiple;
            break;
        }
    }
    for (double t = std::ceil(m_viewStart / step) * step; t < m_viewStart + m_viewLength; t += step) {
        const double x = xAt(t);
        painter.drawLine(QPointF(x, height() - 14.0), QPointF(x, height() - 10.0));
        painter.drawText(QPointF(x + 3.0, height() - 2.0), QString::number(t, 'f', step < 1.0 ? 2 : (step < 10.0 ? 1 : 0)));
    }

    // The places that fire a cue: a flag in the middle of the height.
    for (int i = 0; i < m_jingle.markers.size(); ++i) {
        const Marker &marker = m_jingle.markers[i];
        const double x = xAt(marker.seconds);
        if (x < -2 || x > width() + 2)
            continue;
        const QColor color = marker.cueId.isEmpty() ? theme::kTextDim : QColor(0xff, 0x8a, 0x3d);
        painter.setPen(QPen(color, 1.5, Qt::DashLine));
        painter.drawLine(QPointF(x, 0), QPointF(x, height() - 14.0));
        const double y = height() * 0.5 - 7.0;
        painter.setBrush(color);
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(QPolygonF({QPointF(x, y), QPointF(x + 10.0, y + 5.0), QPointF(x, y + 10.0)}));
        painter.setPen(color);
        const QString text = marker.name.isEmpty() ? QString::number(i + 1) : marker.name;
        const QString shown = painter.fontMetrics().elidedText(text, Qt::ElideRight, 120);
        const QRectF label(x + 11.0, y - 3.0, painter.fontMetrics().horizontalAdvance(shown) + 6.0, 16.0);
        painter.fillRect(label, theme::kDisplay); // readable over the waveform
        painter.drawText(label, Qt::AlignCenter, shown);
    }

    // Start, end, offset, fades and the repeated part.
    auto line = [&](Handle handle, const QColor &color, const QString &label, bool top) {
        const double x = xAt(handleTime(handle));
        if (x < -2 || x > width() + 2)
            return;
        painter.setPen(QPen(color, 2.0));
        painter.drawLine(QPointF(x, 0), QPointF(x, height() - 14.0));
        painter.setBrush(color);
        painter.setPen(Qt::NoPen);
        double y = top ? 0.0 : height() - 34.0;
        // The offset often sits just after the start: its word goes above, so both can be read.
        if (handle == Handle::Offset
            && x - xAt(handleTime(Handle::Start)) < painter.fontMetrics().horizontalAdvance(tr("Start")) + 16.0)
            y -= 18.0;
        painter.drawRect(QRectF(x - 4.0, y, 8.0, 14.0));
        painter.setPen(color);
        // As wide as the word, which is longer in some languages.
        const double wide = painter.fontMetrics().horizontalAdvance(label) + 2.0;
        const bool flip = x + 6.0 + wide > width();
        painter.drawText(QRectF(flip ? x - 6.0 - wide : x + 6.0, y, wide, 14.0),
                         (flip ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter, label);
    };
    line(Handle::Start, QColor(0x4c, 0xd9, 0x64), tr("Start"), false);
    line(Handle::End, QColor(0xff, 0x6b, 0x6b), tr("End"), false);
    if (m_jingle.offsetSeconds > 0.0 || m_dragging == Handle::Offset)
        line(Handle::Offset, QColor(0xff, 0xc1, 0x07), tr("Offset"), false);
    if (m_jingle.hasLoopPart()) {
        const QColor violet(0xb3, 0x88, 0xff);
        line(Handle::LoopFrom, violet, tr("Repeat"), false);
        line(Handle::LoopTo, violet, tr("Back"), false);
    }
    if (m_jingle.effects.fadeIn > 0.0 || m_dragging == Handle::FadeIn)
        line(Handle::FadeIn, theme::kAccent, tr("Fade in"), true);
    if (m_jingle.effects.fadeOut > 0.0 || m_dragging == Handle::FadeOut)
        line(Handle::FadeOut, theme::kAccent, tr("Fade out"), true);

    if (m_cursor >= 0.0) {
        const double x = xAt(m_cursor);
        painter.setPen(QPen(Qt::white, 1.5));
        painter.drawLine(QPointF(x, 0), QPointF(x, height()));
    }
}

// ---------------------------------------------------------------------------
// WaveformDialog

WaveformDialog::WaveformDialog(const Jingle &jingle, AnalysisQueue &analysis,
                               std::function<void(const Jingle &)> preview, std::function<void()> playToggle,
                               std::function<double()> position, const CueChoices &cues, QWidget *parent)
    : QDialog(parent)
    , m_analysis(analysis)
    , m_original(jingle)
    , m_preview(std::move(preview))
    , m_position(std::move(position))
    , m_cues(cues)
{
    setWindowTitle(tr("Waveform – %1").arg(jingle.caption()));
    auto *layout = new QVBoxLayout(this);

    m_view = new WaveformView(this);
    m_view->setJingle(jingle);
    layout->addWidget(m_view, 1);
    m_scroll = new QScrollBar(Qt::Horizontal, this);
    layout->addWidget(m_scroll);

    auto *help = new QLabel(tr("Drag the markers: start and end (full height), offset (lower part), fade in and "
                               "fade out (upper part). Wheel: zoom. Shift + wheel: scroll."),
                            this);
    help->setWordWrap(true);
    help->setStyleSheet(QStringLiteral("color: %1").arg(theme::kTextDim.name()));
    layout->addWidget(help);
    m_readout = new QLabel(this);
    layout->addWidget(m_readout);

    auto *repeat = new QHBoxLayout;
    m_repeat = new QCheckBox(tr("Repeat a part of the sound (violet markers)"), this);
    m_repeat->setChecked(jingle.hasLoopPart());
    m_repeat->setEnabled(!jingle.effects.reverse);
    repeat->addWidget(m_repeat);
    m_repeatCount = new QSpinBox(this);
    m_repeatCount->setRange(0, Jingle::kMaxLoopCount);
    m_repeatCount->setSpecialValueText(tr("until a cue ends it"));
    m_repeatCount->setSuffix(tr(" times"));
    m_repeatCount->setValue(jingle.loopCount);
    m_repeatCount->setEnabled(jingle.hasLoopPart());
    m_repeatCount->setToolTip(tr("How many times the part is played before the rest of the sound. At 0, it is repeated "
                                 "until a cue, a group or the menu of the button says “Finish the repeated part”."));
    repeat->addWidget(m_repeatCount);
    repeat->addStretch(1);
    layout->addLayout(repeat);
    connect(m_repeat, &QCheckBox::toggled, this, &WaveformDialog::setRepeats);
    connect(m_repeatCount, &QSpinBox::valueChanged, this, [this](int count) {
        Jingle edit = m_view->jingle();
        edit.loopCount = count;
        change(edit);
    });

    auto *markers = new QHBoxLayout;
    m_markers = new QTableWidget(0, 3, this);
    m_markers->setHorizontalHeaderLabels({tr("Marker at"), tr("Name"), tr("Cue it fires")});
    m_markers->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_markers->setColumnWidth(0, 110);
    m_markers->setColumnWidth(1, 200);
    m_markers->verticalHeader()->hide();
    m_markers->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_markers->setFixedHeight(120);
    markers->addWidget(m_markers, 1);
    auto *markerButtons = new QVBoxLayout;
    auto *add = new QPushButton(tr("Add a marker"), this);
    add->setToolTip(tr("Where the sound is playing, or in the middle of what is shown"));
    auto *remove = new QPushButton(tr("Remove"), this);
    for (QPushButton *button : {add, remove}) {
        button->setAutoDefault(false);
        markerButtons->addWidget(button);
    }
    markerButtons->addStretch(1);
    markers->addLayout(markerButtons);
    layout->addLayout(markers);
    connect(add, &QPushButton::clicked, this, &WaveformDialog::addMarker);
    connect(remove, &QPushButton::clicked, this, &WaveformDialog::removeMarker);
    fillMarkers();

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    auto addButton = [&](const QString &text, std::function<void()> action) {
        auto *button = buttons->addButton(text, QDialogButtonBox::ActionRole);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, std::move(action));
    };
    addButton(tr("Play / Stop"), [playToggle] {
        if (playToggle)
            playToggle();
    });
    addButton(tr("Zoom in"), [this] { m_view->zoom(0.5, m_view->viewStart() + m_view->viewLength() / 2.0); });
    addButton(tr("Zoom out"), [this] { m_view->zoom(2.0, m_view->viewStart() + m_view->viewLength() / 2.0); });
    addButton(tr("Whole sound"), [this] { m_view->zoomToFit(); });
    addButton(tr("Played part"), [this] { m_view->zoomToRegion(); });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_view, &WaveformView::jingleEdited, this, &WaveformDialog::edited);
    connect(m_view, &WaveformView::viewChanged, this, &WaveformDialog::updateScrollBar);
    connect(m_scroll, &QScrollBar::valueChanged, this, [this](int value) {
        if (!m_updatingScroll)
            m_view->setView(value / 1000.0, m_view->viewLength());
    });
    connect(&m_analysis, &AnalysisQueue::finished, this, [this](const QString &path, bool) {
        if (path == m_original.path)
            loadAnalysis();
    });
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, [this] { m_view->setPlayhead(m_position ? m_position() : -1.0); });
    m_timer->start(40);

    updateReadout();
    loadAnalysis();
    resize(860, 560);
}

void WaveformDialog::reject()
{
    // Also reached with Escape: put back what the preview changed.
    if (m_preview)
        m_preview(m_original);
    QDialog::reject();
}

void WaveformDialog::loadAnalysis()
{
    if (const auto result = m_analysis.cached(m_original.path)) {
        m_view->setAnalysis(result);
        updateScrollBar();
        updateReadout();
        return;
    }
    if (!QFileInfo(m_original.path).isFile()) {
        m_view->setMessage(tr("The waveform is only available for local files."));
        return;
    }
    m_view->setMessage(tr("Reading the sound…"));
    m_analysis.request(m_original.path);
}

void WaveformDialog::setRepeats(bool on)
{
    Jingle edit = m_view->jingle();
    if (on) {
        // The middle third of the played region, to be moved from there.
        const double start = edit.startSeconds;
        const double end = edit.endSeconds > 0.0 ? edit.endSeconds : m_view->duration();
        edit.loopFrom = std::round((start + (end - start) / 3.0) * 100.0) / 100.0;
        edit.loopTo = std::round((end - (end - start) / 3.0) * 100.0) / 100.0;
        on = edit.hasLoopPart(); // not while the sound is being read
    }
    if (!on)
        edit.loopFrom = edit.loopTo = 0.0;
    m_repeatCount->setEnabled(on);
    {
        const QSignalBlocker blocker(m_repeat);
        m_repeat->setChecked(on);
    }
    change(edit);
}

void WaveformDialog::change(const Jingle &jingle)
{
    m_view->setJingle(jingle);
    edited();
}

void WaveformDialog::addMarker()
{
    Jingle edit = m_view->jingle();
    const double playing = m_position ? m_position() : -1.0;
    const double at = playing >= 0.0 ? playing : m_view->viewStart() + m_view->viewLength() / 2.0;
    edit.markers.append({std::round(at * 100.0) / 100.0, QString(), QString()});
    edit.sortMarkers();
    change(edit);
}

void WaveformDialog::removeMarker()
{
    Jingle edit = m_view->jingle();
    const int row = m_markers->currentRow();
    if (row < 0 || row >= edit.markers.size())
        return;
    edit.markers.removeAt(row);
    change(edit);
}

// One line per marker. The lines are only made again when their number changes, so that the
// one being edited is not taken away.
void WaveformDialog::fillMarkers()
{
    const QVector<Marker> &list = m_view->jingle().markers;
    const bool rebuild = m_markers->rowCount() != list.size();
    if (rebuild)
        m_markers->setRowCount(0);
    for (int row = 0; row < list.size(); ++row) {
        if (rebuild) {
            m_markers->insertRow(row);
            auto *time = new QDoubleSpinBox(m_markers);
            time->setRange(0.0, 86400.0);
            time->setDecimals(2);
            time->setSingleStep(0.1);
            time->setSuffix(tr(" s"));
            time->setKeyboardTracking(false);
            m_markers->setCellWidget(row, 0, time);
            auto *name = new QLineEdit(m_markers);
            m_markers->setCellWidget(row, 1, name);
            auto *cue = new QComboBox(m_markers);
            cue->addItem(tr("None"), QString());
            for (const auto &[id, label] : m_cues)
                cue->addItem(label, id);
            m_markers->setCellWidget(row, 2, cue);
            connect(time, &QDoubleSpinBox::valueChanged, this, [this, row](double value) {
                Jingle edit = m_view->jingle();
                edit.markers[row].seconds = value;
                edit.sortMarkers();
                change(edit);
            });
            connect(name, &QLineEdit::textEdited, this, [this, row](const QString &text) {
                Jingle edit = m_view->jingle();
                edit.markers[row].name = text;
                change(edit);
            });
            connect(cue, &QComboBox::activated, this, [this, row, cue] {
                Jingle edit = m_view->jingle();
                edit.markers[row].cueId = cue->currentData().toString();
                change(edit);
            });
        }
        auto *time = qobject_cast<QDoubleSpinBox *>(m_markers->cellWidget(row, 0));
        auto *name = qobject_cast<QLineEdit *>(m_markers->cellWidget(row, 1));
        auto *cue = qobject_cast<QComboBox *>(m_markers->cellWidget(row, 2));
        const QSignalBlocker block(time);
        time->setValue(list[row].seconds);
        if (name->text() != list[row].name)
            name->setText(list[row].name);
        cue->setCurrentIndex(std::max(0, cue->findData(list[row].cueId)));
    }
}

void WaveformDialog::edited()
{
    fillMarkers();
    updateReadout();
    if (m_preview)
        m_preview(m_view->jingle());
}

void WaveformDialog::updateReadout()
{
    const Jingle &j = m_view->jingle();
    const double end = j.endSeconds > 0.0 ? j.endSeconds : m_view->duration();
    m_readout->setText(tr("Start %1   End %2   Length %3   Offset %4   Fade in %5   Fade out %6")
                           .arg(seconds(j.startSeconds), seconds(end), seconds(std::max(0.0, end - j.startSeconds)),
                                seconds(j.offsetSeconds), seconds(j.effects.fadeIn), seconds(j.effects.fadeOut)));
}

void WaveformDialog::updateScrollBar()
{
    m_updatingScroll = true;
    const double total = m_view->duration();
    m_scroll->setRange(0, static_cast<int>(std::max(0.0, total - m_view->viewLength()) * 1000.0));
    m_scroll->setPageStep(static_cast<int>(m_view->viewLength() * 1000.0));
    m_scroll->setValue(static_cast<int>(m_view->viewStart() * 1000.0));
    m_scroll->setVisible(m_view->viewLength() < total - 1e-6);
    m_updatingScroll = false;
}

} // namespace ojp
