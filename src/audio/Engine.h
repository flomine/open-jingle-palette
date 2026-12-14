// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "RingBuffer.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ojp {

class Voice;

// Owns the audio output device and mixes all active voices into it.
class Engine {
public:
    static constexpr int kSampleRate = 48000;
    static constexpr int kMaxVoices = 256;
    static constexpr int kScopeFrames = 8192; // frames kept for the spectrum display (a power of two)

    Engine();
    ~Engine();
    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;

    // Names of the available playback devices.
    static std::vector<std::string> playbackDevices();

    // Opens the named device (empty name: system default). Falls back to the
    // default device, then to a silent "null" output so that the application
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
    bool deviceLost() const { return m_lost.load(); }
    // For tests and diagnostics: behaves as if the device had just disappeared.
    void simulateDeviceLoss() { m_lost.store(true); }

    // Voices must be registered to be heard. Registration is cheap.
    // False if all the places are taken (kMaxVoices): the voice would never be heard.
    bool addVoice(const std::shared_ptr<Voice> &voice);
    void removeVoice(const std::shared_ptr<Voice> &voice);
    // Frees removed voices once the audio thread can no longer use them.
    void collectGarbage();

    void setMasterGain(float linear) { m_masterGain.store(linear); }
    float masterGain() const { return m_masterGain.load(); }
    // Peak levels of the master output since the last call.
    void takePeak(float &left, float &right);
    // The last `count` mono frames sent to the output (at most kScopeFrames), oldest first, for
    // the spectrum display. Frames not played yet are zero.
    void recentOutput(float *out, int count) const;

    // Mixes `frames` stereo frames. Called by the device; public for tests.
    void process(float *out, unsigned frames);

    // --- Auxiliary output ---
    // A second device receives a copy of the mix, for example to feed a
    // streaming encoder through a virtual audio cable. It is taken before
    // the master volume, so that the studio volume does not change what is
    // broadcast, and has its own level.
    bool startAux(const std::string &deviceName, std::string *message = nullptr);
    void stopAux();
    bool isAuxRunning() const { return m_aux != nullptr; }
    std::string auxDeviceName() const { return m_auxName; }
    void setAuxGain(float linear) { m_auxGain.store(linear); }
    // Copies the auxiliary signal. Called by the auxiliary device; public for tests.
    void pullAux(float *out, unsigned frames);
    void enableAuxBuffer(bool on);

    struct Device; // an opened miniaudio device

private:
    bool openDevice(const std::string &name, bool silent);
    static std::unique_ptr<Device> createDevice(const std::string &name, bool silent, void (*callback)(void *, float *, unsigned),
                                                void *user, std::string *actualName);

    std::unique_ptr<Device> m_device;
    bool m_deviceReady = false;
    bool m_silent = false;
    std::string m_deviceName;
    std::string m_requestedName; // what start() was asked for
    std::atomic<bool> m_lost{false};

    std::array<std::atomic<Voice *>, kMaxVoices> m_slots{};
    std::vector<std::shared_ptr<Voice>> m_voices;
    struct Retired {
        std::shared_ptr<Voice> voice;
        uint64_t safeAfter;
    };
    std::vector<Retired> m_retired;

    std::unique_ptr<Device> m_aux;
    std::string m_auxName;
    RingBuffer m_auxRing;
    std::atomic<bool> m_auxBuffering{false};
    std::atomic<float> m_auxGain{1.0f};
    std::atomic<bool> m_auxPrimed{false};

    std::atomic<uint64_t> m_cycles{0};
    std::atomic<float> m_masterGain{1.0f};
    std::atomic<float> m_peakLeft{0.0f};
    std::atomic<float> m_peakRight{0.0f};
    // The last frames of the output, mixed to mono, for the spectrum display. Written by the audio
    // thread, read by the window: a torn read only moves a bar a little.
    std::array<std::atomic<float>, kScopeFrames> m_scope{};
    std::atomic<uint32_t> m_scopeWritten{0};
};

} // namespace ojp
