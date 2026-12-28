// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "app/AnalysisQueue.h"
#include "model/Palette.h"

#include <QDialog>
#include <QPair>
#include <QVector>
#include <QWidget>

#include <functional>

class QCheckBox;
class QLabel;
class QScrollBar;
class QSpinBox;
class QTableWidget;
class QTimer;

namespace ojp {

// The cues a marker can fire: their ids and what the user reads.
using CueChoices = QVector<QPair<QString, QString>>;

// The waveform of a sound with its markers: start and end of the played region,
// offset, and the lengths of the fade in and fade out. Markers are dragged with
// the mouse; the wheel zooms, Shift + wheel scrolls.
class WaveformView : public QWidget {
    Q_OBJECT
public:
    explicit WaveformView(QWidget *parent = nullptr);

    enum class Handle { None, Start, End, Offset, FadeIn, FadeOut, LoopFrom, LoopTo, Marker };

    void setAnalysis(const AnalysisQueue::Result &analysis);
    // The values being edited; the view never changes the jingle by itself.
    void setJingle(const Jingle &jingle);
    const Jingle &jingle() const { return m_jingle; }
    // Playback cursor in seconds, or a negative value when nothing plays.
    void setPlayhead(double seconds);
    void setMessage(const QString &text);

    double duration() const;
    double viewStart() const { return m_viewStart; }
    double viewLength() const { return m_viewLength; }
    void setView(double start, double length);
    void zoom(double factor, double anchorSeconds);
    void zoomToFit();
    void zoomToRegion();

    // Time at a horizontal pixel position, and the reverse. Exposed for tests.
    double timeAt(double x) const;
    double xAt(double seconds) const;
    // Where a handle sits on the time axis.
    double handleTime(Handle handle) const;
    // Moves a handle to a time, keeping the markers consistent.
    void moveHandle(Handle handle, double seconds);
    Handle handleAt(const QPoint &pos) const;
    // The marker (see Jingle::markers) that the mouse would catch, or -1.
    int markerAt(const QPoint &pos) const;

signals:
    void jingleEdited();
    void viewChanged();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    QSize sizeHint() const override { return {720, 220}; }

private:
    double regionEnd() const;

    AnalysisQueue::Result m_analysis;
    Jingle m_jingle;
    QString m_message;
    double m_cursor = -1.0;
    double m_viewStart = 0.0;
    double m_viewLength = 1.0;
    Handle m_dragging = Handle::None;
    int m_marker = -1; // the marker being dragged
};

// Edits the markers of one button on its waveform. Changes are applied at once
// through `preview`, so they can be heard while playing; Cancel puts back the
// original values.
class WaveformDialog : public QDialog {
    Q_OBJECT
public:
    WaveformDialog(const Jingle &jingle, AnalysisQueue &analysis, std::function<void(const Jingle &)> preview,
                   std::function<void()> playToggle, std::function<double()> position, const CueChoices &cues = {},
                   QWidget *parent = nullptr);

    const Jingle &jingle() const { return m_view->jingle(); }

public slots:
    void reject() override;

private:
    void loadAnalysis();
    void edited();
    void setRepeats(bool on);
    void addMarker();
    void removeMarker();
    void fillMarkers();
    // Gives the jingle to the view and to the preview.
    void change(const Jingle &jingle);
    void updateReadout();
    void updateScrollBar();

    AnalysisQueue &m_analysis;
    const Jingle m_original;
    std::function<void(const Jingle &)> m_preview;
    std::function<double()> m_position;
    WaveformView *m_view = nullptr;
    QScrollBar *m_scroll = nullptr;
    QLabel *m_readout = nullptr;
    QCheckBox *m_repeat = nullptr;
    QSpinBox *m_repeatCount = nullptr;
    const CueChoices m_cues;
    QTableWidget *m_markers = nullptr;
    QTimer *m_timer = nullptr;
    bool m_updatingScroll = false;
};

} // namespace ojp
