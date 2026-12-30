// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The sound cards: devices, levels, losses, and pre-listening in the headphones.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <algorithm>

namespace ojp {

using namespace playing;

namespace {

// A squared curve feels more natural than a linear one on a fader.
float faderGain(int percent)
{
    const float linear = static_cast<float>(std::clamp(percent, 0, 100)) / 100.0f;
    return linear * linear;
}

} // namespace

bool Player::startAudio(const QString &deviceName, QString *message)
{
    QStringList problems;
    bool ok = m_engine.start(deviceName.toStdString());
    if (!ok) {
        problems << (m_engine.isSilentOutput() ? tr("No audio device could be opened; running without sound.")
                                               : tr("The selected audio device is not available; using the default "
                                                    "device."));
    }
    if (!m_auxDevice.isEmpty() && !m_engine.startAux(m_auxDevice.toStdString())) {
        ok = false;
        problems << tr("The auxiliary output device is not available.");
    }
    if (message)
        *message = problems.join(QLatin1Char(' '));
    log::info(QStringLiteral("Audio output: \"%1\"%2%3")
                  .arg(QString::fromStdString(m_engine.deviceName()),
                       m_engine.isSilentOutput() ? QStringLiteral(" (no sound: no device could be opened)") : QString(),
                       ok ? QString() : QStringLiteral(" - a problem was reported: ") + problems.join(QLatin1Char(' '))));
    if (!m_auxDevice.isEmpty())
        log::info(QStringLiteral("Auxiliary output: \"%1\"").arg(QString::fromStdString(m_engine.auxDeviceName())));
    return ok;
}

bool Player::startAux(const QString &deviceName, QString *message)
{
    m_auxDevice = deviceName;
    const bool ok = m_engine.startAux(deviceName.toStdString());
    if (message)
        *message = ok ? QString() : tr("The auxiliary output device is not available.");
    return ok;
}

QString Player::auxDeviceName() const
{
    return QString::fromStdString(m_engine.auxDeviceName());
}

void Player::setAuxLevel(double db)
{
    m_engine.setAuxGain(static_cast<float>(gainFromDb(db)));
}

QString Player::deviceName() const
{
    return QString::fromStdString(m_engine.deviceName());
}

bool Player::isSilentOutput() const
{
    return m_engine.isSilentOutput();
}

void Player::setMasterVolume(int percent)
{
    m_masterVolume = std::clamp(percent, 0, 100);
    m_engine.setMasterGain(faderGain(m_masterVolume));
}

void Player::setOutputs(const OutputSetups &setups)
{
    m_outputs = setups;
    Engine::OutputConfigs configs;
    for (int i = 0; i < Engine::kBuses; ++i) {
        const auto index = static_cast<size_t>(i);
        const OutputSetup &setup = setups[index];
        configs[index].device = i == Engine::kMainOutput ? std::string() : setup.device.toStdString();
        configs[index].firstChannel = std::max(0, setup.firstChannel);
        configs[index].fallback = setup.fallback;
        m_engine.setOutputLimiter(i, static_cast<float>(setup.ceilingDb));
        m_engine.setOutputDelay(i, setup.delayMs);
        if (i != Engine::kMainOutput)
            setOutputVolume(i, setup.volume);
    }
    m_engine.setOutputs(configs);
    m_outputReported.fill(false);
}

void Player::setOutputVolume(int output, int percent)
{
    if (output == Engine::kMainOutput)
        setMasterVolume(percent);
    else
        m_engine.setOutputGain(output, faderGain(percent));
}

QString Player::outputName(int output) const
{
    const QString name = m_outputs[static_cast<size_t>(output)].name.trimmed();
    if (!name.isEmpty())
        return name;
    if (output == Engine::kMainOutput)
        return tr("Main output");
    if (output == Engine::kPreListen)
        return tr("Pre-listen");
    return tr("Output %1").arg(output + 1);
}

OutputMask Player::outputsOf(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    if (entry && entry->outputsOverride && entry->voice && entry->voice->isActive())
        return entry->outputsOverride;
    const OutputMask chosen = jingleAt(slot).outputs;
    return chosen ? chosen : 1u << Engine::kMainOutput;
}

void Player::takeMasterPeak(float &left, float &right)
{
    m_engine.takePeak(left, right);
}

void Player::applyOutputs(Entry &entry)
{
    const OutputMask chosen = entry.outputsOverride ? entry.outputsOverride : entry.outputs;
    const OutputMask outputs = chosen ? chosen : 1u << Engine::kMainOutput;
    for (const auto &voice : {entry.voice, entry.leaving}) {
        if (voice)
            voice->setOutputs(outputs);
    }
}

void Player::togglePreListen(int slot)
{
    const bool same = isPreListening(slot);
    stopPreListen();
    if (same || !isValidSlot(slot) || jingleAt(slot).isEmpty())
        return;
    Entry *entry = ensureEntry(kPreListenKey, jingleAt(slot));
    if (!entry->voice)
        return;
    m_preListenKey = keyFor(slot);
    entry->outputsOverride = 1u << Engine::kPreListen;
    applyOutputs(*entry);
    restartEntry(*entry);
}

void Player::stopPreListen()
{
    releaseEntry(kPreListenKey);
    m_preListenKey.clear();
}

bool Player::isPreListening(int slot) const
{
    const Entry *entry = entryFor(kPreListenKey);
    return entry && entry->voice && entry->voice->isActive() && keyFor(slot) == m_preListenKey;
}

double Player::preListenPosition() const
{
    const Entry *entry = entryFor(kPreListenKey);
    return entry && entry->voice && entry->voice->isActive() ? entry->voice->position() : -1.0;
}

void Player::pollAudioDevice()
{
    const qint64 now = m_clock.elapsed();
    if (m_engine.deviceLost() && !m_deviceReportedLost) {
        m_deviceReportedLost = true;
        emit audioDeviceChanged(false, tr("The audio device was lost. Trying to reconnect…"));
    }
    const bool search = now >= m_nextDeviceCheckMs;
    if (search)
        m_nextDeviceCheckMs = now + 3000; // looking for a device and opening it is not free
    if (search && m_engine.needsReconnect()) {
        const QString before = deviceName();
        if (m_engine.tryReconnect()) {
            m_deviceReportedLost = false;
            emit audioDeviceChanged(true, tr("The audio device is back: playback continues on %1.").arg(deviceName()));
        } else if (m_deviceReportedLost && !m_engine.deviceLost() && !m_engine.isSilentOutput() && deviceName() != before) {
            emit audioDeviceChanged(false, tr("The audio device was lost: playback continues on %1 until it is back.")
                                               .arg(deviceName()));
        }
    }
    m_engine.maintainOutputs(search);
    reportOutputs();
}

// Says once that an output lost its device, and once that it is back.
void Player::reportOutputs()
{
    for (int i = 1; i < Engine::kBuses; ++i) {
        const auto index = static_cast<size_t>(i);
        const bool missing = m_engine.isOutputConfigured(i) && !m_engine.isOutputReady(i);
        if (missing == m_outputReported[index])
            continue;
        m_outputReported[index] = missing;
        if (!missing)
            emit audioDeviceChanged(true, tr("%1 is back.").arg(outputName(i)));
        else if (m_outputs[index].fallback && i != Engine::kPreListen)
            emit audioDeviceChanged(false, tr("%1 is missing: its sounds go to the main output.").arg(outputName(i)));
        else
            emit audioDeviceChanged(false, tr("%1 is missing: its sounds are not heard.").arg(outputName(i)));
    }
}

} // namespace ojp
