// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "DelayLine.h"
#include "Dynamics.h"
#include "OutputFeed.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace ojp {

class Voice;

// Mixes all active voices and owns the audio devices they are heard on.
//
// Voices are mixed into several stereo outputs: the main one, up to seven more (monitors, a
// loudspeaker backstage...) and the pre-listen output, for the headphones of the operator. The
// main device drives the mixing. An output on another device gets its signal through an
// OutputFeed; an output on other channels of the main device is written directly.
class Engine {
public:
    static constexpr int kMainOutput = 0;
    static constexpr int kOutputs = 8;             // the main output and seven more
    static constexpr int kPreListen = kOutputs;    // never replaced by another output
    static constexpr int kBuses = kOutputs + 1;    // all of them
    static constexpr unsigned kBlockFrames = 512;  // frames mixed at once
    static constexpr int kSampleRate = 48000;
    static constexpr int kMaxDelayMs = 500; // of an output
    static constexpr int kMaxVoices = 256;
    static constexpr int kScopeFrames = 8192; // frames kept for the spectrum display (a power of two)

    Engine();
    ~Engine();
    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;

    // Names of the available playback devices.
    static std::vector<std::string> playbackDevices();

    // Opens the named device (empty name: system default). Falls back to the
    // backup device, the default device, then to a silent "null" output so that the application
    // keeps working without a sound card. Returns false if a fallback was used.
    bool start(const std::string &deviceName, std::string *message = nullptr);
    void stop();
    bool isRunning() const { return m_deviceReady; }
    bool isSilentOutput() const { return m_silent; }
    std::string deviceName() const { return m_deviceName; }

    // --- Reconnection ---
    // The device the user asked for may disappear (a USB sound card is unplugged)
    // and come back. Voices keep playing in their own state; only the output is
    // reopened, by polling tryReconnect() from the control thread.
    // True while the output is lost or replaced by a fallback.
    bool needsReconnect() const;
    // Reopens the requested device if it is back. Returns true when the output
    // was recovered.
    bool tryReconnect();
    bool deviceLost() const;
    // The device used when the requested one is missing, before the default one (empty: none).
    void setBackupDevice(const std::string &name) { m_backupName = name; }

    // --- Outputs ---
    struct PlaybackDevice {
        std::string name;
        int channels = 2;
    };
    // Like playbackDevices(), with the number of channels of each device.
    static std::vector<PlaybackDevice> playbackDeviceInfos();
    // Where an output is heard. For the main output only `firstChannel` counts (see start()).
    struct OutputConfig {
        std::string device;   // empty: the output is not used
        int firstChannel = 0; // left channel, from 0; the right one is the next
        bool fallback = true; // without its device, the sounds of this output go to the main one
        bool operator==(const OutputConfig &o) const
        {
            return device == o.device && firstChannel == o.firstChannel && fallback == o.fallback;
        }
        bool operator!=(const OutputConfig &o) const { return !(*this == o); }
    };
    using OutputConfigs = std::array<OutputConfig, kBuses>;
    // Closes and opens devices as needed. Sounds keep playing on the main output, unless more
    // of its channels are needed: its device is then opened again.
    void setOutputs(const OutputConfigs &configs);
    // Whether what is sent to an output is heard there.
    bool isOutputReady(int output) const;
    bool isOutputConfigured(int output) const { return output == kMainOutput || !m_configs[output].device.empty(); }
    // Drops the outputs whose device was lost, and opens again those whose device is back when
    // `search` is set (looking for devices takes a moment). Called by the control thread.
    void maintainOutputs(bool search);
    void setOutputGain(int output, float linear) { m_buses[output].gain.store(linear); }
    // Nothing louder than the ceiling leaves the output; 0 dB or more turns the limiter off.
    void setOutputLimiter(int output, float ceilingDb) { m_buses[output].ceiling.store(ceilingDb); }
    // Holds an output back, so that it is heard together with the others (0 to kMaxDelayMs).
    void setOutputDelay(int output, int ms)
    {
        m_buses[output].delayFrames.store(std::clamp(ms, 0, kMaxDelayMs) * (kSampleRate / 1000));
    }
    // Peak levels of an output since the last call.
    void takePeak(int output, float &left, float &right);
    // What an output on another device plays. Called by that device; public for tests.
    void pullOutput(int output, float *out, unsigned frames) { m_buses[output].feed.pull(out, frames); }
    // For tests and diagnostics: devices of this name look unplugged.
    void simulateUnplugged(const std::string &device, bool unplugged);

    // For tests and diagnostics: behaves as if the device had just disappeared.
    void simulateDeviceLoss() { m_lost.store(true); }

    // Voices must be registered to be heard. Registration is cheap.
    // False if all the places are taken (kMaxVoices): the voice would never be heard.
    bool addVoice(const std::shared_ptr<Voice> &voice);
    void removeVoice(const std::shared_ptr<Voice> &voice);
    // Frees removed voices once the audio thread can no longer use them.
    void collectGarbage();

