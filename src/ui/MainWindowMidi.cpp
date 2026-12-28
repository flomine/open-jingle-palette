// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "MidiDialog.h"
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace ojp {

void MainWindow::setupMidi()
{
#ifdef OJP_HAVE_MIDI
    m_midi = new MidiInput(this);
    if (!featureOn(feature::kMidi))
        return; // the port is opened when the part is shown again, see applyFeatures()
    m_midiMap.fromJson(m_settings.midiBindings());
    m_midiProgramChange = m_settings.midiProgramChange();
    connect(m_midi, &MidiInput::messageReceived, this, &MainWindow::onMidiMessage);
    QString error;
    if (!m_midi->open(m_settings.midiPort(), &error)) {
        log::warning(QStringLiteral("MIDI: %1").arg(error));
        showMessage(error, 15000);
    } else if (!m_midi->portName().isEmpty()) {
        log::info(QStringLiteral("MIDI input: \"%1\"").arg(m_midi->portName()));
    }
#endif
}

void MainWindow::openMidiSettings()
{
    if (refuseIfLocked())
        return;
#ifdef OJP_HAVE_MIDI
    const QString previousPort = m_midi->portName().isEmpty() ? m_settings.midiPort() : m_midi->portName();
    m_midiDialogOpen = true;
    int buttonCount = 0;
    for (const Palette &palette : m_library.palettes)
        buttonCount = std::max(buttonCount, palette.size());
    MidiDialog dialog(*m_midi, m_midiMap, m_midiProgramChange, buttonCount, this);
    const bool accepted = dialog.exec() == QDialog::Accepted;
    m_midiDialogOpen = false;
    if (!accepted) {
        if (m_midi->portName() != previousPort)
            m_midi->open(previousPort);
        return;
    }
    m_midiMap = dialog.map();
    m_midiProgramChange = dialog.programChangesPalette();
    m_settings.setMidiPort(m_midi->portName());
    m_settings.setMidiBindings(m_midiMap.toJson());
    m_settings.setMidiProgramChange(m_midiProgramChange);
#endif
}

void MainWindow::onMidiMessage(const MidiMessage &message)
{
    if (m_midiDialogOpen || !featureOn(feature::kMidi))
        return;
    if (message.kind == MidiMessage::Kind::Program) {
        if (m_midiProgramChange && message.number < m_library.palettes.size())
            selectPalette(message.number);
        return;
    }
    const QString action = m_midiMap.actionFor(message);
    if (action.isEmpty())
        return;
    int slot = -1;
    if (action.startsWith(QLatin1String("button:")))
        slot = action.mid(7).toInt() - 1;
    else if (action.startsWith(QLatin1String("hot:")))
        slot = Player::kFirstHotSlot + action.mid(4).toInt() - 1;
    if (slot >= 0) {
        if (message.pressed)
            onButtonPressed(slot);
        else
            onButtonReleased(slot);
        return;
    }
    if (!message.pressed)
        return;
    if (action == QLatin1String("stop-all")) {
        m_player.stopAll();
        setMode(Mode::Normal);
    } else if (action == QLatin1String("next-palette")) {
        stepPalette(1);
    } else if (action == QLatin1String("previous-palette")) {
        stepPalette(-1);
    } else if (action == QLatin1String("auto-mix")) {
        m_autoMix->toggle();
    } else if (action == QLatin1String("auto-repeat")) {
        m_autoRepeat->toggle();
    } else if (action == QLatin1String("touch-play")) {
        m_touch->toggle();
    } else if (action == QLatin1String("assign")) {
        m_assign->toggle();
    } else if (action == QLatin1String("time-announce")) {
        if (featureOn(feature::kTime))
            m_announceArm->toggle();
    } else if (action == QLatin1String("player-pause")) {
        playPauseOtherPlayer();
    } else if (action == QLatin1String("cue-go")) {
        cueGo();
    } else if (action == QLatin1String("cue-undo")) {
        cueUndo();
    } else if (action == QLatin1String("cue-back")) {
        cueMove(-1);
    } else if (action == QLatin1String("cue-forward")) {
        cueMove(1);
    } else if (action == QLatin1String("fade-all")) {
        m_player.fadeAll(m_settings.fadeAllSeconds());
    }
}

} // namespace ojp
