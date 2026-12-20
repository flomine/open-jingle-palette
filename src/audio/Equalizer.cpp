// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Equalizer.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

// Coefficients from Robert Bristow-Johnson's "Audio EQ Cookbook".
void Biquad::design(Type type, double frequency, double gainDb, double q, double sampleRate)
{
    const bool pass = type == Type::LowPass || type == Type::HighPass; // these have no gain
    if ((!pass && gainDb == 0.0) || frequency <= 0.0 || frequency >= sampleRate / 2.0) {
        m_bypass = true;
        return;
    }
    const double a = std::pow(10.0, gainDb / 40.0);
    const double w0 = 2.0 * kPi * frequency / sampleRate;
    const double cosw = std::cos(w0);
    const double sinw = std::sin(w0);
    const double alpha = sinw / (2.0 * q);
    double b0, b1, b2, a0, a1, a2;
    switch (type) {
    case Type::Peak:
        b0 = 1.0 + alpha * a;
        b1 = -2.0 * cosw;
        b2 = 1.0 - alpha * a;
        a0 = 1.0 + alpha / a;
        a1 = -2.0 * cosw;
        a2 = 1.0 - alpha / a;
        break;
    case Type::LowShelf: {
        const double s = 2.0 * std::sqrt(a) * alpha;
        b0 = a * ((a + 1.0) - (a - 1.0) * cosw + s);
        b1 = 2.0 * a * ((a - 1.0) - (a + 1.0) * cosw);
        b2 = a * ((a + 1.0) - (a - 1.0) * cosw - s);
        a0 = (a + 1.0) + (a - 1.0) * cosw + s;
        a1 = -2.0 * ((a - 1.0) + (a + 1.0) * cosw);
        a2 = (a + 1.0) + (a - 1.0) * cosw - s;
        break;
    }
    case Type::LowPass:
        b0 = (1.0 - cosw) / 2.0;
        b1 = 1.0 - cosw;
        b2 = (1.0 - cosw) / 2.0;
        a0 = 1.0 + alpha;
        a1 = -2.0 * cosw;
        a2 = 1.0 - alpha;
        break;
    case Type::HighPass:
        b0 = (1.0 + cosw) / 2.0;
        b1 = -(1.0 + cosw);
        b2 = (1.0 + cosw) / 2.0;
        a0 = 1.0 + alpha;
        a1 = -2.0 * cosw;
        a2 = 1.0 - alpha;
        break;
    case Type::HighShelf:
    default: {
        const double s = 2.0 * std::sqrt(a) * alpha;
        b0 = a * ((a + 1.0) + (a - 1.0) * cosw + s);
        b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cosw);
        b2 = a * ((a + 1.0) + (a - 1.0) * cosw - s);
        a0 = (a + 1.0) - (a - 1.0) * cosw + s;
        a1 = 2.0 * ((a - 1.0) - (a + 1.0) * cosw);
        a2 = (a + 1.0) - (a - 1.0) * cosw - s;
        break;
    }
    }
    m_b0 = b0 / a0;
    m_b1 = b1 / a0;
    m_b2 = b2 / a0;
    m_a1 = a1 / a0;
    m_a2 = a2 / a0;
    m_bypass = false;
}

void Biquad::reset()
{
    m_z = {};
}

void Equalizer::configure(const std::array<double, Effects::kBands> &gains, double sampleRate)
{
    m_active = false;
    for (int i = 0; i < Effects::kBands; ++i) {
        const double gain = std::clamp(gains[i], -Effects::kMaxBandGain, Effects::kMaxBandGain);
        Biquad::Type type = Biquad::Type::Peak;
        if (i == 0)
            type = Biquad::Type::LowShelf;
        else if (i == Effects::kBands - 1)
            type = Biquad::Type::HighShelf;
        // Bands are about 1.3 octave apart; Q = 1.0 gives a smooth overlap.
        m_bands[i].design(type, Effects::kBandFrequencies[i], gain, type == Biquad::Type::Peak ? 1.0 : 0.8,
                          sampleRate);
        m_active = m_active || !m_bands[i].isBypassed();
    }
}

void Equalizer::reset()
{
    for (Biquad &band : m_bands)
        band.reset();
}

void Equalizer::process(float *interleaved, size_t frames)
{
    if (!m_active)
        return;
    for (size_t i = 0; i < frames; ++i) {
        float &l = interleaved[i * 2];
        float &r = interleaved[i * 2 + 1];
        for (Biquad &band : m_bands)
            band.process(l, r);
    }
}

} // namespace ojp
