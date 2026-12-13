// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Voice.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace ojp {

namespace {

constexpr long kChunkFrames = 1024;
constexpr double kFileBufferSeconds = 0.75;
constexpr double kStreamBufferSeconds = 3.0;
constexpr double kFilePrimeSeconds = 0.25;
constexpr double kStreamPrimeSeconds = 1.0;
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
    m_reverb.prepare(sampleRate);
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
    std::lock_guard<std::mutex> lock(m_effectsMutex);
    if (effects == m_effects)
        return;
    m_effects = effects;
    m_effectsVersion.fetch_add(1);
}

void Voice::setStart(double seconds)
{
    seconds = std::max(0.0, seconds);
    if (m_start.exchange(seconds) == seconds)
        return;
    // A stopped voice is refilled from the new position right away.
    if (m_state.load() == State::Stopped && !m_pendingPlay.load()) {
        m_resetEpoch.fetch_add(1);
        wake();
    }
}

double Voice::position() const
{
    const double start = m_appliedStart.load();
    double seconds = static_cast<double>(m_consumed.load()) / m_sampleRate;
    const double total = duration();
    if (total > start && m_loop.load())
        seconds = std::fmod(seconds, total - start);
    seconds += start;
    if (total > 0.0)
        seconds = std::min(seconds, total);
    return seconds;
}

double Voice::remaining() const
{
    const double total = duration();
    if (total <= 0.0)
        return 0.0;
    return std::max(0.0, total - position());
}

void Voice::takePeak(float &left, float &right)
{
    left = m_peakLeft.exchange(0.0f);
    right = m_peakRight.exchange(0.0f);
}

void Voice::render(float *mix, unsigned frames)
{
    if (m_state.load() != State::Playing) {
        // Tell the decoding thread it may safely rewind the ring buffer.
        m_audioAckEpoch.store(m_resetEpoch.load());
        return;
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
        m_equalizer.configure(effects.eq, m_sampleRate);
        m_reverb.configure(effects.reverbMix / 100.0, effects.reverbRoom / 100.0, effects.reverbDamping / 100.0);
        m_appliedEffectsVersion = effectsVersion;
    }
    if (m_consumed.load() == 0) {
        // A new playback must not hear the tail of the previous one.
        m_equalizer.reset();
        m_reverb.reset();
    }

    const float target = m_targetGain.load();
    if (!m_gainInitialised) {
        m_currentGain = target;
        m_gainInitialised = true;
    }
    const float rampStep = 1.0f / static_cast<float>(kGainRampSeconds * m_sampleRate);

    float buffer[kChunkFrames * Decoder::kChannels];
    unsigned done = 0;
    float peakL = 0.0f;
    float peakR = 0.0f;
    bool finished = false;
    bool faded = false;

    while (done < frames) {
        const unsigned want = std::min<unsigned>(frames - done, kChunkFrames);
        const size_t got = m_ring.read(buffer, want * Decoder::kChannels) / Decoder::kChannels;
        m_equalizer.process(buffer, got);
        m_reverb.process(buffer, got);
        for (size_t i = 0; i < got; ++i) {
            if (m_currentGain < target)
                m_currentGain = std::min(target, m_currentGain + rampStep);
            else if (m_currentGain > target)
                m_currentGain = std::max(target, m_currentGain - rampStep);
            if (m_fadeStep > 0.0f)
                m_fadeLevel = std::max(0.0f, m_fadeLevel - m_fadeStep);
            const float g = m_currentGain * m_fadeLevel;
            const float l = buffer[i * 2] * g;
            const float r = buffer[i * 2 + 1] * g;
            mix[(done + i) * 2] += l;
            mix[(done + i) * 2 + 1] += r;
            peakL = std::max(peakL, std::fabs(l));
            peakR = std::max(peakR, std::fabs(r));
        }
        done += static_cast<unsigned>(got);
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

void Voice::decodeLoop()
{
    std::string error;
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
            m_consumed.store(0);
            m_eof.store(false);
            const double start = m_isStream ? 0.0 : std::min(m_start.load(), std::max(0.0, m_duration.load() - 0.05));
            m_appliedStart.store(start);
            if (!atStart || start > 0.0) {
                bool ok = !m_isStream && m_decoder->seek(start);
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
            atStart = true;
            workingEpoch = epoch;
            primed = false;
        }

        bool didWork = false;
        if (!m_eof.load() && m_ring.writeAvailable() >= chunk.size()) {
            const long n = m_decoder->read(chunk.data(), kChunkFrames);
            if (n > 0) {
                m_ring.write(chunk.data(), static_cast<size_t>(n) * Decoder::kChannels);
                atStart = false;
                didWork = true;
            } else if (n == 0 && m_loop.load() && m_decoder->isSeekable() && m_decoder->seek(m_appliedStart.load())) {
                didWork = true;
            } else {
                m_eof.store(true);
            }
        }

        if (!primed && (m_eof.load() || m_ring.readAvailable() >= primeSamples)) {
            primed = true;
            m_primedEpoch.store(epoch);
            startIfPrimed();
        }

        if (!didWork) {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait_for(lock, std::chrono::milliseconds(5));
        }
    }
}

} // namespace ojp
