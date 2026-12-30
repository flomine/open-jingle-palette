// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The decoding thread of a voice: it opens the sound, then keeps the ring buffer filled with
// what the audio thread will play, following the settings of the voice.

#include "RepeatedPart.h"
#include "SegmentReader.h"
#include "TimeStretcher.h"
#include "Voice.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>

namespace ojp {

namespace {

constexpr int kIdleWaitMs = 200; // decoding thread of a voice that waits for a press
constexpr double kFilePrimeSeconds = 0.25;
constexpr double kStreamPrimeSeconds = 1.0;
// The end of a repeated part must be this far ahead for devamp() to change what follows it.
constexpr double kDevampMarginSeconds = 0.04;

// Opening a file and reading its first fraction of a second is the heavy part of a voice's
// life. A palette of 120 sounds starts 120 threads at once, which starve the main thread of
// the window (about 300 ms to switch palette on four cores): only a few of them load at a time.
class LoadGate {
public:
    static LoadGate &instance()
    {
        static LoadGate gate;
        return gate;
    }
    // Waits for a free place; false if `quit` was set while waiting.
    bool enter(const std::atomic<bool> &quit)
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        while (m_busy >= m_limit) {
            if (quit.load())
                return false;
            m_cv.wait_for(lock, std::chrono::milliseconds(20));
        }
        ++m_busy;
        return true;
    }
    void leave()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            --m_busy;
        }
        m_cv.notify_one();
    }

private:
    LoadGate() : m_limit(std::max(2, static_cast<int>(std::thread::hardware_concurrency()) / 2)) {}
    std::mutex m_mutex;
    std::condition_variable m_cv;
    int m_busy = 0;
    const int m_limit;
};

// A place in the loading queue, given back when the sound is ready or given up.
class LoadPlace {
public:
    LoadPlace() = default;
    LoadPlace(const LoadPlace &) = delete;
    LoadPlace &operator=(const LoadPlace &) = delete;
    ~LoadPlace() { leave(); }
    bool enter(const std::atomic<bool> &quit) { return m_held = LoadGate::instance().enter(quit); }
    void leave()
    {
        if (m_held)
            LoadGate::instance().leave();
        m_held = false;
    }

private:
    bool m_held = false;
};

} // namespace

class Voice::Feeder {
public:
    explicit Feeder(Voice &voice)
        : m_voice(voice)
        , m_decoder(*voice.m_decoder)
        , m_rate(voice.m_sampleRate)
        , m_chunk(kChunkFrames * Decoder::kChannels)
        , m_segment(m_decoder, m_rate)
        , m_part(m_decoder, m_rate)
        , m_stretcher(m_rate)
    {
    }

    void run();

private:
    // What is played of the file, in seconds.
    struct Positions {
        double start = 0.0;  // where loops go back to
        double first = 0.0;  // where the first playback begins
        double end = 0.0;    // the end position as set
        double stopAt = 0.0; // where the sound really ends
        bool cut = false;    // it ends before the file does
    };

    bool open();
    bool followRewind();
    void rewind();
    Positions applyPositions();
    void loadReversed(const Positions &at);
    void beginRepeatedPart(const Positions &at);
    void seekTo(double seconds);
    void followEffects();
    bool followDevamp();
    void endRepeats();
    bool fill();
    bool fillStretched();
    bool fillDirect();
    long readSound();
    void write(long frames);
    bool loopAgain();
    void announceWhenPrimed();
    void rest();
    void setError(const std::string &error);

    Voice &m_voice;
    Decoder &m_decoder;
    const int m_rate;
    std::vector<float> m_chunk;
    SegmentReader m_segment;
    RepeatedPart m_part;
    TimeStretcher m_stretcher;
    LoadPlace m_loading;
    size_t m_primeSamples = 0;
    uint32_t m_epoch = 0; // the rewind being worked on
    uint32_t m_effectsVersion = 0;
    bool m_primed = false;
    bool m_atStart = true;     // the decoder has not been moved
    bool m_inputDone = false;  // the decoder has no more input for the stretcher
    bool m_dropping = false;   // waiting for the audio thread to cut the buffer
    bool m_droppedEof = false; // the end had been reached before the cut was asked
};

void Voice::decodeLoop()
{
    Feeder(*this).run();
}

void Voice::Feeder::run()
{
    if (!open())
        return;
    while (!m_voice.m_quit.load()) {
        if (!followRewind())
            continue;
        // Speed settings are heard once the samples already in the ring buffer have been played.
        followEffects();
        if (!followDevamp())
            continue;
        const bool didWork = fill();
        announceWhenPrimed();
        if (!didWork)
            rest();
    }
}

