// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Echo.h"

#include <algorithm>
#include <cmath>

namespace ojp {

void Echo::prepare(double sampleRate)
{
    m_sampleRate = sampleRate;
    m_frames = static_cast<size_t>(std::ceil(kMaxSeconds * sampleRate)) + 1;
    m_buffer.assign(m_frames * 2, 0.0f);
    m_index = 0;
}

void Echo::configure(double mix, double seconds, double repeats)
{
    m_mix = static_cast<float>(std::clamp(mix, 0.0, 1.0));
    // Keep the repeats clearly below 1 so that the echo always dies away.
    m_feedback = static_cast<float>(std::clamp(repeats, 0.0, 0.95));
    const double frames = std::clamp(seconds, 0.001, kMaxSeconds) * m_sampleRate;
    m_delay = std::clamp<size_t>(static_cast<size_t>(std::lround(frames)), 1, m_frames > 1 ? m_frames - 1 : 1);
}

void Echo::reset()
{
    std::fill(m_buffer.begin(), m_buffer.end(), 0.0f);
    m_index = 0;
}

void Echo::process(float *interleaved, size_t frames)
{
    if (m_mix <= 0.0f || m_frames < 2)
        return;
    for (size_t i = 0; i < frames; ++i) {
        const size_t read = (m_index + m_frames - m_delay) % m_frames;
        for (int channel = 0; channel < 2; ++channel) {
            const float delayed = m_buffer[read * 2 + channel];
            float &sample = interleaved[i * 2 + channel];
            m_buffer[m_index * 2 + channel] = sample + delayed * m_feedback;
            sample += delayed * m_mix;
        }
        if (++m_index >= m_frames)
            m_index = 0;
    }
}

} // namespace ojp
