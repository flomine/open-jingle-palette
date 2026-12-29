// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Engine.h"

#include "Voice.h"

#include <miniaudio.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace ojp {

struct Engine::Device {
    ma_context context{};
    bool contextReady = false;
    ma_device device{};
    bool deviceReady = false;
    Callback callback = nullptr;
    void *user = nullptr;
    unsigned channels = 2;
    // Counts the calls of the device, to notice one that died without saying so.
    std::atomic<uint32_t> calls{0};
    uint32_t callsSeen = 0;
    std::chrono::steady_clock::time_point lastCall = std::chrono::steady_clock::now();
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

void dataCallback(ma_device *device, void *output, const void *, ma_uint32 frames)
{
    auto *owner = static_cast<Engine::Device *>(device->pUserData);
    owner->calls.fetch_add(1, std::memory_order_relaxed);
    owner->callback(owner->user, static_cast<float *>(output), frames, owner->channels);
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

void mainCallback(void *user, float *out, unsigned frames, unsigned channels)
{
    static_cast<Engine *>(user)->process(out, frames, channels);
}

void auxCallback(void *user, float *out, unsigned frames, unsigned)
{
    static_cast<Engine *>(user)->pullAux(out, frames);
}

constexpr auto kStallTime = std::chrono::milliseconds(800);

// How many channels a device really has. Asking for more would mix them together.
int channelsOf(ma_context &context, const ma_device_id *id)
{
    ma_device_info info{};
    if (ma_context_get_device_info(&context, ma_device_type_playback, id, &info) != MA_SUCCESS)
        return 2;
    ma_uint32 channels = 0;
    for (ma_uint32 i = 0; i < info.nativeDataFormatCount; ++i)
        channels = std::max(channels, info.nativeDataFormats[i].channels);
    return channels == 0 ? 2 : static_cast<int>(channels);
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
    m_buses[kMainOutput].route.store(Route::MainDevice);
    updateRedirect();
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

std::vector<Engine::PlaybackDevice> Engine::playbackDeviceInfos()
{
    std::vector<PlaybackDevice> found;
    ma_context context;
    if (ma_context_init(nullptr, 0, nullptr, &context) != MA_SUCCESS)
        return found;
    ma_device_info *infos = nullptr;
    ma_uint32 count = 0;
    if (ma_context_get_devices(&context, &infos, &count, nullptr, nullptr) == MA_SUCCESS) {
        // The list belongs to the context, which reuses it: copy it before asking for more.
        const std::vector<ma_device_info> devices(infos, infos + count);
        for (const ma_device_info &info : devices)
            found.push_back({info.name, channelsOf(context, &info.id)});
    }
    ma_context_uninit(&context);
    return found;
}

std::unique_ptr<Engine::Device> Engine::createDevice(const std::string &name, bool silent, int channels,
                                                     Callback callback, void *user, std::string *actualName)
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

    // Two channels suit every device. For more, take those of the device as they are (0), so
    // that they are not mixed together to fit another layout.
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = haveId ? &id : nullptr;
    config.playback.format = ma_format_f32;
    config.playback.channels = channels > 2 && !silent ? 0 : static_cast<ma_uint32>(channels);
    config.sampleRate = kSampleRate;
    config.performanceProfile = ma_performance_profile_low_latency;
    config.dataCallback = dataCallback;
    config.notificationCallback = notificationCallback;
    config.pUserData = device.get();
    if (ma_device_init(&device->context, &config, &device->device) != MA_SUCCESS)
        return nullptr;
    device->deviceReady = true;
    device->channels = device->device.playback.channels;
    if (ma_device_start(&device->device) != MA_SUCCESS)
        return nullptr;
    if (actualName)
        *actualName = silent ? std::string() : (name.empty() ? std::string(device->device.playback.name) : name);
    return device;
}

int Engine::channelsNeededOn(const std::string &device) const
{
    int channels = 2;
    for (int b = 1; b < kBuses; ++b) {
        if (!m_configs[b].device.empty() && m_configs[b].device == device)
            channels = std::max(channels, m_configs[b].firstChannel + 2);
    }
    return channels;
}

bool Engine::openDevice(const std::string &name, bool silent)
{
    if (!silent && !name.empty() && isUnplugged(name))
        return false;
    // The channels of the main output only make sense on the device they were chosen for.
    int channels = channelsNeededOn(name);
    if (name == m_requestedName)
        channels = std::max(channels, m_configs[kMainOutput].firstChannel + 2);
    std::string actualName;
    auto device = createDevice(name, silent, channels, mainCallback, this, &actualName);
    if (!device)
        return false;
    device->lost = &m_lost;
    m_lost.store(false);
    m_device = std::move(device);
    m_deviceReady = true;
    m_silent = silent;
    m_deviceName = actualName;
    routeToMainDevice();
    return true;
}

void Engine::openMainDevice()
{
    // Two devices must never pull the voices at once: close the old one first.
    m_device.reset();
    m_deviceReady = false;
    if (!forceSilentOutput()) {
        if (openDevice(m_requestedName, false))
            return;
        if (!m_backupName.empty() && m_backupName != m_requestedName && openDevice(m_backupName, false))
            return;
        if (!m_requestedName.empty() && openDevice(std::string(), false))
            return;
    }
    openDevice(std::string(), true);
}

bool Engine::startAux(const std::string &deviceName, std::string *message)
{
    stopAux();
    m_auxRequested = deviceName;
    if (deviceName.empty())
        return true;
    if (forceSilentOutput())
        return true;
    enableAuxBuffer(true);
    std::string actualName;
    m_aux = isUnplugged(deviceName) ? nullptr : createDevice(deviceName, false, 2, auxCallback, this, &actualName);
    if (!m_aux) {
        enableAuxBuffer(false);
        if (message)
            *message = "The auxiliary output device is not available.";
        return false;
    }
    m_aux->lost = &m_auxLost;
    m_auxLost.store(false);
    m_auxName = actualName;
    return true;
}

void Engine::stopAux()
{
    m_aux.reset();
    m_auxLost.store(false);
    m_auxRequested.clear();
    m_auxName.clear();
    enableAuxBuffer(false);
}

void Engine::enableAuxBuffer(bool on)
{
    m_auxFeed.enable(on, kSampleRate);
}

void Engine::pullAux(float *out, unsigned frames)
{
    m_auxFeed.pull(out, frames);
}

// ---------------------------------------------------------------------------
// Outputs

void Engine::setRoute(int output, Route route, int firstChannel)
{
    Bus &bus = m_buses[output];
    bus.firstChannel.store(firstChannel);
    bus.route.store(route);
    bus.feed.enable(route == Route::Feed, kSampleRate);
}

// The sounds of an output that cannot be heard go to the main one, if it was asked for. An
// output that is not set up on this computer counts as missing: a show made elsewhere is heard.
void Engine::updateRedirect()
{
    uint32_t redirect = 0;
    for (int b = 1; b < kOutputs; ++b) {
        const bool wanted = m_configs[b].device.empty() || m_configs[b].fallback;
        if (wanted && m_buses[b].route.load() == Route::None)
            redirect |= 1u << b;
    }
    m_redirect.store(redirect);
}

// Outputs that are other channels of the main device are written by it.
void Engine::routeToMainDevice()
{
    const int channels = static_cast<int>(m_device->channels);
    const int first = m_deviceName == m_requestedName || m_requestedName.empty() ? m_configs[kMainOutput].firstChannel : 0;
    m_buses[kMainOutput].firstChannel.store(first + 2 <= channels ? first : 0);
    for (int b = 1; b < kBuses; ++b) {
        const OutputConfig &config = m_configs[b];
        if (m_buses[b].route.load() == Route::Feed)
            continue;
        const bool here = !m_silent && !config.device.empty() && config.device == m_deviceName
                          && config.firstChannel + 2 <= channels;
        setRoute(b, here ? Route::MainDevice : Route::None, config.firstChannel);
    }
    updateRedirect();
}

void Engine::setOutputs(const OutputConfigs &configs)
{
    if (configs == m_configs)
        return;
    const int channelsBefore = std::max(channelsNeededOn(m_deviceName), m_configs[kMainOutput].firstChannel + 2);
    m_configs = configs;
    m_links.clear();
    for (int b = 1; b < kBuses; ++b)
        setRoute(b, Route::None);
    if (m_deviceReady) {
        const int channels = std::max(channelsNeededOn(m_deviceName), m_configs[kMainOutput].firstChannel + 2);
        if (channels != channelsBefore && !m_silent)
            openMainDevice();
        else
            routeToMainDevice();
        openMissingOutputs();
    }
    updateRedirect();
}

void Engine::openMissingOutputs()
{
    const bool silent = forceSilentOutput();
    for (int b = 1; b < kBuses; ++b) {
        const std::string &name = m_configs[b].device;
        if (name.empty() || m_buses[b].route.load() != Route::None || isUnplugged(name))
            continue;
        if (!silent && name == m_deviceName && !m_lost.load())
            continue; // the main device is there but has not enough channels
        if (!silent && name == m_requestedName && m_deviceName != m_requestedName)
            continue; // leave the device to the main output, which will take it back
        auto link = std::make_unique<Link>();
        link->engine = this;
        link->name = name;
        for (int other = b; other < kBuses; ++other) {
            if (m_configs[other].device == name && m_buses[other].route.load() == Route::None)
                link->outputs |= 1u << other;
        }
        // The callback only reads the outputs whose feed is enabled, below.
        link->device = createDevice(name, silent, channelsNeededOn(name), linkCallback, link.get(), nullptr);
        if (!link->device)
            continue;
        link->device->lost = &link->lost;
        const int channels = static_cast<int>(link->device->channels);
        for (int other = b; other < kBuses; ++other) {
            if ((link->outputs & (1u << other)) && m_configs[other].firstChannel + 2 <= channels)
                setRoute(other, Route::Feed, m_configs[other].firstChannel);
        }
        m_links.push_back(std::move(link));
    }
    updateRedirect();
}

// Some systems do not tell when a sound card is unplugged: it just stops asking for sound.
bool Engine::hasStalled(Device &device)
{
    const auto now = std::chrono::steady_clock::now();
    const uint32_t calls = device.calls.load(std::memory_order_relaxed);
    if (calls != device.callsSeen) {
        device.callsSeen = calls;
        device.lastCall = now;
    }
    return now - device.lastCall > kStallTime;
}

void Engine::maintainOutputs(bool search)
{
    if (m_device && hasStalled(*m_device))
        m_lost.store(true);
    if (m_aux && hasStalled(*m_aux))
        m_auxLost.store(true);
    for (auto &link : m_links) {
        if (hasStalled(*link->device))
            link->lost.store(true);
    }
    for (auto it = m_links.begin(); it != m_links.end();) {
        if (!(*it)->lost.load()) {
            ++it;
            continue;
        }
        for (int b = 1; b < kBuses; ++b) {
            if (((*it)->outputs & (1u << b)) && m_buses[b].route.load() == Route::Feed)
                setRoute(b, Route::None);
        }
        updateRedirect();
        it = m_links.erase(it);
    }
    if (!search || !m_deviceReady)
        return;
    bool missing = !m_auxRequested.empty() && !isAuxRunning() && !forceSilentOutput();
    for (int b = 1; b < kBuses; ++b) {
        // An output with too few channels is not missing: its device is open.
        const bool open = std::any_of(m_links.begin(), m_links.end(),
                                      [&](const auto &link) { return link->name == m_configs[b].device; });
        missing = missing || (isOutputConfigured(b) && !open && m_buses[b].route.load() == Route::None);
    }
    if (!missing)
        return;
    openMissingOutputs();
    if (!m_auxRequested.empty() && !isAuxRunning() && !forceSilentOutput()) {
        const std::string name = m_auxRequested;
        startAux(name);
        m_auxRequested = name;
    }
}

bool Engine::deviceLost() const
{
    // Not every loss is notified: with PulseAudio, a card that is unplugged leaves
    // the device stopped without a word.
    return m_lost.load() || (m_deviceReady && m_device && ma_device_get_state(&m_device->device) == ma_device_state_stopped);
}

bool Engine::isOutputReady(int output) const
{
    if (output == kMainOutput)
        return m_deviceReady && !deviceLost();
    if (m_buses[output].route.load() == Route::MainDevice)
        return !deviceLost();
    return m_buses[output].route.load() == Route::Feed;
}

void Engine::simulateUnplugged(const std::string &device, bool unplugged)
{
    if (!unplugged) {
        m_unplugged.erase(device);
        return;
    }
    m_unplugged.insert(device);
    for (auto &link : m_links) {
        if (link->name == device)
            link->lost.store(true);
    }
    if (!m_deviceName.empty() && m_deviceName == device)
        m_lost.store(true);
}

void Engine::linkCallback(void *user, float *out, unsigned frames, unsigned channels)
{
    auto *link = static_cast<Link *>(user);
    std::fill(out, out + static_cast<size_t>(frames) * channels, 0.0f);
    float block[kBlockFrames * 2];
    for (int b = 1; b < kBuses; ++b) {
        Bus &bus = link->engine->m_buses[b];
        if (!(link->outputs & (1u << b)) || bus.route.load() != Route::Feed)
            continue;
        const auto first = static_cast<unsigned>(bus.firstChannel.load());
        if (first + 2 > channels)
            continue;
        for (unsigned done = 0; done < frames;) {
            const unsigned n = std::min(kBlockFrames, frames - done);
            bus.feed.pull(block, n);
            float *to = out + static_cast<size_t>(done) * channels + first;
            for (unsigned i = 0; i < n; ++i, to += channels) {
                to[0] += block[i * 2];
                to[1] += block[i * 2 + 1];
            }
            done += n;
        }
    }
}

// ---------------------------------------------------------------------------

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
        auto devices = playbackDevices();
        devices.erase(std::remove_if(devices.begin(), devices.end(), [this](const auto &d) { return isUnplugged(d); }),
                      devices.end());
        const std::string wanted = m_requestedName;
        const bool back = wanted.empty() ? !devices.empty()
                                         : std::find(devices.begin(), devices.end(), wanted) != devices.end();
        if (!back)
            return false;
    }
    openMainDevice();
    openMissingOutputs();
    return silentMode || (!m_silent && (m_requestedName.empty() || m_deviceName == m_requestedName));
}