bool Voice::Feeder::open()
{
    // The place in the loading queue is kept until the sound is ready to be played.
    // (A stream may take ten seconds to answer: it must not hold up the files.)
    if (!m_voice.m_isStream && !m_loading.enter(m_voice.m_quit))
        return false;
    std::string error;
    if (!m_decoder.open(m_voice.m_source, m_rate, &error)) {
        setError(error);
        m_voice.m_failed.store(true);
        m_voice.m_pendingPlay.store(false);
        return false;
    }
    m_voice.m_duration.store(m_decoder.duration());
    m_voice.m_loaded.store(true);
    const double prime = m_voice.m_isStream ? kStreamPrimeSeconds : kFilePrimeSeconds;
    m_primeSamples = std::min(m_voice.m_ring.capacity(), static_cast<size_t>(prime * m_rate) * Decoder::kChannels);
    return true;
}

void Voice::Feeder::setError(const std::string &error)
{
    std::lock_guard<std::mutex> lock(m_voice.m_errorMutex);
    m_voice.m_error = error;
}

// ---------------------------------------------------------------------------
// Rewind

// False while the audio thread may still read what is about to be thrown away.
bool Voice::Feeder::followRewind()
{
    if (m_voice.m_needsRewind.load()) {
        m_voice.m_resetEpoch.fetch_add(1);
        m_voice.m_needsRewind.store(false);
    }
    const uint32_t epoch = m_voice.m_resetEpoch.load();
    if (epoch == m_epoch)
        return true;
    // The very first fill needs no acknowledgement: nothing was played yet.
    if (m_epoch != 0 && m_voice.m_audioAckEpoch.load() != epoch) {
        std::unique_lock<std::mutex> lock(m_voice.m_mutex);
        m_voice.m_cv.wait_for(lock, std::chrono::milliseconds(2));
        return false;
    }
    rewind();
    m_epoch = epoch;
    return true;
}

void Voice::Feeder::rewind()
{
    m_voice.m_ring.reset();
    m_voice.m_dropFrom.store(-1);
    m_voice.m_dropAnswer.store(0);
    m_voice.m_devamp.store(false);
    m_dropping = false;
    m_voice.m_consumed.store(0);
    m_voice.m_eof.store(false);

    const Positions at = applyPositions();
    loadReversed(at);
    beginRepeatedPart(at);
    if (!m_segment.isReversed() && (!m_atStart || at.first > 0.0))
        seekTo(at.first);
    m_atStart = !m_segment.isReversed();
    m_primed = false;
    m_stretcher.clear();
    m_inputDone = false;
}

Voice::Feeder::Positions Voice::Feeder::applyPositions()
{
    const bool stream = m_voice.m_isStream;
    Positions at;
    at.start = stream ? 0.0 : std::min(m_voice.m_start.load(), std::max(0.0, m_voice.m_duration.load() - 0.05));
    m_voice.m_appliedStart.store(at.start);
    at.end = m_voice.m_end.load();
    m_voice.m_appliedEnd.store(at.end);
    at.stopAt = m_voice.effectiveEnd(at.start, at.end);
    at.cut = !stream && at.end > at.start && at.stopAt == at.end;
    // The offset only delays the first playback; it must leave some sound to play.
    const double offset =
        stream ? 0.0 : std::clamp(m_voice.m_offset.load(), 0.0, std::max(0.0, at.stopAt - at.start - 0.05));
    m_voice.m_appliedOffset.store(offset);
    at.first = at.start + offset;
    m_segment.reset(at.start, at.cut ? std::lround((at.end - at.start) * m_rate) : -1,
                    at.cut ? std::lround((at.end - at.first) * m_rate) : -1);
    return at;
}

// Reverse playback: the whole segment is read and turned round.
void Voice::Feeder::loadReversed(const Positions &at)
{
    m_voice.m_reversed.store(false);
    if (m_voice.m_isStream || !m_voice.m_reverse.load() || !m_decoder.isSeekable())
        return;
    const double stopAt = at.stopAt > at.start ? at.stopAt : m_voice.m_duration.load();
    const long wanted = std::lround((stopAt - at.start) * m_rate);
    if (wanted <= 0 || wanted > std::lround(Effects::kMaxReverseSeconds * m_rate))
        return;
    const long skip = std::lround(m_voice.m_appliedOffset.load() * m_rate);
    m_voice.m_reversed.store(m_segment.loadReversed(at.start, wanted, skip, m_voice.m_quit));
    // The decoder was moved: seek again before the next normal play.
    m_atStart = false;
}

