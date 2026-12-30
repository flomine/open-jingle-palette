// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Decoder.h"
#include "Effects.h"
#include "Equalizer.h"
#include "Distortion.h"
#include "Dynamics.h"
#include "Width.h"
#include "Echo.h"
#include "Filters.h"
#include "Reverb.h"
#include "RingBuffer.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace ojp {

// One playable sound (a jingle file or a network stream).
//
// Each voice owns a decoding thread that keeps a small ring buffer filled
// with ready-to-play samples, so that playback starts instantly when the
// button is pressed. The audio thread only reads from the ring buffer and
// never blocks.
//
// Control methods are called from the GUI thread; render() is called from
// the audio thread.
class Voice {
public:
    enum class State { Stopped, Playing, Paused };

    Voice(std::string source, int sampleRate);
    ~Voice();
    Voice(const Voice &) = delete;
    Voice &operator=(const Voice &) = delete;

    const std::string &source() const { return m_source; }

    // --- Control (GUI thread) ---
    void play();            // start from the beginning, or resume if paused
    void stop();            // stop immediately and rewind
    void restart();         // rewind and play
    void pause();
    void resume();
    void fadeOutAndStop(int milliseconds);
    void setGain(float linear) { m_targetGain.store(linear); }
    float gain() const { return m_targetGain.load(); }
    void setLoop(bool loop) { m_loop.store(loop); }
    // Position, in seconds, where playback starts and loops back to.
    // Takes effect immediately when the voice is stopped, otherwise at the
    // next start.
    void setStart(double seconds);
    double start() const { return m_start.load(); }
    // Seconds after the start position where the first playback begins; loops
    // still go back to the start position. Applied like setStart().
    void setOffset(double seconds);
    double offset() const { return m_offset.load(); }
    // A part of the sound, in seconds of the file, that is played `count` times (0: until
    // devamp()) before the sound goes on to its end. No part when `to` is not after `from`. It
    // takes the place of setLoop(). Not for streams nor reversed sounds. Applied like setStart().
    void setLoopPart(double from, double to, int count);
    // Lets the repeated part finish what it is playing, then goes on with the rest of the sound.
    // Returns false when nothing is being repeated.
    bool devamp();
    // A part is being repeated, and will be at least once more.
    bool isVamping() const;
    // Position, in seconds, where playback stops (or loops). 0, or a value
    // not after the start, means the end of the file. Ignored for streams.
    // Applied like setStart().
    void setEnd(double seconds);
    // Where playback really ends: the end position, or the duration.
    double end() const;
    // Effects applied while playing. Changes are heard immediately.
    void setEffects(const Effects &effects);
    bool loop() const { return m_loop.load(); }

    // --- Status (any thread) ---
    State state() const { return m_state.load(); }
    bool isPlaying() const { return state() == State::Playing; }
    bool isPaused() const { return state() == State::Paused; }
    bool isActive() const { return state() != State::Stopped || m_pendingPlay.load(); }
    bool isFadingOut() const { return m_fadingOut.load(); }
    bool isLoaded() const { return m_loaded.load(); }
    bool hasError() const { return m_failed.load(); }
    std::string errorMessage() const;
    bool isStream() const { return m_isStream; }
    // The sound does not end by itself: it loops, or a part of it does.
    bool isEndless() const;
    double duration() const { return m_duration.load(); }
    double position() const;
    // Time left to play, taking speed changes into account.
    double remaining() const;
    // How much longer than the file the repeats of a part make the sound, in seconds of sound.
    double repeatedSeconds() const;
    // Current playback speed (tempo and rate changes), 1 = original speed.
    double speed() const { return m_speed.load(); }
    // Returns true once after the sound reached its end by itself.
    bool takeEnded() { return m_ended.exchange(false); }
    // Returns and resets the peak levels measured since the last call.
    void takePeak(float &left, float &right);

    // The outputs this sound is sent to, a bit mask (see Engine). A change while playing is
    // smoothed.
    void setOutputs(uint32_t outputs) { m_outputs.store(outputs); }
    uint32_t outputs() const { return m_outputs.load(); }

    // --- Audio thread ---
    // Adds the sound to the mix of each of its outputs. Those in `redirect` cannot be heard:
    // the first output (the main one) takes their place.
    static constexpr int kMaxOutputs = 16;
    void render(float *const *mixes, int count, uint32_t redirect, unsigned frames);

private:
    // What the decoding thread does (see VoiceFeeder.cpp).
    class Feeder;
    void decodeLoop();
    void wake();
    bool startIfPrimed();
    void refillIfStopped();
    double effectiveEnd(double start, double end) const;
    // The whole sound is looping (a repeated part takes its place).
    bool wholeLoop() const { return m_loop.load() && !m_part.load(); }
    // Where a repeated part stands, in seconds of sound played since the start.
    struct PartTimes {
        double firstJump = 0.0; // when the sound first goes back
        double pass = 0.05;     // then the time between two jumps
        int jumps = 0;          // how many there are, -1 = no end
    };
    PartTimes partTimes() const;

