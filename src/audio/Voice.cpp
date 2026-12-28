// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Voice.h"

#include <SoundTouch.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <type_traits>

namespace ojp {

namespace {

constexpr long kChunkFrames = 1024;
constexpr int kIdleWaitMs = 200; // decoding thread of a voice that waits for a press
constexpr double kFileBufferSeconds = 0.75;
constexpr double kStreamBufferSeconds = 3.0;
constexpr double kFilePrimeSeconds = 0.25;
constexpr double kStreamPrimeSeconds = 1.0;
constexpr double kGainRampSeconds = 0.005;
// Without a longer seamless fade, the jump of a repeated part is mixed over this long.
constexpr double kPartFadeSeconds = 0.01;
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

void storeMax(std::atomic<float> &target, float value)
{
    float current = target.load(std::memory_order_relaxed);
    while (value > current && !target.compare_exchange_weak(current, value, std::memory_order_relaxed)) {
    }
}

} // namespace

Voice::Voice(std::string source, int sampleRate)
    : m_source(std::move(source))
    , m_sampleRate(sampleRate)
    , m_isStream(Decoder::isUrl(m_source))
    , m_decoder(std::make_unique<Decoder>())
{
    const double seconds = m_isStream ? kStreamBufferSeconds : kFileBufferSeconds;
    m_ring.setCapacity(static_cast<size_t>(seconds * sampleRate) * Decoder::kChannels);
    // The delay lines of the echo and of the reverb are large (about 0.9 MB together) and most
    // buttons never use them: the decoding thread allocates them when an effect asks for them.
    m_thread = std::thread(&Voice::decodeLoop, this);
}

Voice::~Voice()
{
    m_quit.store(true);
    m_decoder->abort();
    wake();
    if (m_thread.joinable())
        m_thread.join();
}

std::string Voice::errorMessage() const
{
    std::lock_guard<std::mutex> lock(m_errorMutex);
    return m_error;
}

void Voice::wake()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
    }
    m_cv.notify_all();
}

bool Voice::startIfPrimed()
{
    if (m_needsRewind.load() || m_primedEpoch.load() != m_resetEpoch.load())
        return false;
    if (!m_pendingPlay.exchange(false))
        return false;
    m_state.store(State::Playing);
    return true;
}

void Voice::play()
{
    const State current = m_state.load();
    if (current == State::Paused) {
        m_state.store(State::Playing);
        return;
    }
    if (current == State::Playing)
        return;
    m_cancelFade.store(true);
    m_fadingOut.store(false);
    m_ended.store(false);
    m_pendingPlay.store(true);
    startIfPrimed();
    wake();
}

void Voice::stop()
{
    m_pendingPlay.store(false);
    const bool wasIdle = m_state.load() == State::Stopped && !m_needsRewind.load() && m_consumed.load() == 0
                         && m_primedEpoch.load() == m_resetEpoch.load();
    m_state.store(State::Stopped);
    m_fadingOut.store(false);
    if (wasIdle)
        return;
    m_resetEpoch.fetch_add(1);
    wake();
}

void Voice::restart()
{
    stop();
    // stop() may have skipped the rewind if nothing was played yet.
    play();
}

void Voice::pause()
{
    State expected = State::Playing;
    m_state.compare_exchange_strong(expected, State::Paused);
}

void Voice::resume()
{
    State expected = State::Paused;
    m_state.compare_exchange_strong(expected, State::Playing);
}

void Voice::fadeOutAndStop(int milliseconds)
{
    if (m_state.load() == State::Stopped) {
        stop();
        return;
    }
    if (m_state.load() == State::Paused || milliseconds <= 0) {
        stop();
        return;
    }
    m_fadingOut.store(true);
    m_fadeRequestFrames.store(std::max(1, milliseconds * m_sampleRate / 1000));
}

void Voice::setEffects(const Effects &effects)
{
    bool soundChanged = false;
    {
        std::lock_guard<std::mutex> lock(m_effectsMutex);
        if (effects == m_effects)
            return;
        // What is read from the file (speed, pitch, direction) is already in the buffer of a
        // sound that waits for a press, and the audio thread cannot change it.
        soundChanged = effects.tempo != m_effects.tempo || effects.pitch != m_effects.pitch
                       || effects.rate != m_effects.rate || effects.reverse != m_effects.reverse;
        m_effects = effects;
        m_effectsVersion.fetch_add(1);
    }
    // A waiting sound is read again with the new setting, and a press that comes before it is
    // ready starts it as soon as it is, instead of playing the old buffer.
    if (soundChanged)
        refillIfStopped();
    wake(); // an idle decoding thread sleeps for a long time
}

void Voice::setStart(double seconds)
{
    seconds = std::max(0.0, seconds);
    if (m_start.exchange(seconds) == seconds)
        return;
    refillIfStopped();
}

void Voice::setOffset(double seconds)
{
    seconds = std::max(0.0, seconds);
    if (m_offset.exchange(seconds) == seconds)
        return;
    refillIfStopped();
}

void Voice::setEnd(double seconds)
{
    seconds = std::max(0.0, seconds);
    if (m_end.exchange(seconds) == seconds)
        return;
    refillIfStopped();
}

