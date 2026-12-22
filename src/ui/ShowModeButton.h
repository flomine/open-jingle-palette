// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QPushButton>
#include <QTimer>

namespace ojp {

class Settings;

// The button of the bottom bar that locks the editing during a performance. It knows how to be
// pressed (a click locks; a long press or the unlock code unlocks) and how to look; what locking
// does to the rest of the window is up to whoever listens to its signals.
class ShowModeButton : public QPushButton {
    Q_OBJECT
public:
    ShowModeButton(const Settings &settings, QWidget *parent = nullptr);

    // Shows the state; it does not lock anything by itself.
    void setLocked(bool locked);

signals:
    void lockRequested();
    void unlockRequested();
    void message(const QString &text, int milliseconds);

private:
    void onPressed();
    void onReleased();

    const Settings &m_settings;
    QTimer m_unlockTimer;
    bool m_locked = false;
};

} // namespace ojp
