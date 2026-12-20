// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Distortion.h"

#include <algorithm>
#include <cmath>

namespace ojp {

void Distortion::configure(double drive)
{
    drive = std::clamp(drive, 0.0, 1.0);
    // Up to 30 dB of gain before the rounding.
    m_gain = static_cast<float>(std::pow(10.0, drive * 30.0 / 20.0));
    m_normal = drive > 0.0 ? 1.0f / std::tanh(m_gain) : 1.0f;
}

void Distortion::process(float *interleaved, size_t frames)
{
    if (!isActive())
        return;
    for (size_t i = 0; i < frames * 2; ++i)
        interleaved[i] = std::tanh(interleaved[i] * m_gain) * m_normal;
}

void BitCrusher::configure(double bits, double rate, double sampleRate)
{
    m_levels = bits < 16.0 ? static_cast<float>(std::pow(2.0, std::max(2.0, bits) - 1.0)) : 0.0f;
    m_hold = rate > 0.0 && rate < sampleRate ? sampleRate / rate : 1.0;
}

void BitCrusher::reset()
{
    m_counter = 0.0;
    m_held[0] = m_held[1] = 0.0f;
}

void BitCrusher::process(float *interleaved, size_t frames)
{
    if (!isActive())
        return;
    for (size_t i = 0; i < frames; ++i) {
        if (m_counter <= 0.0) {
            m_counter += m_hold;
            for (int channel = 0; channel < 2; ++channel) {
                float sample = interleaved[i * 2 + channel];
                if (m_levels > 0.0f)
                    sample = std::round(sample * m_levels) / m_levels;
                m_held[channel] = sample;
            }
        }
        m_counter -= 1.0;
        interleaved[i * 2] = m_held[0];
        interleaved[i * 2 + 1] = m_held[1];
    }
}

} // namespace ojp
