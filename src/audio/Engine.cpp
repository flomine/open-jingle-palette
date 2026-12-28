// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Engine.h"

#include "Voice.h"

#include <miniaudio.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ojp {

struct Engine::Device {
    ma_context context{};
    bool contextReady = false;
    ma_device device{};
    bool deviceReady = false;
    void (*callback)(void *, float *, unsigned) = nullptr;
    void *user = nullptr;
    std::atomic<bool> *lost = nullptr; // set when the device stops by itself

    ~Device()
    {
        if (deviceReady)
            ma_device_uninit(&device);
        if (contextReady)
            ma_context_uninit(&context);
    }
};

namespace {

constexpr double kAuxBufferSeconds = 0.5;

void dataCallback(ma_device *device, void *output, const void *, ma_uint32 frames)
{
    auto *owner = static_cast<Engine::Device *>(device->pUserData);
    owner->callback(owner->user, static_cast<float *>(output), frames);
}

void notificationCallback(const ma_device_notification *notification)
{
    // The device was unplugged or its driver stopped: the control thread will reopen it.
    if (notification->type == ma_device_notification_type_stopped) {
        auto *owner = static_cast<Engine::Device *>(notification->pDevice->pUserData);
        if (owner && owner->lost)
            owner->lost->store(true);
    }
}

void mainCallback(void *user, float *out, unsigned frames)
{
    static_cast<Engine *>(user)->process(out, frames);
}

void auxCallback(void *user, float *out, unsigned frames)
{
    static_cast<Engine *>(user)->pullAux(out, frames);
}

bool forceSilentOutput()
{
    const char *value = std::getenv("OJP_NULL_AUDIO");
    return value && *value && std::strcmp(value, "0") != 0;
}

} // namespace

Engine::Engine()
{
    for (auto &slot : m_slots)
        slot.store(nullptr);
}

Engine::~Engine()
{
    stop();
    for (auto &slot : m_slots)
        slot.store(nullptr);
    m_retired.clear();
    m_voices.clear();
}

std::vector<std::string> Engine::playbackDevices()
{
    std::vector<std::string> names;
    ma_context context;
    if (ma_context_init(nullptr, 0, nullptr, &context) != MA_SUCCESS)
        return names;
    ma_device_info *infos = nullptr;
    ma_uint32 count = 0;
    if (ma_context_get_devices(&context, &infos, &count, nullptr, nullptr) == MA_SUCCESS) {
        for (ma_uint32 i = 0; i < count; ++i)
            names.emplace_back(infos[i].name);
    }
    ma_context_uninit(&context);
    return names;
}