void Voice::setLoopPart(double from, double to, int count)
{
    from = std::max(0.0, from);
    to = std::max(0.0, to);
    count = std::max(0, count);
    const bool sameFrom = m_partFrom.exchange(from) == from;
    const bool sameTo = m_partTo.exchange(to) == to;
    const bool sameCount = m_partCount.exchange(count) == count;
    if (!(sameFrom && sameTo && sameCount))
        refillIfStopped();
}

bool Voice::devamp()
{
    if (!isVamping())
        return false;
    m_devamp.store(true);
    wake();
    return true;
}

Voice::PartTimes Voice::partTimes() const
{
    PartTimes times;
    const double fade = m_appliedPartFade.load();
    times.firstJump = m_appliedPartTo.load() - fade - m_appliedStart.load() - m_appliedOffset.load();
    times.pass = std::max(0.05, m_appliedPartTo.load() - m_appliedPartFrom.load() - fade);
    times.jumps = m_partJumps.load();
    return times;
}

bool Voice::isVamping() const
{
    if (!m_part.load() || !isActive())
        return false;
    const PartTimes times = partTimes();
    if (times.jumps < 0)
        return true;
    const double played = static_cast<double>(m_consumed.load()) / m_sampleRate * m_speed.load();
    return played < times.firstJump + (times.jumps - 1) * times.pass && times.jumps > 0;
}

bool Voice::isEndless() const
{
    return m_part.load() ? m_partJumps.load() < 0 : m_loop.load();
}

// A stopped voice is refilled with the new positions right away.
void Voice::refillIfStopped()
{
    if (m_state.load() == State::Stopped && !m_pendingPlay.load()) {
        m_resetEpoch.fetch_add(1);
        wake();
    }
}

double Voice::effectiveEnd(double start, double end) const
{
    const double total = duration();
    if (m_isStream || end <= start || (total > 0.0 && end >= total))
        return total;
    return end;
}

double Voice::end() const
{
    return effectiveEnd(m_start.load(), m_end.load());
}

double Voice::position() const
{
    const double start = m_appliedStart.load();
    // The first playback starts after the offset; loops come back to the start.
    const double first = start + m_appliedOffset.load();
    // Played time converted back to a position in the file.
    const double played = static_cast<double>(m_consumed.load()) / m_sampleRate * m_speed.load();
    const double total = effectiveEnd(start, m_appliedEnd.load());
    double seconds = first + played;
    if (m_reversed.load()) {
        // Reversed: the sound goes from its end down to its start.
        const double length = std::max(0.05, total - start);
        return std::clamp(total - std::fmod(played + m_appliedOffset.load(), length), start, total);
    }
    if (m_part.load()) {
        const PartTimes times = partTimes();
        if (times.jumps != 0 && played >= times.firstJump) {
            const double since = played - times.firstJump;
            double passes = std::floor(since / times.pass);
            if (times.jumps > 0)
                passes = std::min(passes, times.jumps - 1.0);
            seconds = m_appliedPartFrom.load() + since - passes * times.pass;
        }
        return total > 0.0 ? std::min(seconds, total) : seconds;
    }
    // With a seamless loop the end is mixed into the start, so each loop is shorter by the fade.
    const bool looping = m_loop.load();
    const double fade = looping ? m_appliedFade.load() : 0.0;
    if (total > start && looping && played >= total - first - fade)
        seconds = start + std::fmod(played - (total - first - fade), std::max(0.05, total - start - fade));
    if (total > 0.0)
        seconds = std::min(seconds, total);
    return seconds;
}

double Voice::remaining() const
{
    const double total = effectiveEnd(m_appliedStart.load(), m_appliedEnd.load());
    if (total <= 0.0)
        return 0.0;
    double left = total - position();
    if (m_part.load()) {
        // The repeats still to come count too.
        const PartTimes times = partTimes();
        const double played = static_cast<double>(m_consumed.load()) / m_sampleRate * m_speed.load();
        if (times.jumps > 0) {
            const double done = played < times.firstJump ? 0.0 : std::floor((played - times.firstJump) / times.pass) + 1.0;
            left += std::max(0.0, times.jumps - done) * times.pass;
        }
    }
    return std::max(0.0, left) / m_speed.load();
}

double Voice::repeatedSeconds() const
{
    if (!m_part.load())
        return 0.0;
    const PartTimes times = partTimes();
    return std::max(0, times.jumps) * times.pass;
}

void Voice::takePeak(float &left, float &right)
{
    left = m_peakLeft.exchange(0.0f);
    right = m_peakRight.exchange(0.0f);
}

