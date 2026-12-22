// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Equalizer.h"

#include <array>
#include <cstddef>

namespace ojp {

// A high-pass and a low-pass filter, both with a slope of 24 dB per octave (two second-order
// stages each, as a fourth-order Butterworth filter): the low sounds, or the high sounds, are
// cut. A frequency of 0 turns the filter off.
class Filters {
public:
    void configure(double highPassHz, double lowPassHz, double sampleRate);
    void reset();
    bool isActive() const { return m_active; }
    void process(float *interleaved, size_t frames);

private:
    std::array<Biquad, 2> m_highPass;
    std::array<Biquad, 2> m_lowPass;
    bool m_active = false;
};

} // namespace ojp