std::unique_ptr<Engine::Device> Engine::createDevice(const std::string &name, bool silent,
                                                     void (*callback)(void *, float *, unsigned), void *user,
                                                     std::string *actualName)
{
    auto device = std::make_unique<Device>();
    device->callback = callback;
    device->user = user;
    ma_backend nullBackend[] = {ma_backend_null};
    if (ma_context_init(silent ? nullBackend : nullptr, silent ? 1 : 0, nullptr, &device->context) != MA_SUCCESS)
        return nullptr;
    device->contextReady = true;

    ma_device_id id{};
    bool haveId = false;
    if (!silent && !name.empty()) {
        ma_device_info *infos = nullptr;
        ma_uint32 count = 0;
        if (ma_context_get_devices(&device->context, &infos, &count, nullptr, nullptr) == MA_SUCCESS) {
            for (ma_uint32 i = 0; i < count; ++i) {
                if (name == infos[i].name) {
                    id = infos[i].id;
                    haveId = true;
                    break;
                }
            }
        }
        if (!haveId)
            return nullptr;
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = haveId ? &id : nullptr;
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = kSampleRate;
    config.performanceProfile = ma_performance_profile_low_latency;
    config.dataCallback = dataCallback;
    config.notificationCallback = notificationCallback;
    config.pUserData = device.get();
    if (ma_device_init(&device->context, &config, &device->device) != MA_SUCCESS)
        return nullptr;
    device->deviceReady = true;
    if (ma_device_start(&device->device) != MA_SUCCESS)
        return nullptr;
    if (actualName)
        *actualName = silent ? std::string() : (name.empty() ? std::string(device->device.playback.name) : name);
    return device;
}

bool Engine::openDevice(const std::string &name, bool silent)
{
    std::string actualName;
    auto device = createDevice(name, silent, mainCallback, this, &actualName);
    if (!device)
        return false;
    device->lost = &m_lost;
    m_lost.store(false);
    m_device = std::move(device);
    m_deviceReady = true;
    m_silent = silent;
    m_deviceName = actualName;
    return true;
}

bool Engine::startAux(const std::string &deviceName, std::string *message)
{
    stopAux();
    if (deviceName.empty())
        return true;
    if (forceSilentOutput())
        return true;
    enableAuxBuffer(true);
    std::string actualName;
    m_aux = createDevice(deviceName, false, auxCallback, this, &actualName);
    if (!m_aux) {
        enableAuxBuffer(false);
        if (message)
            *message = "The auxiliary output device is not available.";
        return false;
    }
    m_auxName = actualName;
    return true;
}

void Engine::stopAux()
{
    m_aux.reset();
    m_auxName.clear();
    enableAuxBuffer(false);
}

void Engine::enableAuxBuffer(bool on)
{
    m_auxBuffering.store(false);
    // Neither side touches the ring while buffering is off and the aux
    // device is closed, so it can be resized safely here.
    if (on) {
        m_auxRing.setCapacity(static_cast<size_t>(kAuxBufferSeconds * kSampleRate) * 2);
        m_auxPrimed.store(false);
        m_auxBuffering.store(true);
    }
}

void Engine::pullAux(float *out, unsigned frames)
{
    const size_t wanted = static_cast<size_t>(frames) * 2;
    // Wait for a small cushion before starting, to absorb clock drift.
    const size_t cushion = static_cast<size_t>(0.05 * kSampleRate) * 2;
    if (!m_auxPrimed.load()) {
        if (m_auxRing.readAvailable() < cushion + wanted) {
            std::fill(out, out + wanted, 0.0f);
            return;
        }
        m_auxPrimed.store(true);
    }
    // The two devices never run at exactly the same speed: drop audio when
    // too much accumulates, wait again when it runs out.
    const size_t limit = cushion * 4 + wanted;
    float discard[512];
    while (m_auxRing.readAvailable() > limit)
        m_auxRing.read(discard, std::min<size_t>(512, m_auxRing.readAvailable() - limit));
    const size_t got = m_auxRing.read(out, wanted);
    if (got < wanted) {
        std::fill(out + got, out + wanted, 0.0f);
        m_auxPrimed.store(false);
    }
}

bool Engine::deviceLost() const
{
    // Not every loss is notified: with PulseAudio, a card that is unplugged leaves
    // the device stopped without a word.
    return m_lost.load() || (m_deviceReady && m_device && ma_device_get_state(&m_device->device) == ma_device_state_stopped);
}

bool Engine::needsReconnect() const
{
    if (forceSilentOutput())
        return m_lost.load();
    return deviceLost() || m_silent || (!m_requestedName.empty() && m_deviceName != m_requestedName);
}

bool Engine::tryReconnect()
{
    if (!needsReconnect())
        return false;
    const bool wasLost = deviceLost();
    const bool silentMode = forceSilentOutput();
    if (!silentMode && !wasLost) {
        // The output works, on a fallback: only switch when the wanted device is really back,
        // because switching is not silent.
        const auto devices = playbackDevices();
        const std::string wanted = m_requestedName;
        const bool back = wanted.empty() ? !devices.empty()
                                         : std::find(devices.begin(), devices.end(), wanted) != devices.end();
        if (!back)
            return false;
    }
    // Two devices must never pull the voices at once: close the old one first.
    m_device.reset();
    m_deviceReady = false;
    std::string actualName;
    std::unique_ptr<Device> device;
    bool silent = silentMode;
    if (!silentMode)
        device = createDevice(m_requestedName, false, mainCallback, this, &actualName);
    if (!device && !silentMode && !m_requestedName.empty())
        device = createDevice(std::string(), false, mainCallback, this, &actualName);
    if (!device) {
        silent = true;
        actualName.clear();
        device = createDevice(std::string(), true, mainCallback, this, &actualName);
    }
    if (!device)
        return false;
    device->lost = &m_lost;
    m_lost.store(false);
    m_device = std::move(device);
    m_deviceReady = true;
    m_silent = silent;
    m_deviceName = actualName;
    return silentMode || (!silent && (m_requestedName.empty() || actualName == m_requestedName));
}

bool Engine::start(const std::string &deviceName, std::string *message)
{
    stop();
    m_requestedName = deviceName;
    if (forceSilentOutput()) {
        openDevice(std::string(), true);
        return true;
    }
    if (openDevice(deviceName, false))
        return true;
    if (!deviceName.empty() && openDevice(std::string(), false)) {
        if (message)
            *message = "The selected audio device is not available; using the default device.";
        return false;
    }
    openDevice(std::string(), true);
    if (message)
        *message = "No audio device could be opened; running without sound.";
    return false;
}

void Engine::stop()
{
    stopAux();
    m_device.reset();
    m_deviceReady = false;
    m_lost.store(false);
    // Without a running device, removed voices can be freed right away.
    m_retired.clear();
}

bool Engine::addVoice(const std::shared_ptr<Voice> &voice)
{
    if (!voice)
        return false;
    if (std::find(m_voices.begin(), m_voices.end(), voice) != m_voices.end())
        return true;
    for (auto &slot : m_slots) {
        if (slot.load() == nullptr) {
            m_voices.push_back(voice);
            slot.store(voice.get());
            return true;
        }
    }
    return false;
}

void Engine::removeVoice(const std::shared_ptr<Voice> &voice)
{
    auto it = std::find(m_voices.begin(), m_voices.end(), voice);
    if (it == m_voices.end())
        return;
    for (auto &slot : m_slots) {
        if (slot.load() == voice.get())
            slot.store(nullptr);
    }
    if (m_deviceReady)
        m_retired.push_back({voice, m_cycles.load() + 2});
    m_voices.erase(it);
}

void Engine::collectGarbage()
{
    const uint64_t now = m_cycles.load();
    m_retired.erase(std::remove_if(m_retired.begin(), m_retired.end(),
                                   [&](const Retired &r) { return !m_deviceReady || now >= r.safeAfter; }),
                    m_retired.end());
}

void Engine::takePeak(float &left, float &right)
{
    left = m_peakLeft.exchange(0.0f);
    right = m_peakRight.exchange(0.0f);
}

void Engine::recentOutput(float *out, int count) const
{
    count = std::clamp(count, 0, kScopeFrames);
    const uint32_t end = m_scopeWritten.load(std::memory_order_acquire);
    for (int i = 0; i < count; ++i)
        out[i] = m_scope[(end - static_cast<uint32_t>(count) + static_cast<uint32_t>(i)) & (kScopeFrames - 1)].load(
            std::memory_order_relaxed);
}

void Engine::process(float *out, unsigned frames)
{
    std::fill(out, out + static_cast<size_t>(frames) * 2, 0.0f);
    for (auto &slot : m_slots) {
        Voice *voice = slot.load(std::memory_order_acquire);
        if (voice)
            voice->render(out, frames);
    }

    if (m_auxBuffering.load()) {
        // Copy for the auxiliary output, before the master volume.
        const float auxGain = m_auxGain.load();
        float block[512];
        size_t done = 0;
        const size_t total = static_cast<size_t>(frames) * 2;
        while (done < total) {
            const size_t n = std::min<size_t>(512, total - done);
            for (size_t i = 0; i < n; ++i)
                block[i] = std::clamp(out[done + i] * auxGain, -1.0f, 1.0f);
            m_auxRing.write(block, n); // drops audio if the aux device stalls
            done += n;
        }
    }

    const float master = m_masterGain.load();
    float peakL = 0.0f;
    float peakR = 0.0f;
    const uint32_t scopeAt = m_scopeWritten.load(std::memory_order_relaxed);
    for (unsigned i = 0; i < frames; ++i) {
        float &l = out[i * 2];
        float &r = out[i * 2 + 1];
        l = std::clamp(l * master, -1.0f, 1.0f);
        r = std::clamp(r * master, -1.0f, 1.0f);
        peakL = std::max(peakL, std::fabs(l));
        peakR = std::max(peakR, std::fabs(r));
        m_scope[(scopeAt + i) & (kScopeFrames - 1)].store((l + r) * 0.5f, std::memory_order_relaxed);
    }
    m_scopeWritten.store(scopeAt + frames, std::memory_order_release);
    if (peakL > m_peakLeft.load(std::memory_order_relaxed))
        m_peakLeft.store(peakL, std::memory_order_relaxed);
    if (peakR > m_peakRight.load(std::memory_order_relaxed))
        m_peakRight.store(peakR, std::memory_order_relaxed);
    m_cycles.fetch_add(1, std::memory_order_release);
}

} // namespace ojp
