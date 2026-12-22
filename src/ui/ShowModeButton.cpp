// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "ShowModeButton.h"

#include "Settings.h"

#include <QInputDialog>
#include <QLineEdit>

namespace ojp {

namespace {
constexpr int kLongPressMilliseconds = 2000;
}

ShowModeButton::ShowModeButton(const Settings &settings, QWidget *parent)
    : QPushButton(tr("Show mode"), parent)
    , m_settings(settings)
{
    setObjectName(QStringLiteral("showmode"));
    setFocusPolicy(Qt::NoFocus);
    setMinimumHeight(38);
    setLocked(false);
    m_unlockTimer.setSingleShot(true);
    connect(&m_unlockTimer, &QTimer::timeout, this, &ShowModeButton::unlockRequested);
    connect(this, &QPushButton::pressed, this, &ShowModeButton::onPressed);
    connect(this, &QPushButton::released, this, &ShowModeButton::onReleased);
}

void ShowModeButton::setLocked(bool locked)
{
    m_locked = locked;
    setText(locked ? tr("Show mode: ON") : tr("Show mode"));
    setStyleSheet(locked ? QStringLiteral("QPushButton { background: #b3261e; color: white; font-weight: bold; }")
                         : QString());
    if (!locked)
        setToolTip(tr("Lock every editing action: only playing remains possible"));
    else if (m_settings.showCodeHash().isEmpty())
        setToolTip(tr("Editing is locked. Hold this button for two seconds to unlock."));
    else
        setToolTip(tr("Editing is locked. Click to enter the code and unlock."));
}

void ShowModeButton::onPressed()
{
    if (!m_locked)
        emit lockRequested();
    else if (m_settings.showCodeHash().isEmpty())
        m_unlockTimer.start(kLongPressMilliseconds); // a long press unlocks
}

void ShowModeButton::onReleased()
{
    const bool wasTiming = m_unlockTimer.isActive();
    m_unlockTimer.stop();
    if (!m_locked || m_settings.showCodeHash().isEmpty()) {
        if (wasTiming)
            emit message(tr("Hold the button for two seconds to unlock."), 4000);
        return;
    }
    bool ok = false;
    const QString code = QInputDialog::getText(this, tr("Show mode"), tr("Code to unlock editing:"),
                                               QLineEdit::Password, QString(), &ok);
    if (!ok)
        return;
    if (Settings::hashCode(code) == m_settings.showCodeHash())
        emit unlockRequested();
    else
        emit message(tr("Wrong code."), 4000);
}

} // namespace ojp