// The repeated part, which must lie ahead and inside the sound.
void Voice::Feeder::beginRepeatedPart(const Positions &at)
{
    m_part.clear();
    const double from = std::max(at.start, m_voice.m_partFrom.load());
    const double to = at.stopAt > 0.0 ? std::min(at.stopAt, m_voice.m_partTo.load()) : m_voice.m_partTo.load();
    const int count = m_voice.m_partCount.load();
    const bool repeats = !m_voice.m_isStream && !m_segment.isReversed() && m_decoder.isSeekable()
                         && to > at.first + 0.05 && to > from + 0.05;
    if (repeats) {
        double seamless = 0.0;
        {
            std::lock_guard<std::mutex> lock(m_voice.m_effectsMutex);
            seamless = std::clamp(m_voice.m_effects.loopFade, 0.0, Effects::kMaxLoopFade);
        }
        RepeatedPart::Setup setup;
        setup.from = std::lround(from * m_rate);
        setup.to = std::lround(to * m_rate);
        setup.fade = std::min({std::max(m_part.shortestFade(), std::lround(seamless * m_rate)),
                               (setup.to - setup.from) / 3, std::lround((to - at.first) * m_rate)});
        setup.cursor = std::lround(at.first * m_rate);
        setup.end = at.cut ? std::lround(at.end * m_rate) : -1;
        setup.jumps = count - 1; // -1 = no end
        m_part.begin(setup);
        m_voice.m_appliedPartFrom.store(from);
        m_voice.m_appliedPartTo.store(to);
        m_voice.m_appliedPartFade.store(static_cast<double>(setup.fade) / m_rate);
        m_voice.m_partJumps.store(setup.jumps);
    }
    m_voice.m_part.store(repeats);
}

void Voice::Feeder::seekTo(double seconds)
{
    if (!m_voice.m_isStream && m_decoder.seek(seconds))
        return;
    // Live streams are reconnected to get the current audio.
    std::string error;
    if (!m_decoder.open(m_voice.m_source, m_rate, &error)) {
        setError(error);
        m_voice.m_eof.store(true);
    }
}

// ---------------------------------------------------------------------------
// Settings that change while the sound plays

void Voice::Feeder::followEffects()
{
    const uint32_t version = m_voice.m_effectsVersion.load();
    if (version == m_effectsVersion)
        return;
    Effects effects;
    {
        std::lock_guard<std::mutex> lock(m_voice.m_effectsMutex);
        effects = m_voice.m_effects;
    }
    if (m_voice.m_isStream)
        effects.tempo = effects.pitch = effects.rate = 0.0;
    // The echo and the reverb get their memory here, away from the audio thread; the new
    // version makes the audio thread configure them.
    bool memoryAdded = false;
    if (effects.echoMix > 0.0 && !m_voice.m_echoReady.load()) {
        m_voice.m_echo.prepare(m_rate);
        m_voice.m_echoReady.store(true, std::memory_order_release);
        memoryAdded = true;
    }
    if (effects.reverbMix > 0.0 && !m_voice.m_reverbReady.load()) {
        m_voice.m_reverb.prepare(m_rate);
        m_voice.m_reverbReady.store(true, std::memory_order_release);
        memoryAdded = true;
    }
    if (memoryAdded)
        m_voice.m_effectsVersion.fetch_add(1);
    if (m_stretcher.isActive() && !effects.hasSpeedChange())
        m_stretcher.clear();
    m_stretcher.configure(effects);
    if (effects.reverse != m_voice.m_reverse.load()) {
        m_voice.m_reverse.store(effects.reverse);
        // A sound that is waiting is read again; one that plays changes at its next play.
        if (m_voice.m_state.load() == State::Stopped)
            m_voice.m_needsRewind.store(true);
    }
    m_voice.m_speed.store(effects.hasSpeedChange() ? effects.speed() : 1.0);
    m_voice.m_loopFadeFrames.store(std::lround(std::clamp(effects.loopFade, 0.0, Effects::kMaxLoopFade) * m_rate));
    m_effectsVersion = version;
}

// Ends the repeats of a part when devamp() asks for it. False while the audio thread has to
// answer before anything else is written.
bool Voice::Feeder::followDevamp()
{
    const RingBuffer &ring = m_voice.m_ring;
    m_part.forgetBefore(ring.taken() / 2);
    if (m_dropping) {
        const int answer = m_voice.m_dropAnswer.exchange(0);
        if (answer == 0) {
            std::unique_lock<std::mutex> lock(m_voice.m_mutex);
            m_voice.m_cv.wait_for(lock, std::chrono::milliseconds(2));
            return false;
        }
        m_dropping = false;
        if (answer < 0)
            m_voice.m_eof.store(m_droppedEof); // too late for this jump: try the next one
        else
            endRepeats();
        return true;
    }
    if (!m_voice.m_devamp.load() || !m_primed)
        return true;
    const size_t soon = ring.taken() / 2 + static_cast<size_t>(kDevampMarginSeconds * m_rate);
    const long long jump = m_part.nextJump(soon);
    if (jump < 0) {
        // The jump is not read yet: it will not be made.
        m_part.stopRepeating();
        m_voice.m_partJumps.store(m_part.jumps());
        m_voice.m_devamp.store(false);
    } else if (ring.written() / 2 >= static_cast<size_t>(jump + m_part.shortestFade())) {
        // What was read from the jump on is to be replaced: the audio thread cuts it off.
        m_droppedEof = m_voice.m_eof.exchange(false);
        m_dropping = true;
        m_voice.m_dropAnswer.store(0);
        m_voice.m_dropFrom.store(jump * Decoder::kChannels);
        return false;
    }
    return true;
}

