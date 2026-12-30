// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Voice.h"

#include "SegmentReader.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

constexpr double kFileBufferSeconds = 0.75;
constexpr double kStreamBufferSeconds = 3.0;
constexpr double kGainRampSeconds = 0.005;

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

} // namespace ojp