bool Engine::start(const std::string &deviceName, std::string *message)
{
    stop();
    m_requestedName = deviceName;
    openMainDevice();
    openMissingOutputs();
    if (forceSilentOutput() || (!m_silent && (deviceName.empty() || m_deviceName == deviceName)))
        return true;
    if (message)
        *message = m_silent ? "No audio device could be opened; running without sound."
                            : "The selected audio device is not available; using another device.";
    return false;
}

void Engine::stop()
{
    stopAux();
    m_links.clear();
    m_device.reset();
    m_deviceReady = false;
    m_lost.store(false);
    for (int b = 1; b < kBuses; ++b)
        setRoute(b, Route::None);
    updateRedirect();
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

void Engine::takePeak(int output, float &left, float &right)
{
    left = m_buses[output].peakLeft.exchange(0.0f);
    right = m_buses[output].peakRight.exchange(0.0f);
}

void Engine::recentOutput(float *out, int count) const
{
    count = std::clamp(count, 0, kScopeFrames);
    const uint32_t end = m_scopeWritten.load(std::memory_order_acquire);
    for (int i = 0; i < count; ++i)
        out[i] = m_scope[(end - static_cast<uint32_t>(count) + static_cast<uint32_t>(i)) & (kScopeFrames - 1)].load(
            std::memory_order_relaxed);
}

void Engine::process(float *out, unsigned frames, unsigned channels)
{
    std::fill(out, out + static_cast<size_t>(frames) * channels, 0.0f);
    for (Bus &bus : m_buses)
        bus.feed.noteBurst(frames);
    m_auxFeed.noteBurst(frames);
    for (unsigned done = 0; done < frames;) {
        const unsigned n = std::min(kBlockFrames, frames - done);
        processBlock(out + static_cast<size_t>(done) * channels, n, channels);
        done += n;
    }
    m_cycles.fetch_add(1, std::memory_order_release);
}

void Engine::processBlock(float *out, unsigned frames, unsigned channels)
{
    const size_t samples = static_cast<size_t>(frames) * 2;
    float *mixes[kBuses];
    for (int b = 0; b < kBuses; ++b) {
        mixes[b] = m_buses[b].mix.data();
        std::fill(mixes[b], mixes[b] + samples, 0.0f);
    }
    const uint32_t redirect = m_redirect.load(std::memory_order_acquire);
    for (auto &slot : m_slots) {
        Voice *voice = slot.load(std::memory_order_acquire);
        if (voice)
            voice->render(mixes, kBuses, redirect, frames);
    }

    if (m_auxFeed.isEnabled()) {
        // Copy of the main output for the auxiliary one, before the master volume.
        const float auxGain = m_auxGain.load();
        float copy[kBlockFrames * 2];
        for (size_t i = 0; i < samples; ++i)
            copy[i] = std::clamp(mixes[kMainOutput][i] * auxGain, -1.0f, 1.0f);
        m_auxFeed.push(copy, frames);
    }

    for (int b = 0; b < kBuses; ++b) {
        Bus &bus = m_buses[b];
        const Route route = bus.route.load(std::memory_order_acquire);
        if (route == Route::None) {
            bus.delay.clear();
            continue;
        }
        float *mix = mixes[b];
        const float gain = bus.gain.load();
        for (size_t i = 0; i < samples; ++i)
            mix[i] *= gain;
        if (const float ceiling = bus.ceiling.load(); ceiling != bus.appliedCeiling) {
            bus.limiter.configure(ceiling, kSampleRate);
            bus.appliedCeiling = ceiling;
        }
        bus.limiter.process(mix, frames);
        float peakL = 0.0f;
        float peakR = 0.0f;
        for (unsigned i = 0; i < frames; ++i) {
            float &l = mix[i * 2];
            float &r = mix[i * 2 + 1];
            l = std::clamp(l, -1.0f, 1.0f);
            r = std::clamp(r, -1.0f, 1.0f);
            peakL = std::max(peakL, std::fabs(l));
            peakR = std::max(peakR, std::fabs(r));
        }
        if (peakL > bus.peakLeft.load(std::memory_order_relaxed))
            bus.peakLeft.store(peakL, std::memory_order_relaxed);
        if (peakR > bus.peakRight.load(std::memory_order_relaxed))
            bus.peakRight.store(peakR, std::memory_order_relaxed);
        bus.delay.process(mix, frames, static_cast<size_t>(bus.delayFrames.load()));
        if (route == Route::Feed) {
            bus.feed.push(mix, frames);
            continue;
        }
        const auto first = static_cast<unsigned>(bus.firstChannel.load());
        if (first + 2 > channels)
            continue;
        // Two outputs may share the same channels: their sounds add up.
        float *to = out + first;
        for (unsigned i = 0; i < frames; ++i, to += channels) {
            to[0] = std::clamp(to[0] + mix[i * 2], -1.0f, 1.0f);
            to[1] = std::clamp(to[1] + mix[i * 2 + 1], -1.0f, 1.0f);
        }
    }

    const float *main = mixes[kMainOutput];
    const uint32_t scopeAt = m_scopeWritten.load(std::memory_order_relaxed);
    for (unsigned i = 0; i < frames; ++i)
        m_scope[(scopeAt + i) & (kScopeFrames - 1)].store((main[i * 2] + main[i * 2 + 1]) * 0.5f, std::memory_order_relaxed);
    m_scopeWritten.store(scopeAt + frames, std::memory_order_release);
}

} // namespace ojp