// The buffer now ends just before the jump: go on with the end of the part.
void Voice::Feeder::endRepeats()
{
    m_part.resumeBefore(m_voice.m_ring);
    m_voice.m_partJumps.store(m_part.jumps());
    m_stretcher.clear();
    m_inputDone = false;
    m_voice.m_devamp.store(false);
}

// ---------------------------------------------------------------------------
// Filling the ring buffer

bool Voice::Feeder::fill()
{
    if (m_voice.m_eof.load())
        return false;
    if (m_stretcher.isActive())
        return fillStretched();
    return fillDirect();
}

bool Voice::Feeder::fillDirect()
{
    if (m_voice.m_ring.writeAvailable() < m_chunk.size())
        return false;
    const long n = readSound();
    if (n > 0) {
        write(n);
        m_part.advance(static_cast<double>(n));
        m_atStart = false;
        return true;
    }
    if (n == 0 && loopAgain())
        return true;
    m_voice.m_eof.store(true);
    return false;
}

// One step: either what the stretcher has ready goes out, or it is given more to work on.
bool Voice::Feeder::fillStretched()
{
    const size_t space = m_voice.m_ring.writeAvailable() / Decoder::kChannels;
    if (m_stretcher.available() > 0) {
        if (space == 0)
            return false;
        const long got = m_stretcher.receive(m_chunk.data(), static_cast<long>(std::min<size_t>(space, kChunkFrames)));
        write(got);
        return got > 0;
    }
    if (m_inputDone) {
        m_voice.m_eof.store(true);
        return false;
    }
    const long n = readSound();
    if (n > 0) {
        m_stretcher.put(m_chunk.data(), n);
        m_part.advance(static_cast<double>(n) / m_voice.m_speed.load());
        m_atStart = false;
    } else if (!(n == 0 && loopAgain())) {
        m_stretcher.flush();
        m_inputDone = true;
    }
    return true;
}

// The next frames of the sound, into the chunk.
long Voice::Feeder::readSound()
{
    if (m_voice.m_part.load()) {
        const long n = m_part.read(m_chunk.data());
        m_voice.m_partJumps.store(m_part.jumps()); // fewer when it could not go back
        return n;
    }
    long fade = 0;
    if (m_voice.wholeLoop() && !m_voice.m_isStream && m_decoder.isSeekable())
        fade = std::clamp(m_segment.longestFade(m_voice.m_duration.load()), 0L, m_voice.m_loopFadeFrames.load());
    m_voice.m_appliedFade.store(static_cast<double>(fade) / m_rate);
    return m_segment.readLooped(m_chunk.data(), fade);
}

void Voice::Feeder::write(long frames)
{
    m_part.mixDropped(m_chunk.data(), frames);
    m_voice.m_ring.write(m_chunk.data(), static_cast<size_t>(frames) * Decoder::kChannels);
}

bool Voice::Feeder::loopAgain()
{
    return m_voice.wholeLoop() && m_decoder.isSeekable() && m_segment.rewind();
}

// ---------------------------------------------------------------------------

void Voice::Feeder::announceWhenPrimed()
{
    if (m_primed || !(m_voice.m_eof.load() || m_voice.m_ring.readAvailable() >= m_primeSamples))
        return;
    m_primed = true;
    m_loading.leave();
    m_voice.m_primedEpoch.store(m_epoch);
    m_voice.startIfPrimed();
}

void Voice::Feeder::rest()
{
    // A voice that is ready and waiting for a press has nothing to refill: it sleeps for a long
    // time (play(), stop() and the setters wake it). With a hundred buttons, waking every one
    // of them 200 times a second used a large part of a core.
    const bool idle = m_primed && m_voice.m_state.load() == State::Stopped && !m_voice.m_pendingPlay.load()
                      && !m_voice.m_needsRewind.load() && m_voice.m_resetEpoch.load() == m_epoch;
    std::unique_lock<std::mutex> lock(m_voice.m_mutex);
    m_voice.m_cv.wait_for(lock, std::chrono::milliseconds(idle ? kIdleWaitMs : 5));
}

} // namespace ojp
