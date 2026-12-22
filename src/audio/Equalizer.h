// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Effects.h"

#include <array>
#include <cstddef>

namespace ojp {

// Second-order IIR filter (transposed direct form II), stereo.
class Biquad {
public:
    enum class Type { LowShelf, Peak, HighShelf, LowPass, HighPass };

    void design(Type type, double frequency, double gainDb, double q, double sampleRate);
    void reset();
    void setBypass() { m_bypass = true; }
    bool isBypassed() const { return m_bypass; }

    void process(float &left, float &right)
    {
        if (m_bypass)
            return;
        left = run(left, m_z[0]);
        right = run(right, m_z[1]);
    }

private:
    float run(float x, std::array<double, 2> &z)
    {
        const double y = m_b0 * x + z[0];
        z[0] = m_b1 * x - m_a1 * y + z[1];
        z[1] = m_b2 * x - m_a2 * y;
        return static_cast<float>(y);
    }

    double m_b0 = 1.0, m_b1 = 0.0, m_b2 = 0.0, m_a1 = 0.0, m_a2 = 0.0;
    std::array<std::array<double, 2>, 2> m_z{};
    bool m_bypass = true;
};

// Seven band graphic equalizer: shelves at both ends, peaking filters between.
class Equalizer {
public:
    void configure(const std::array<double, Effects::kBands> &gains, double sampleRate);
    void reset();
    bool isActive() const { return m_active; }
    void process(float *interleaved, size_t frames);

private:
    std::array<Biquad, Effects::kBands> m_bands;
    bool m_active = false;
};

} // namespace ojp