    const std::string m_source;
    const int m_sampleRate;
    const bool m_isStream;

    std::unique_ptr<Decoder> m_decoder;
    RingBuffer m_ring;
    std::thread m_thread;
    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::atomic<bool> m_quit{false};

    // Shared state.
    std::atomic<State> m_state{State::Stopped};
    std::atomic<bool> m_pendingPlay{false};
    std::atomic<bool> m_loop{false};
    std::atomic<float> m_targetGain{1.0f};
    std::atomic<bool> m_loaded{false};
    std::atomic<bool> m_failed{false};
    std::atomic<bool> m_ended{false};
    std::atomic<bool> m_eof{false};
    // The repeated part: as set, then as applied to the audio in the ring buffer.
    std::atomic<double> m_partFrom{0.0};
    std::atomic<double> m_partTo{0.0};
    std::atomic<int> m_partCount{0};
    std::atomic<bool> m_part{false};
    std::atomic<double> m_appliedPartFrom{0.0};
    std::atomic<double> m_appliedPartTo{0.0};
    std::atomic<double> m_appliedPartFade{0.0}; // the end of the part is mixed into its beginning
    std::atomic<int> m_partJumps{0};            // -1 = no end
    // devamp(): what was already read past the end of the part is dropped by the audio thread,
    // the only one that knows what it has played. The decoding thread asks with a position in
    // the ring buffer (-1: no request) and waits for the answer.
    std::atomic<bool> m_devamp{false};
    std::atomic<long long> m_dropFrom{-1};
    std::atomic<int> m_dropAnswer{0}; // 1: done, -1: too late
    std::atomic<bool> m_needsRewind{false};
    std::atomic<double> m_duration{0.0};
    std::atomic<double> m_start{0.0};
    std::atomic<double> m_offset{0.0};
    std::atomic<double> m_appliedOffset{0.0}; // offset of the first playback in the ring buffer
    std::atomic<double> m_appliedStart{0.0}; // start of the audio in the ring buffer
    std::atomic<double> m_end{0.0};
    std::atomic<double> m_appliedEnd{0.0}; // end position of the audio in the ring buffer
    std::atomic<double> m_speed{1.0};
    std::atomic<bool> m_reverse{false};      // reverse playback is wanted
    std::atomic<bool> m_reversed{false};     // the sound being played is reversed
    std::atomic<long> m_loopFadeFrames{0};   // seamless loop: the wanted fade, in frames
    std::atomic<double> m_appliedFade{0.0}; // the fade really used, in seconds of the file
    std::atomic<uint64_t> m_consumed{0}; // frames played since the last rewind
    std::atomic<float> m_peakLeft{0.0f};
    std::atomic<float> m_peakRight{0.0f};

    // Rewind protocol: the GUI bumps m_resetEpoch, the audio thread
    // acknowledges it once it no longer reads the ring buffer, then the
    // decoding thread rewinds, refills the buffer and publishes m_primedEpoch.
    std::atomic<uint32_t> m_resetEpoch{1};
    std::atomic<uint32_t> m_audioAckEpoch{0};
    std::atomic<uint32_t> m_primedEpoch{0};

    // Fades.
    std::atomic<int> m_fadeRequestFrames{0};
    std::atomic<bool> m_cancelFade{false};
    std::atomic<bool> m_fadingOut{false};

    // Effects: written by the GUI under m_effectsMutex, picked up by the
    // audio thread with try_lock so that it never waits.
    std::mutex m_effectsMutex;
    Effects m_effects;
    std::atomic<uint32_t> m_effectsVersion{0};

    std::atomic<uint32_t> m_outputs{1};

    // Audio thread only.
    float m_sends[kMaxOutputs]{}; // how much goes to each output, 0 to 1
    uint32_t m_appliedEffectsVersion = 0;
    Filters m_filters;
    Equalizer m_equalizer;
    Distortion m_distortion;
    BitCrusher m_crusher;
    Compressor m_compressor;
    Echo m_echo;
    std::atomic<bool> m_echoReady{false};   // its delay line is allocated
    std::atomic<bool> m_reverbReady{false}; // the same for the reverb
    Reverb m_reverb;
    Limiter m_limiter;
    float m_currentGain = 1.0f;
    bool m_gainInitialised = false;
    float m_fadeLevel = 1.0f;
    float m_fadeStep = 0.0f;
    // Pan and fades of the effects being applied.
    float m_panLeft = 1.0f;
    float m_panRight = 1.0f;
    float m_width = 1.0f;
    double m_fadeInSeconds = 0.0;
    double m_fadeOutSeconds = 0.0;
    FadeCurve m_fadeCurve = FadeCurve::Linear;

    mutable std::mutex m_errorMutex;
    std::string m_error;
};

} // namespace ojp