void Voice::render(float *const *mixes, int count, uint32_t redirect, unsigned frames)
{
    if (m_state.load() != State::Playing) {
        // Tell the decoding thread it may safely rewind the ring buffer.
        m_audioAckEpoch.store(m_resetEpoch.load());
        return;
    }

    if (const long long from = m_dropFrom.load(); from >= 0) {
        // The answer is read by the decoding thread, which does not touch the buffer meanwhile.
        const auto position = static_cast<size_t>(from);
        const bool inTime = m_ring.taken() + frames * Decoder::kChannels <= position;
        if (inTime)
            m_ring.truncate(position);
        m_dropFrom.store(-1);
        m_dropAnswer.store(inTime ? 1 : -1);
    }

    if (m_cancelFade.exchange(false)) {
        m_fadeLevel = 1.0f;
        m_fadeStep = 0.0f;
    }
    const int fadeFrames = m_fadeRequestFrames.exchange(0);
    if (fadeFrames > 0)
        m_fadeStep = m_fadeLevel / static_cast<float>(fadeFrames);

    const uint32_t effectsVersion = m_effectsVersion.load();
    if (effectsVersion != m_appliedEffectsVersion && m_effectsMutex.try_lock()) {
        const Effects effects = m_effects;
        m_effectsMutex.unlock();
        m_filters.configure(effects.highPass, effects.lowPass, m_sampleRate);
        m_equalizer.configure(effects.eq, m_sampleRate);
        m_distortion.configure(effects.distortion / 100.0);
        m_crusher.configure(effects.crushBits, effects.crushRate >= Effects::kFullRate ? m_sampleRate : effects.crushRate,
                            m_sampleRate);
        m_compressor.configure(effects.compThreshold, effects.compRatio, effects.compAttack, effects.compRelease,
                               effects.compMakeup, m_sampleRate);
        m_limiter.configure(effects.limitCeiling, m_sampleRate);
        // Until their memory is there (a moment after they are asked for) they stay off.
        if (m_echoReady.load(std::memory_order_acquire))
            m_echo.configure(effects.echoMix / 100.0, effects.echoTime / 1000.0, effects.echoRepeats / 100.0);
        if (m_reverbReady.load(std::memory_order_acquire))
            m_reverb.configure(effects.reverbMix / 100.0, effects.reverbRoom / 100.0, effects.reverbDamping / 100.0);
        // Pan works like a balance control: the side away from the pan is lowered.
        const float pan = static_cast<float>(std::clamp(effects.pan / 100.0, -1.0, 1.0));
        m_panLeft = pan > 0.0f ? 1.0f - pan : 1.0f;
        m_panRight = pan < 0.0f ? 1.0f + pan : 1.0f;
        m_width = static_cast<float>(std::clamp(effects.width, 0.0, Effects::kMaxWidth) / 100.0);
        m_fadeInSeconds = effects.fadeIn;
        m_fadeOutSeconds = effects.fadeOut;
        m_fadeCurve = effects.fadeCurve;
        m_appliedEffectsVersion = effectsVersion;
    }
    uint32_t outputs = m_outputs.load();
    if (outputs & redirect)
        outputs = (outputs & ~redirect) | 1u;
    count = std::min(count, kMaxOutputs);
    if (m_consumed.load() == 0) {
        for (int o = 0; o < kMaxOutputs; ++o)
            m_sends[o] = outputs & (1u << o) ? 1.0f : 0.0f;
        // A new playback must not hear the tail of the previous one.
        m_filters.reset();
        m_equalizer.reset();
        m_crusher.reset();
        m_compressor.reset();
        if (m_echoReady.load(std::memory_order_acquire))
            m_echo.reset();
        if (m_reverbReady.load(std::memory_order_acquire))
            m_reverb.reset();
        m_limiter.reset();
    }

    const float target = m_targetGain.load();
    if (!m_gainInitialised) {
        m_currentGain = target;
        m_gainInitialised = true;
    }
    const float rampStep = 1.0f / static_cast<float>(kGainRampSeconds * m_sampleRate);

    // Fades follow the frames played since the sound (re)started.
    uint64_t played = m_consumed.load();
    const double fadeInFrames = m_fadeInSeconds * m_sampleRate;
    double fadeOutFrames = 0.0;
    double fadeOutFrom = -1.0;
    double playableFrames = 0.0;
    if (m_fadeOutSeconds > 0.0 && !m_isStream && !isEndless()) {
        const double start = m_appliedStart.load();
        const double total = effectiveEnd(start, m_appliedEnd.load());
        const double first = start + m_appliedOffset.load();
        if (total > first) {
            const double seconds = total - first + repeatedSeconds();
            playableFrames = seconds / m_speed.load() * m_sampleRate;
            fadeOutFrames = std::min(m_fadeOutSeconds * m_sampleRate, playableFrames);
            fadeOutFrom = playableFrames - fadeOutFrames;
        }
    }

    float buffer[kChunkFrames * Decoder::kChannels];
    unsigned done = 0;
    float peakL = 0.0f;
    float peakR = 0.0f;
    bool finished = false;
    bool faded = false;

    while (done < frames) {
        const unsigned want = std::min<unsigned>(frames - done, kChunkFrames);
        const size_t got = m_ring.read(buffer, want * Decoder::kChannels) / Decoder::kChannels;
        m_filters.process(buffer, got);
        m_equalizer.process(buffer, got);
        m_distortion.process(buffer, got);
        m_crusher.process(buffer, got);
        m_compressor.process(buffer, got);
        m_echo.process(buffer, got);
        m_reverb.process(buffer, got);
        m_limiter.process(buffer, got);
        applyStereoWidth(buffer, got, m_width);
        for (size_t i = 0; i < got; ++i) {
            if (m_currentGain < target)
                m_currentGain = std::min(target, m_currentGain + rampStep);
            else if (m_currentGain > target)
                m_currentGain = std::max(target, m_currentGain - rampStep);
            if (m_fadeStep > 0.0f)
                m_fadeLevel = std::max(0.0f, m_fadeLevel - m_fadeStep);
            float g = m_currentGain * m_fadeLevel;
            const double index = static_cast<double>(played + i);
            if (index < fadeInFrames)
                g *= fadeGain(m_fadeCurve, static_cast<float>(index / fadeInFrames));
            if (fadeOutFrom >= 0.0 && index >= fadeOutFrom)
                g *= fadeGain(m_fadeCurve, static_cast<float>((playableFrames - index) / fadeOutFrames));
            const float l = buffer[i * 2] * g * m_panLeft;
            const float r = buffer[i * 2 + 1] * g * m_panRight;
            buffer[i * 2] = l;
            buffer[i * 2 + 1] = r;
            peakL = std::max(peakL, std::fabs(l));
            peakR = std::max(peakR, std::fabs(r));
        }
        for (int o = 0; o < count; ++o) {
            float &send = m_sends[o];
            const float wanted = outputs & (1u << o) ? 1.0f : 0.0f;
            if (send == 0.0f && wanted == 0.0f)
                continue;
            float *mix = mixes[o] + static_cast<size_t>(done) * 2;
            for (size_t i = 0; i < got; ++i) {
                if (send != wanted)
                    send = wanted > send ? std::min(wanted, send + rampStep) : std::max(wanted, send - rampStep);
                mix[i * 2] += buffer[i * 2] * send;
                mix[i * 2 + 1] += buffer[i * 2 + 1] * send;
            }
        }
        done += static_cast<unsigned>(got);
        played += got;
        m_consumed.fetch_add(got);
        if (m_fadeStep > 0.0f && m_fadeLevel <= 0.0f) {
            faded = true;
            break;
        }
        if (got < want) {
            // Either the end of the sound, or a network underrun.
            if (m_eof.load() && m_ring.readAvailable() == 0)
                finished = true;
            break;
        }
    }

    storeMax(m_peakLeft, peakL);
    storeMax(m_peakRight, peakR);

    if (finished || faded) {
        m_fadeStep = 0.0f;
        m_fadeLevel = 1.0f;
        // Order matters: the rewind request must be visible before the state.
        m_needsRewind.store(true);
        if (finished)
            m_ended.store(true);
        m_fadingOut.store(false);
        m_state.store(State::Stopped);
    }
}

