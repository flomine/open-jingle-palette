// SPDX-License-Identifier: GPL-2.0-or-later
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

    ~Device()
    {
        if (deviceReady)
            ma_device_uninit(&device);
        if (contextReady)
            ma_context_uninit(&context);
    }
};

namespace {

void dataCallback(ma_device *device, void *output, const void *, ma_uint32 frames)
{
    auto *engine = static_cast<Engine *>(device->pUserData);
    engine->process(static_cast<float *>(output), frames);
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

bool Engine::openDevice(const std::string &name, bool silent)
{
    auto device = std::make_unique<Device>();
    ma_backend nullBackend[] = {ma_backend_null};
    if (ma_context_init(silent ? nullBackend : nullptr, silent ? 1 : 0, nullptr, &device->context) != MA_SUCCESS)
        return false;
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
            return false;
    }

    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = haveId ? &id : nullptr;
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = kSampleRate;
    config.performanceProfile = ma_performance_profile_low_latency;
    config.dataCallback = dataCallback;
    config.pUserData = this;
    if (ma_device_init(&device->context, &config, &device->device) != MA_SUCCESS)
        return false;
    device->deviceReady = true;
    if (ma_device_start(&device->device) != MA_SUCCESS)
        return false;

    m_device = std::move(device);
    m_deviceReady = true;
    m_silent = silent;
    m_deviceName = silent ? std::string() : (name.empty() ? std::string(m_device->device.playback.name) : name);
    return true;
}

bool Engine::start(const std::string &deviceName, std::string *message)
{
    stop();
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
    m_device.reset();
    m_deviceReady = false;
    // Without a running device, removed voices can be freed right away.
    m_retired.clear();
}

void Engine::addVoice(const std::shared_ptr<Voice> &voice)
{
    if (!voice || std::find(m_voices.begin(), m_voices.end(), voice) != m_voices.end())
        return;
    for (auto &slot : m_slots) {
        if (slot.load() == nullptr) {
            m_voices.push_back(voice);
            slot.store(voice.get());
            return;
        }
    }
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

void Engine::process(float *out, unsigned frames)
{
    std::fill(out, out + static_cast<size_t>(frames) * 2, 0.0f);
    for (auto &slot : m_slots) {
        Voice *voice = slot.load(std::memory_order_acquire);
        if (voice)
            voice->render(out, frames);
    }

    const float master = m_masterGain.load();
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (unsigned i = 0; i < frames; ++i) {
        float &l = out[i * 2];
        float &r = out[i * 2 + 1];
        l = std::clamp(l * master, -1.0f, 1.0f);
        r = std::clamp(r * master, -1.0f, 1.0f);
        peakL = std::max(peakL, std::fabs(l));
        peakR = std::max(peakR, std::fabs(r));
    }
    if (peakL > m_peakLeft.load(std::memory_order_relaxed))
        m_peakLeft.store(peakL, std::memory_order_relaxed);
    if (peakR > m_peakRight.load(std::memory_order_relaxed))
        m_peakRight.store(peakR, std::memory_order_relaxed);
    m_cycles.fetch_add(1, std::memory_order_release);
}

} // namespace ojp