    void setMasterGain(float linear) { setOutputGain(kMainOutput, linear); }
    float masterGain() const { return m_buses[kMainOutput].gain.load(); }
    // Peak levels of the master output since the last call.
    void takePeak(float &left, float &right) { takePeak(kMainOutput, left, right); }
    // The last `count` mono frames sent to the output (at most kScopeFrames), oldest first, for
    // the spectrum display. Frames not played yet are zero.
    void recentOutput(float *out, int count) const;

    // Mixes `frames` frames into a device of `channels` channels. Called by the main device;
    // public for tests.
    void process(float *out, unsigned frames, unsigned channels = 2);

    // --- Auxiliary output ---
    // A second device receives a copy of the mix, for example to feed a
    // streaming encoder through a virtual audio cable. It is taken before
    // the master volume, so that the studio volume does not change what is
    // broadcast, and has its own level.
    bool startAux(const std::string &deviceName, std::string *message = nullptr);
    void stopAux();
    bool isAuxRunning() const { return m_aux != nullptr && !m_auxLost.load(); }
    std::string auxDeviceName() const { return m_auxName; }
    void setAuxGain(float linear) { m_auxGain.store(linear); }
    // Copies the auxiliary signal. Called by the auxiliary device; public for tests.
    void pullAux(float *out, unsigned frames);
    void enableAuxBuffer(bool on);

    struct Device; // an opened miniaudio device

private:
    // Where the signal of an output goes.
    enum class Route { None, MainDevice, Feed };
    struct Bus {
        std::atomic<Route> route{Route::None};
        std::atomic<int> firstChannel{0};
        std::atomic<float> gain{1.0f};
        std::atomic<float> ceiling{0.0f};
        std::atomic<int> delayFrames{0};
        std::atomic<float> peakLeft{0.0f};
        std::atomic<float> peakRight{0.0f};
        OutputFeed feed;
        // Audio thread only.
        Limiter limiter;
        float appliedCeiling = 0.0f;
        DelayLine delay{kMaxDelayMs * (kSampleRate / 1000)};
        std::array<float, kBlockFrames * 2> mix{};
    };
    // A device opened for one or more outputs.
    struct Link {
        Engine *engine = nullptr;
        std::string name;
        uint32_t outputs = 0; // bit mask
        std::atomic<bool> lost{false};
        std::unique_ptr<Device> device; // closed first
    };
    using Callback = void (*)(void *user, float *out, unsigned frames, unsigned channels);

    static std::unique_ptr<Device> createDevice(const std::string &name, bool silent, int channels, Callback callback,
                                                void *user, std::string *actualName);
    // Opens the first of these devices that answers: requested, backup, default, silent.
    void openMainDevice();
    bool openDevice(const std::string &name, bool silent);
    int channelsNeededOn(const std::string &device) const;
    void routeToMainDevice();
    void openMissingOutputs();
    static bool hasStalled(Device &device);
    void setRoute(int output, Route route, int firstChannel = 0);
    void updateRedirect();
    bool isUnplugged(const std::string &device) const { return m_unplugged.count(device) > 0; }
    static void linkCallback(void *user, float *out, unsigned frames, unsigned channels);
    void processBlock(float *out, unsigned frames, unsigned channels);

    std::unique_ptr<Device> m_device;
    bool m_deviceReady = false;
    bool m_silent = false;
    std::string m_deviceName;
    std::string m_requestedName; // what start() was asked for
    std::string m_backupName;
    std::atomic<bool> m_lost{false};

    std::array<std::atomic<Voice *>, kMaxVoices> m_slots{};
    std::vector<std::shared_ptr<Voice>> m_voices;
    struct Retired {
        std::shared_ptr<Voice> voice;
        uint64_t safeAfter;
    };
    std::vector<Retired> m_retired;

    std::array<Bus, kBuses> m_buses;
    OutputConfigs m_configs;
    std::vector<std::unique_ptr<Link>> m_links;
    std::atomic<uint32_t> m_redirect{0}; // outputs whose sounds go to the main one, a bit mask
    std::set<std::string> m_unplugged;

    std::unique_ptr<Device> m_aux;
    std::atomic<bool> m_auxLost{false};
    std::string m_auxRequested;
    std::string m_auxName;
    OutputFeed m_auxFeed;
    std::atomic<float> m_auxGain{1.0f};

    std::atomic<uint64_t> m_cycles{0};
    // The last frames of the output, mixed to mono, for the spectrum display. Written by the audio
    // thread, read by the window: a torn read only moves a bar a little.
    std::array<std::atomic<float>, kScopeFrames> m_scope{};
    std::atomic<uint32_t> m_scopeWritten{0};
};

} // namespace ojp
