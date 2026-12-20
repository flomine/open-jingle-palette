// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Filters.h"

namespace ojp {

namespace {
// Quality factors of the two sections of a fourth-order Butterworth filter.
constexpr double kQ[2] = {0.54119610, 1.30656296};
} // namespace

void Filters::configure(double highPassHz, double lowPassHz, double sampleRate)
{
    m_active = false;
    for (int stage = 0; stage < 2; ++stage) {
        m_highPass[stage].design(Biquad::Type::HighPass, highPassHz, 0.0, kQ[stage], sampleRate);
        m_lowPass[stage].design(Biquad::Type::LowPass, lowPassHz, 0.0, kQ[stage], sampleRate);
        m_active = m_active || !m_highPass[stage].isBypassed() || !m_lowPass[stage].isBypassed();
    }
}

void Filters::reset()
{
    for (int stage = 0; stage < 2; ++stage) {
        m_highPass[stage].reset();
        m_lowPass[stage].reset();
    }
}

void Filters::process(float *interleaved, size_t frames)
{
    if (!m_active)
        return;
    for (size_t i = 0; i < frames; ++i) {
        float &l = interleaved[i * 2];
        float &r = interleaved[i * 2 + 1];
        for (int stage = 0; stage < 2; ++stage) {
            m_highPass[stage].process(l, r);
            m_lowPass[stage].process(l, r);
        }
    }
}

} // namespace ojp
