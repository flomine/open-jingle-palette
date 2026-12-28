// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "app/Player.h"
#include "model/Palette.h"

#include <QColor>
#include <QWidget>

namespace ojp {

// A large touch-friendly button showing one jingle and its playback state.
class JingleButton : public QWidget {
    Q_OBJECT
public:
    explicit JingleButton(int slot, QWidget *parent = nullptr);

    int slot() const { return m_slot; }
    // Text of the small number in the corner (the button number by default).
    void setNumberText(const QString &text) { m_numberText = text; }

    struct View {
        QString caption;
        Player::SlotState state = Player::SlotState::Empty;
        double position = 0.0;
        double duration = 0.0;
        double start = 0.0;
        double end = 0.0;
        double remaining = 0.0;
        double length = 0.0;
        bool fadingOut = false;
        bool loop = false;
        QString sounds;          // how many sounds it holds, when there are several
        bool randomSound = false; // one of them is drawn at each press
        bool customGain = false;
        bool effects = false;
        bool duck = false;       // lowers the other sounds while it plays
        double gainDb = 0.0;     // volume of the button, shown by its slider
        QString outputs;         // numbers of the outputs it goes to, when they were chosen
        QString groupName;       // name of the linked group, if any
        bool normalized = false; // loudness normalisation is on
        QString modeBadge;      // short text for a per-button play mode
        PlayMode mode = PlayMode::Global; // the same mode, for the icon
        bool noStop = false;
        bool preListen = false; // playing in the headphones
        bool warning = false;   // close to the end
        bool blinkOn = false;   // blinking phase for paused buttons
        QColor modeColor;       // outline shown while a selection mode is active
        QColor color;           // custom colour of the button, if any
        QString toolTip;
    };
    void setView(const View &view);

    // How captions and corner labels look; shared by all buttons.
    struct Appearance {
        QString fontFamily; // empty: the application font
        bool bold = true;
        double maxPointSize = 20.0;
        bool showNumbers = true;
        bool showLengths = true;
        bool volumeInPercent = false; // per-button volume shown in % instead of dB
        bool volumeSlider = true;     // a (lockable) volume slider along the right edge
        bool iconBadges = false;      // corner indicators as icons instead of letters
        bool raised = true;           // 3D look: gradient, light edge, shadow
        bool operator==(const Appearance &o) const
        {
            return fontFamily == o.fontFamily && bold == o.bold && maxPointSize == o.maxPointSize
                   && showNumbers == o.showNumbers && showLengths == o.showLengths
                   && volumeInPercent == o.volumeInPercent && volumeSlider == o.volumeSlider
                   && iconBadges == o.iconBadges && raised == o.raised;
        }
    };
    void setAppearance(const Appearance &appearance);

    QSize sizeHint() const override { return {150, 80}; }
    QSize minimumSizeHint() const override { return {72, 44}; }

signals:
    void pressed(int slot);
    void released(int slot);
    void contextMenuRequested(int slot, const QPoint &globalPos);
    void filesDropped(int slot, const QStringList &files);
    // Another button was dropped here: move it (swapping with this one) or copy it.
    void buttonDropped(int fromSlot, int toSlot, bool copy);
    // The volume slider was moved to this value, in dB.
    void gainEdited(int slot, double db);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

public:
    // Range of the volume slider, in dB.
    static constexpr double kSliderMinDb = -30.0;
    static constexpr double kSliderMaxDb = 10.0;
    bool sliderLocked() const { return m_sliderLocked; }
    // Show mode: the slider stays locked and buttons cannot be picked up to be moved.
    void setEditingLocked(bool locked)
    {
        m_editingLocked = locked;
        if (locked)
            m_sliderLocked = true;
        update();
    }

private:
    bool hasSlider() const { return m_appearance.volumeSlider && m_view.state != Player::SlotState::Empty; }
    QRectF buttonBox() const { return QRectF(rect()).adjusted(2.5, 2.5, -2.5, -2.5); }
    // The strip on the right edge: a padlock on top, the slider track under it.
    QRectF sliderStrip() const;
    QRectF sliderTrack() const;
    void setGainFromPosition(double y);
    void paintSlider(QPainter &painter, bool lightFill);

    const int m_slot;
    // The slider ignores the mouse and the wheel until unlocked (right-click on it).
    bool m_sliderLocked = true;
    bool m_sliding = false;
    bool m_editingLocked = false;
    QString m_numberText;
    View m_view;
    Appearance m_appearance;
    bool m_down = false;
    bool m_dropHover = false;
    // Shift or Ctrl held while pressing: the press does not play, it can start a drag.
    bool m_dragCandidate = false;
    QPoint m_dragStart;
};

} // namespace ojp
