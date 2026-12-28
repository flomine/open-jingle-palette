// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "OutputFeed.h"

#include <algorithm>
#include <cstring>

namespace ojp {

namespace {

constexpr double kBufferSeconds = 0.5;
constexpr double kMaxCorrection = 0.003; // 0.3 %: far more than two sound cards differ, and inaudible
constexpr double kCorrectionSmoothing = 0.02;

// Smooth curve through four points (Catmull-Rom), between b and c.
float interpolate(float a, float b, float c, float d, float t)
{
    return b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
}

} // namespace

void OutputFeed::enable(bool on, int sampleRate)
{
    if (!on) {
        m_enabled.store(false, std::memory_order_release);
        return;
    }
    if (m_ring.capacity() == 0) {
        // Nobody has touched the buffer yet: neither side uses it before it is enabled.
        m_sampleRate = sampleRate;
        m_ring.setCapacity(static_cast<size_t>(kBufferSeconds * sampleRate) * 2);
    }
    m_skipTo.store(m_ring.written(), std::memory_order_release);
    m_enabled.store(true, std::memory_order_release);
}

void OutputFeed::push(const float *interleaved, size_t frames)
{
    if (!isEnabled())
        return;
    // Whole frames only: half a frame would swap left and right for good.
    m_ring.write(interleaved, std::min(frames, m_ring.writeAvailable() / 2) * 2);
}

void OutputFeed::noteBurst(size_t frames)
{
    if (frames > m_burst.load(std::memory_order_relaxed))
        m_burst.store(frames, std::memory_order_relaxed);
}

bool OutputFeed::nextFrame()
{
    float frame[2];
    if (m_ring.readAvailable() < 2)
        return false;
    m_ring.read(frame, 2);
    std::memmove(m_history[0], m_history[1], sizeof(float) * 6);
    m_history[3][0] = frame[0];
    m_history[3][1] = frame[1];
    return true;
}

void OutputFeed::pull(float *interleaved, size_t frames)
{
    if (!isEnabled()) {
        std::fill(interleaved, interleaved + frames * 2, 0.0f);
        return;
    }
    float discard[512];
    if (const size_t skipTo = m_skipTo.load(std::memory_order_acquire); m_ring.taken() < skipTo) {
        for (size_t left = skipTo - m_ring.taken(); left > 0;)
            left -= m_ring.read(discard, std::min<size_t>(512, left));
        m_primed = false;
    }

    // At most a fifth of the buffer, so that the limit below always fits in it.
    const double cushion = std::min(std::max(kCushionSeconds * m_sampleRate, 1.5 * static_cast<double>(m_burst.load())),
                                    kBufferSeconds * m_sampleRate / 5.0);
    const double wanted = static_cast<double>(frames);
    double available = static_cast<double>(m_ring.readAvailable() / 2);
    if (!m_primed) {
        // Wait for a small cushion, now and after the buffer ran dry.
        if (available < cushion + wanted) {
            std::fill(interleaved, interleaved + frames * 2, 0.0f);
            return;
        }
        std::memset(m_history, 0, sizeof(m_history));
        m_phase = 0.0;
        m_ratio = 1.0;
        m_primed = true;
    }
    // Far too much is waiting (this device stalled for a while): catch up at once.
    const double limit = cushion * 3.0 + wanted;
    if (available > limit) {
        for (size_t left = static_cast<size_t>(available - cushion - wanted) * 2; left > 0;)
            left -= m_ring.read(discard, std::min<size_t>(512, left));
        available = static_cast<double>(m_ring.readAvailable() / 2);
    }
    // The fuller the buffer, the faster it is read.
    const double error = (available - cushion - wanted) / cushion;
    const double target = 1.0 + std::clamp(error, -1.0, 1.0) * kMaxCorrection;
    m_ratio += (target - m_ratio) * kCorrectionSmoothing;

    for (size_t i = 0; i < frames; ++i) {
        for (m_phase += m_ratio; m_phase >= 1.0; m_phase -= 1.0) {
            if (!nextFrame()) {
                std::fill(interleaved + i * 2, interleaved + frames * 2, 0.0f);
                m_primed = false;
                return;
            }
        }
        const float t = static_cast<float>(m_phase);
        for (int c = 0; c < 2; ++c)
            interleaved[i * 2 + static_cast<size_t>(c)] =
                interpolate(m_history[0][c], m_history[1][c], m_history[2][c], m_history[3][c], t);
    }
}

} // namespace ojp