namespace {

// Feeds SoundTouch with float samples whatever its compiled sample type.
class TimeStretcher {
public:
    explicit TimeStretcher(int sampleRate)
    {
        m_stretch.setChannels(Decoder::kChannels);
        m_stretch.setSampleRate(static_cast<unsigned>(sampleRate));
    }

    void configure(const Effects &effects)
    {
        m_stretch.setTempoChange(effects.tempo);
        m_stretch.setPitchSemiTones(effects.pitch);
        m_stretch.setRateChange(effects.rate);
        m_active = effects.hasSpeedChange();
    }
    bool isActive() const { return m_active; }
    void clear() { m_stretch.clear(); }
    void flush() { m_stretch.flush(); }
    unsigned available() const { return m_stretch.numSamples(); }

    void put(const float *data, long frames)
    {
        if constexpr (std::is_same_v<soundtouch::SAMPLETYPE, float>) {
            m_stretch.putSamples(data, static_cast<unsigned>(frames));
        } else {
            m_convert.resize(static_cast<size_t>(frames) * Decoder::kChannels);
            for (size_t i = 0; i < m_convert.size(); ++i)
                m_convert[i] = static_cast<soundtouch::SAMPLETYPE>(std::clamp(data[i], -1.0f, 1.0f) * 32767.0f);
            m_stretch.putSamples(m_convert.data(), static_cast<unsigned>(frames));
        }
    }

    long receive(float *data, long maxFrames)
    {
        if constexpr (std::is_same_v<soundtouch::SAMPLETYPE, float>) {
            return m_stretch.receiveSamples(data, static_cast<unsigned>(maxFrames));
        } else {
            m_convert.resize(static_cast<size_t>(maxFrames) * Decoder::kChannels);
            const long got = m_stretch.receiveSamples(m_convert.data(), static_cast<unsigned>(maxFrames));
            for (long i = 0; i < got * Decoder::kChannels; ++i)
                data[i] = static_cast<float>(m_convert[static_cast<size_t>(i)]) / 32768.0f;
            return got;
        }
    }

private:
    soundtouch::SoundTouch m_stretch;
    std::vector<soundtouch::SAMPLETYPE> m_convert;
    bool m_active = false;
};

} // namespace

