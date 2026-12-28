// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "DisplayPanel.h"
#include "Features.h"
#include "JingleButton.h"
#include "OutputsPanel.h"
#include "Settings.h"
#include "Theme.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>

namespace ojp {

void MainWindow::onTick()
{
    if (m_current < 0)
        return;
    const bool blink = (QTime::currentTime().msec() / 250) % 2 == 0;
    updateButtons(blink);
    updateDisplay(blink);
    updateCueScreen();

    float left = 0.0f;
    float right = 0.0f;
    m_player.takeMasterPeak(left, right);
    m_vu->addPeaks(left, right);
    m_outputsPanel->addPeaks(Engine::kMainOutput, left, right);
    updateOutputsPanel();
}

void MainWindow::updateButtons(bool blink)
{
    QColor modeColor;
    if (m_mode == Mode::Assign)
        modeColor = theme::kModeAssign;
    else if (m_mode == Mode::PickAnnounceJingle)
        modeColor = theme::kModeAnnounce;
    else if (m_mode == Mode::PreListen)
        modeColor = theme::kModePreListen;

    const Palette &palette = currentPalette();
    for (int index = 0; index < palette.size() + visibleHotSlots(); ++index) {
        const int slot = index < palette.size() ? index : Player::kFirstHotSlot + index - palette.size();
        buttonAt(slot)->setView(buttonView(slot, blink, modeColor));
    }
}

JingleButton::View MainWindow::buttonView(int slot, bool blink, const QColor &modeColor)
{
    const Jingle &jingle = jingleAt(slot);
    const Player::SlotInfo info = m_player.slotInfo(slot);
    JingleButton::View view;
    view.caption = jingle.caption();
    view.color = jingle.color.isEmpty() ? QColor() : QColor(jingle.color);
    view.state = info.state;
    view.position = info.position;
    view.duration = info.duration;
    view.start = info.start;
    view.end = info.end;
    view.remaining = info.remaining;
    // The other sounds of a playlist are not loaded: its length is not known.
    view.length = jingle.isPlaylist() ? 0.0 : info.length;
    view.fadingOut = info.fadingOut;
    view.loop = m_player.isSlotActive(slot) ? info.endless : jingle.isEndless();
    if (jingle.hasList()) {
        view.randomSound = jingle.listMode == Jingle::ListMode::Random;
        view.sounds = !view.randomSound && m_player.isSlotActive(slot)
                          ? QStringLiteral("%1/%2").arg(info.track + 1).arg(jingle.trackCount())
                          : QString::number(jingle.trackCount());
    }
    view.customGain = jingle.gainDb != 0.0;
    view.gainDb = jingle.gainDb;
    view.effects = !jingle.effects.isNeutral();
    view.duck = jingle.duck;
    if (jingle.outputs && featureOn(feature::kOutputs))
        view.outputs = outputNumbers(jingle.outputs);
    view.normalized = jingle.normalize;
    if (!jingle.groupId.isEmpty()) {
        if (const Group *group = m_library.findGroup(jingle.groupId))
            view.groupName = group->name;
    }
    view.noStop = jingle.noStop;
    view.mode = jingle.mode;
    switch (jingle.mode) {
    case PlayMode::Global:
        break;
    case PlayMode::Normal:
        view.modeBadge = tr("STOP");
        break;
    case PlayMode::AutoRepeat:
        view.modeBadge = tr("REP");
        break;
    case PlayMode::Touch:
        view.modeBadge = tr("HOLD");
        break;
    }
    view.blinkOn = blink && info.state == Player::SlotState::Paused; // only a paused button blinks
    view.warning = info.state == Player::SlotState::Playing && !info.endless && !info.followed && m_warningSeconds > 0
                   && info.duration > 0.0 && info.remaining < m_warningSeconds && !info.fadingOut;
    if (m_mode == Mode::Assign || (m_mode != Mode::Normal && !jingle.isEmpty()))
        view.modeColor = modeColor;
    view.preListen = m_player.isPreListening(slot);
    if (!jingle.isEmpty()) {
        view.toolTip = QDir::toNativeSeparators(jingle.paths().join(QLatin1Char('\n')));
        if (!info.error.isEmpty())
            view.toolTip += QLatin1Char('\n') + info.error;
    }
    return view;
}

void MainWindow::updateDisplay(bool blink)
{
    const QDateTime now = QDateTime::currentDateTime();
    const Player::DisplayInfo info = m_player.displayInfo();
    DisplayPanel::View view;
    view.palette = currentPalette().name;
    view.title = info.title;
    view.active = info.active;
    view.looping = info.looping;
    view.remaining = info.remaining;
    view.duration = info.duration;
    view.playing = info.playing;
    if (const auto &cues = m_library.cues; featureOn(feature::kCues) && !cues.isEmpty()) {
        const int cursor = m_player.cueCursor();
        view.nextCue = cursor >= 0 && cursor < cues.size() ? tr("GO: %1").arg(cues.at(cursor).label()) : tr("End of the cue list");
    }
    if (m_settings.showSpectrum())
        updateSpectrum(view);
    view.warning = info.active && !info.looping && !info.followed && info.duration > 0.0 && m_warningSeconds > 0
                   && info.remaining < m_warningSeconds && blink;
    view.warningColor = m_warningColor;
    view.clock = QLocale().toString(now.time(), m_timeFormat);
    view.date = QLocale().toString(now.date(), m_dateFormat);
    view.week = tr("Week %1").arg(now.date().weekNumber());

    switch (m_player.announceState()) {
    case Player::AnnounceState::Off:
        break;
    case Player::AnnounceState::Armed:
        view.announce = tr("Time signal at %1").arg(m_player.nextAnnounce().time().toString(QStringLiteral("HH:mm:ss")));
        break;
    default:
        view.announce = tr("Time signal on air");
        break;
    }

    updateStream(view);
    m_display->setView(view);
}

void MainWindow::updateSpectrum(DisplayPanel::View &view)
{
    std::array<float, Spectrum::kSize> recent;
    m_player.recentOutput(recent.data(), Spectrum::kSize);
    m_spectrum.analyse(recent.data(), m_spectrumLevels);
    const int bands = m_spectrum.bands();
    if (m_bandShown.size() != bands) {
        m_bandShown.fill(0.0f, bands);
        m_bandPeaks.fill(0.0f, bands);
    }
    for (int b = 0; b < bands; ++b) {
        // Quick to rise, slower to fall; the peak mark falls slowest. Rounded to 1/48 (one block
        // of the display) so that the panel is only redrawn when a bar really moves.
        const float level = m_spectrumLevels[static_cast<size_t>(b)];
        float &shown = m_bandShown[b];
        shown = level > shown ? level : std::max(level, shown * 0.84f - 0.004f);
        float &peak = m_bandPeaks[b];
        peak = shown > peak ? shown : std::max(shown, peak - 0.014f);
    }
    view.bands.resize(bands);
    view.peaks.resize(bands);
    for (int b = 0; b < bands; ++b) {
        view.bands[b] = std::round(m_bandShown[b] * 48.0f) / 48.0f;
        view.peaks[b] = std::round(m_bandPeaks[b] * 48.0f) / 48.0f;
    }
}

void MainWindow::updateStream(DisplayPanel::View &view)
{
    QString streamText;
    switch (m_player.streamState()) {
    case Player::StreamState::Stopped:
        streamText = m_player.streamError().isEmpty() ? tr("Not connected") : m_player.streamError();
        if (m_streamPlay->isChecked()) {
            const QSignalBlocker blocker(m_streamPlay);
            m_streamPlay->setChecked(false);
        }
        break;
    case Player::StreamState::Connecting:
        streamText = tr("Connecting…");
        view.stream = tr("Stream: connecting…");
        break;
    case Player::StreamState::Playing:
        streamText = tr("Playing");
        view.stream = tr("Stream on air");
        break;
    case Player::StreamState::Error:
        streamText = tr("Connection failed: %1").arg(m_player.streamError());
        view.stream = tr("Stream error");
        break;
    }
    if (m_streamStatus->text() != streamText)
        m_streamStatus->setText(streamText);
}

} // namespace ojp