void Voice::decodeLoop()
{
    std::string error;
    // The place in the loading queue is kept until the sound is ready to be played.
    // (A stream may take ten seconds to answer: it must not hold up the files.)
    bool loading = !m_isStream && LoadGate::instance().enter(m_quit);
    if (!m_isStream && !loading)
        return;
    auto doneLoading = [&loading] {
        if (loading) {
            LoadGate::instance().leave();
            loading = false;
        }
    };
    struct Leave {
        std::function<void()> f;
        ~Leave() { f(); }
    } leaveAtExit{doneLoading};
    if (!m_decoder->open(m_source, m_sampleRate, &error)) {
        {
            std::lock_guard<std::mutex> lock(m_errorMutex);
            m_error = error;
        }
        m_failed.store(true);
        m_pendingPlay.store(false);
        return;
    }
    m_duration.store(m_decoder->duration());
    m_loaded.store(true);

    const size_t primeSamples =
        std::min(m_ring.capacity(),
                 static_cast<size_t>((m_isStream ? kStreamPrimeSeconds : kFilePrimeSeconds) * m_sampleRate)
                     * Decoder::kChannels);
    std::vector<float> chunk(kChunkFrames * Decoder::kChannels);
    uint32_t workingEpoch = 0;
    bool primed = false;
    bool atStart = true;
    TimeStretcher stretcher(m_sampleRate);
    uint32_t stretcherVersion = 0;
    bool inputDone = false; // the decoder has no more input for the stretcher
    long framesLeft = -1;   // frames before the end position, -1 = no end position
    long segmentFrames = -1;

    // Like Decoder::read(), but reports the end once the end position is reached.
    std::vector<float> reversedSound; // the whole segment, last frame first
    size_t reversedPos = 0;           // frames already given
    bool reversed = false;
    auto readSegment = [&](float *data) -> long {
        if (reversed) {
            const size_t total = reversedSound.size() / 2;
            const size_t n = std::min<size_t>(kChunkFrames, total - std::min(total, reversedPos));
            std::copy(reversedSound.begin() + reversedPos * 2, reversedSound.begin() + (reversedPos + n) * 2, data);
            reversedPos += n;
            return static_cast<long>(n);
        }
        if (framesLeft == 0)
            return 0;
        const long want = framesLeft < 0 ? kChunkFrames : std::min(framesLeft, kChunkFrames);
        const long n = m_decoder->read(data, want);
        if (n > 0 && framesLeft > 0)
            framesLeft -= n;
        return n;
    };
    auto rewindSegment = [&] {
        if (reversed) {
            reversedPos = 0;
            return true;
        }
        if (!m_decoder->seek(m_appliedStart.load()))
            return false;
        framesLeft = segmentFrames;
        return true;
    };

    // Seamless loop: the sound goes out delayed by the fade. At the end of the sound the delayed
    // part is the tail, which is mixed with the beginning of the next loop.
    std::vector<float> hold;
    auto readLooped = [&](float *data) -> long {
        long fade = 0;
        if (wholeLoop() && !m_isStream && m_decoder->isSeekable()) {
            const long wanted = m_loopFadeFrames.load();
            // Keep at least two thirds of the sound as it is.
            const long sound = segmentFrames > 0 ? segmentFrames
                                                 : std::lround((m_duration.load() - m_appliedStart.load()) * m_sampleRate);
            fade = std::clamp(sound / 3, 0L, wanted);
        }
        m_appliedFade.store(static_cast<double>(fade) / m_sampleRate);
        if (fade <= 0 && hold.empty())
            return readSegment(data);
        auto give = [&](long frames) {
            frames = std::min<long>(frames, std::min<long>(kChunkFrames, static_cast<long>(hold.size() / 2)));
            std::copy(hold.begin(), hold.begin() + frames * 2, data);
            hold.erase(hold.begin(), hold.begin() + frames * 2);
            return frames;
        };
        if (fade <= 0)
            return give(kChunkFrames); // the loop was turned off: let the rest go out
        for (;;) {
            const long n = readSegment(data);
            if (n > 0) {
                hold.insert(hold.end(), data, data + n * 2);
                const long out = static_cast<long>(hold.size() / 2) - fade;
                if (out > 0)
                    return give(out);
                continue;
            }
            const long tail = static_cast<long>(hold.size() / 2);
            if (tail <= 0)
                return 0;
            if (!rewindSegment())
                return give(kChunkFrames); // cannot loop: play the tail and end
            std::vector<float> head(static_cast<size_t>(tail) * 2);
            long got = 0;
            while (got < tail) {
                const long m = readSegment(chunk.data());
                if (m <= 0)
                    break;
                const long use = std::min(m, tail - got);
                std::copy(chunk.begin(), chunk.begin() + use * 2, head.begin() + got * 2);
                got += use;
            }
            if (got <= 0) {
                hold.clear();
                return 0;
            }
            // Equal-power mix of the tail (going down) with the head (coming up).
            std::vector<float> mixed(static_cast<size_t>(got) * 2);
            const long tailStart = tail - got;
            for (long i = 0; i < got; ++i) {
                const double t = (static_cast<double>(i) + 0.5) / static_cast<double>(got);
                const float down = static_cast<float>(std::cos(t * 1.5707963267948966));
                const float up = static_cast<float>(std::sin(t * 1.5707963267948966));
                for (int c = 0; c < 2; ++c)
                    mixed[i * 2 + c] = hold[(tailStart + i) * 2 + c] * down + head[i * 2 + c] * up;
            }
            hold = std::move(mixed);
        }
    };

    // A part of the sound that is repeated: positions are frames counted from the beginning of
    // the file. The end of the part (`fade` frames) is mixed into its beginning.
    struct Part {
        long from = 0;
        long to = 0;
        long fade = 0;
        long cursor = 0;    // the next frame to read
        long end = -1;      // where the sound ends, -1 = the end of the file
        int jumps = 0;      // done so far
        int limit = 0;      // how many are wanted, -1 = no end
        double given = 0.0; // frames given so far, as they come out (speed changes included)
        std::vector<float> ready; // mixed frames, to be given first
    } part;
    struct Jump {
        size_t frame = 0; // in the output
        int number = 0;   // 1 for the first one
    };
    std::deque<Jump> jumps;
    // After a devamp: what was going to be played, mixed with what is played instead.
    std::vector<float> dropped;
    size_t droppedPos = 0;
    bool dropping = false; // waiting for the audio thread
    bool droppedEof = false;

    auto readFrames = [&](std::vector<float> &out, long frames) {
        out.clear();
        while (static_cast<long>(out.size() / 2) < frames) {
            const long n = m_decoder->read(chunk.data(), std::min(kChunkFrames, frames - static_cast<long>(out.size() / 2)));
            if (n <= 0)
                break;
            out.insert(out.end(), chunk.begin(), chunk.begin() + n * 2);
        }
        return static_cast<long>(out.size() / 2);
    };
    // Like readSegment(), with the repeats.
    auto readPart = [&](float *data) -> long {
        auto giveReady = [&] {
            const long n = std::min<long>(kChunkFrames, static_cast<long>(part.ready.size() / 2));
            std::copy(part.ready.begin(), part.ready.begin() + n * 2, data);
            part.ready.erase(part.ready.begin(), part.ready.begin() + n * 2);
            return n;
        };
        if (!part.ready.empty())
            return giveReady();
        if (part.limit < 0 || part.jumps < part.limit) {
            const long untilJump = part.to - part.fade - part.cursor;
            if (untilJump > 0) {
                const long n = m_decoder->read(data, std::min(kChunkFrames, untilJump));
                if (n > 0) {
                    part.cursor += n;
                    return n;
                }
            }
            std::vector<float> tail;
            std::vector<float> head;
            const long tailFrames = readFrames(tail, part.fade);
            const long headFrames = m_decoder->seek(static_cast<double>(part.from) / m_sampleRate)
                                        ? readFrames(head, part.fade)
                                        : 0;
            if (headFrames <= 0) {
                part.limit = part.jumps; // cannot go back: play the end of the part and stop
                part.end = 0;
                m_partJumps.store(part.jumps);
                part.ready = std::move(tail);
                return tailFrames > 0 ? giveReady() : 0;
            }
            // A long mix keeps the power, a short one (which only avoids a click) the level.
            const bool equalPower = headFrames > std::lround(2.0 * kPartFadeSeconds * m_sampleRate);
            for (long i = 0; i < std::min(tailFrames, headFrames); ++i) {
                const double t = (static_cast<double>(i) + 0.5) / static_cast<double>(headFrames);
                const auto up = static_cast<float>(equalPower ? std::sin(t * 1.5707963267948966) : t);
                const auto down = static_cast<float>(equalPower ? std::cos(t * 1.5707963267948966) : 1.0 - t);
                for (int c = 0; c < 2; ++c)
                    head[i * 2 + c] = tail[i * 2 + c] * down + head[i * 2 + c] * up;
            }
            part.cursor = part.from + headFrames;
            ++part.jumps;
            jumps.push_back({static_cast<size_t>(std::llround(part.given)), part.jumps});
            part.ready = std::move(head);
            return giveReady();
        }
        const long left = part.end < 0 ? kChunkFrames : std::min(kChunkFrames, part.end - part.cursor);
        if (left <= 0)
            return 0;
        const long n = m_decoder->read(data, left);
        if (n > 0)
            part.cursor += n;
        return n;
    };
    auto readSound = [&](float *data) { return m_part.load() ? readPart(data) : readLooped(data); };
    auto writeRing = [&](long frames) {
        const size_t total = dropped.size() / 2;
        for (long i = 0; i < frames && droppedPos < total; ++i, ++droppedPos) {
            const float up = (static_cast<float>(droppedPos) + 0.5f) / static_cast<float>(total);
            for (int c = 0; c < 2; ++c)
                chunk[i * 2 + c] = dropped[droppedPos * 2 + c] * (1.0f - up) + chunk[i * 2 + c] * up;
        }
        m_ring.write(chunk.data(), static_cast<size_t>(frames) * Decoder::kChannels);
    };

    while (!m_quit.load()) {
        if (m_needsRewind.load()) {
            m_resetEpoch.fetch_add(1);
            m_needsRewind.store(false);
        }

        const uint32_t epoch = m_resetEpoch.load();
        if (epoch != workingEpoch) {
            // The very first fill needs no acknowledgement: nothing was played yet.
            if (workingEpoch != 0 && m_audioAckEpoch.load() != epoch) {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait_for(lock, std::chrono::milliseconds(2));
                continue;
            }
            m_ring.reset();
            hold.clear();
            m_dropFrom.store(-1);
            m_dropAnswer.store(0);
            m_devamp.store(false);
            dropping = false;
            dropped.clear();
            droppedPos = 0;
            jumps.clear();
            m_consumed.store(0);
            m_eof.store(false);
            const double start = m_isStream ? 0.0 : std::min(m_start.load(), std::max(0.0, m_duration.load() - 0.05));
            m_appliedStart.store(start);
            const double end = m_end.load();
            m_appliedEnd.store(end);
            const double stopAt = effectiveEnd(start, end);
            const bool cut = !m_isStream && end > start && stopAt == end;
            // The offset only delays the first playback; it must leave some sound to play.
            const double offset = m_isStream ? 0.0
                                             : std::clamp(m_offset.load(), 0.0, std::max(0.0, stopAt - start - 0.05));
            m_appliedOffset.store(offset);
            const double first = start + offset;
            segmentFrames = cut ? std::lround((end - start) * m_sampleRate) : -1;
            framesLeft = cut ? std::lround((end - first) * m_sampleRate) : -1;
            // Reverse playback: the whole segment is read and turned round.
            reversed = false;
            reversedSound.clear();
            reversedSound.shrink_to_fit();
            reversedPos = 0;
            m_reversed.store(false);
            if (!m_isStream && m_reverse.load() && m_decoder->isSeekable()) {
                const double stopAtSeconds = stopAt > start ? stopAt : m_duration.load();
                const long wanted = std::lround((stopAtSeconds - start) * m_sampleRate);
                if (wanted > 0 && wanted <= std::lround(Effects::kMaxReverseSeconds * m_sampleRate)
                    && m_decoder->seek(start)) {
                    reversedSound.reserve(static_cast<size_t>(wanted) * 2);
                    long left = wanted;
                    while (left > 0 && !m_quit.load()) {
                        const long n = m_decoder->read(chunk.data(), std::min(left, kChunkFrames));
                        if (n <= 0)
                            break;
                        reversedSound.insert(reversedSound.end(), chunk.begin(), chunk.begin() + n * 2);
                        left -= n;
                    }
                    const size_t frames = reversedSound.size() / 2;
                    for (size_t i = 0; i < frames / 2; ++i) {
                        std::swap(reversedSound[i * 2], reversedSound[(frames - 1 - i) * 2]);
                        std::swap(reversedSound[i * 2 + 1], reversedSound[(frames - 1 - i) * 2 + 1]);
                    }
                    reversed = frames > 0;
                    reversedPos = reversed ? std::min(frames - 1, static_cast<size_t>(std::lround(offset * m_sampleRate))) : 0;
                    m_reversed.store(reversed);
                    atStart = false; // the decoder was moved: seek again before the next normal play
                }
            }
            // The repeated part, which must lie ahead and inside the sound.
            part = Part();
            const double partFrom = std::max(start, m_partFrom.load());
            const double partTo = stopAt > 0.0 ? std::min(stopAt, m_partTo.load()) : m_partTo.load();
            const int partCount = m_partCount.load();
            const bool repeats = !m_isStream && !reversed && m_decoder->isSeekable() && partTo > first + 0.05
                                 && partTo > partFrom + 0.05;
            if (repeats) {
                double seamless = 0.0;
                {
                    std::lock_guard<std::mutex> lock(m_effectsMutex);
                    seamless = std::clamp(m_effects.loopFade, 0.0, Effects::kMaxLoopFade);
                }
                part.from = std::lround(partFrom * m_sampleRate);
                part.to = std::lround(partTo * m_sampleRate);
                part.fade = std::min({std::lround(std::max(kPartFadeSeconds, seamless) * m_sampleRate),
                                      (part.to - part.from) / 3, std::lround((partTo - first) * m_sampleRate)});
                part.cursor = std::lround(first * m_sampleRate);
                part.end = cut ? std::lround(end * m_sampleRate) : -1;
                part.limit = partCount - 1; // -1 = no end
                m_appliedPartFrom.store(partFrom);
                m_appliedPartTo.store(partTo);
                m_appliedPartFade.store(static_cast<double>(part.fade) / m_sampleRate);
                m_partJumps.store(part.limit);
            }
            m_part.store(repeats);
            if (!reversed && (!atStart || first > 0.0)) {
                bool ok = !m_isStream && m_decoder->seek(first);
                if (!ok) {
                    // Live streams are reconnected to get the current audio.
                    ok = m_decoder->open(m_source, m_sampleRate, &error);
                    if (!ok) {
                        std::lock_guard<std::mutex> lock(m_errorMutex);
                        m_error = error;
                    }
                }
                if (!ok)
                    m_eof.store(true);
            }
            atStart = !reversed;
            workingEpoch = epoch;
            primed = false;
            stretcher.clear();
            inputDone = false;
        }

        // Pick up new speed settings. They are heard once the samples already
        // in the ring buffer have been played.
        if (const uint32_t version = m_effectsVersion.load(); version != stretcherVersion) {
            Effects effects;
            {
                std::lock_guard<std::mutex> lock(m_effectsMutex);
                effects = m_effects;
            }
            if (m_isStream) {
                effects.tempo = effects.pitch = effects.rate = 0.0;
            }
            // The echo and the reverb get their memory here, away from the audio thread; the
            // new version makes the audio thread configure them.
            bool memoryAdded = false;
            if (effects.echoMix > 0.0 && !m_echoReady.load()) {
                m_echo.prepare(m_sampleRate);
                m_echoReady.store(true, std::memory_order_release);
                memoryAdded = true;
            }
            if (effects.reverbMix > 0.0 && !m_reverbReady.load()) {
                m_reverb.prepare(m_sampleRate);
                m_reverbReady.store(true, std::memory_order_release);
                memoryAdded = true;
            }
            if (memoryAdded)
                m_effectsVersion.fetch_add(1);
            if (stretcher.isActive() && !effects.hasSpeedChange())
                stretcher.clear();
            stretcher.configure(effects);
            if (effects.reverse != m_reverse.load()) {
                m_reverse.store(effects.reverse);
                // A sound that is waiting is read again; one that plays changes at its next play.
                if (m_state.load() == State::Stopped)
                    m_needsRewind.store(true);
            }
            m_speed.store(effects.hasSpeedChange() ? effects.speed() : 1.0);
            m_loopFadeFrames.store(std::lround(std::clamp(effects.loopFade, 0.0, Effects::kMaxLoopFade) * m_sampleRate));
            stretcherVersion = version;
        }

        while (!jumps.empty() && jumps.front().frame + static_cast<size_t>(m_sampleRate) < m_ring.taken() / 2)
            jumps.pop_front();
        if (dropping) {
            const int answer = m_dropAnswer.exchange(0);
            if (answer == 0) {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait_for(lock, std::chrono::milliseconds(2));
                continue;
            }
            dropping = false;
            if (answer < 0) {
                m_eof.store(droppedEof); // too late for this jump: try the next one
            } else {
                // The buffer now ends just before the jump: go on with the end of the part.
                const size_t from = m_ring.written();
                dropped.resize(static_cast<size_t>(std::lround(kPartFadeSeconds * m_sampleRate)) * 2);
                droppedPos = 0;
                m_ring.peek(from, dropped.data(), dropped.size());
                while (jumps.size() > 1 && jumps.back().frame > from / 2)
                    jumps.pop_back();
                part.jumps = part.limit = jumps.back().number - 1;
                jumps.pop_back();
                part.ready.clear();
                part.given = static_cast<double>(from / 2);
                part.cursor = part.to - part.fade;
                m_partJumps.store(part.limit);
                m_decoder->seek(static_cast<double>(part.cursor) / m_sampleRate);
                stretcher.clear();
                inputDone = false;
                m_devamp.store(false);
            }
        } else if (m_devamp.load() && primed) {
            const size_t soon = m_ring.taken() / 2 + static_cast<size_t>(kDevampMarginSeconds * m_sampleRate);
            const auto next = std::find_if(jumps.begin(), jumps.end(), [&](const Jump &jump) { return jump.frame >= soon; });
            if (next == jumps.end()) {
                // The jump is not read yet: it will not be made.
                part.limit = part.jumps;
                m_partJumps.store(part.limit);
                m_devamp.store(false);
            } else if (m_ring.written() / 2
                       >= next->frame + static_cast<size_t>(std::lround(kPartFadeSeconds * m_sampleRate))) {
                droppedEof = m_eof.exchange(false);
                dropping = true;
                m_dropAnswer.store(0);
                m_dropFrom.store(static_cast<long long>(next->frame) * Decoder::kChannels);
                continue;
            }
        }

        bool didWork = false;
        if (stretcher.isActive() && !m_eof.load()) {
            const size_t space = m_ring.writeAvailable() / Decoder::kChannels;
            if (stretcher.available() > 0 && space > 0) {
                const long got = stretcher.receive(chunk.data(), static_cast<long>(std::min<size_t>(space, kChunkFrames)));
                writeRing(got);
                didWork = got > 0;
            } else if (stretcher.available() == 0 && !inputDone) {
                const long n = readSound(chunk.data());
                if (n > 0) {
                    stretcher.put(chunk.data(), n);
                    part.given += static_cast<double>(n) / m_speed.load();
                    atStart = false;
                    didWork = true;
                } else if (n == 0 && wholeLoop() && m_decoder->isSeekable()
                           && rewindSegment()) {
                    didWork = true;
                } else {
                    stretcher.flush();
                    inputDone = true;
                    didWork = true;
                }
            } else if (stretcher.available() == 0 && inputDone) {
                m_eof.store(true);
            }
        } else if (!m_eof.load() && m_ring.writeAvailable() >= chunk.size()) {
            const long n = readSound(chunk.data());
            if (n > 0) {
                writeRing(n);
                part.given += static_cast<double>(n);
                atStart = false;
                didWork = true;
            } else if (n == 0 && wholeLoop() && m_decoder->isSeekable() && rewindSegment()) {
                didWork = true;
            } else {
                m_eof.store(true);
            }
        }

        if (!primed && (m_eof.load() || m_ring.readAvailable() >= primeSamples)) {
            primed = true;
            doneLoading();
            m_primedEpoch.store(epoch);
            startIfPrimed();
        }

        if (!didWork) {
            // A voice that is ready and waiting for a press has nothing to refill: it sleeps
            // for a long time (play(), stop() and the setters wake it). With a hundred buttons,
            // waking every one of them 200 times a second used a large part of a core.
            const bool idle = primed && m_state.load() == State::Stopped && !m_pendingPlay.load()
                              && !m_needsRewind.load() && m_resetEpoch.load() == workingEpoch;
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait_for(lock, std::chrono::milliseconds(idle ? kIdleWaitMs : 5));
        }
    }
}

} // namespace ojp
