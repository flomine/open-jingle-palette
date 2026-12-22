// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <cstddef>

namespace ojp {

// Distortion: the sound is amplified and then rounded off, like a saturated amplifier or a
// damaged loudspeaker.
class Distortion {
public:
    // `drive` is in the 0..1 range; 0 turns it off.
    void configure(double drive);
    bool isActive() const { return m_gain > 1.0f; }
    void process(float *interleaved, size_t frames);

private:
    float m_gain = 1.0f;
    float m_normal = 1.0f; // brings a full-scale sound back to full scale
};

// A bit crusher: the sound is made coarser, by keeping fewer bits for each sample and by
// repeating samples (a lower sample rate), like an old digital device or a robot voice.
class BitCrusher {
public:
    // `bits` of 16 or more and a `rate` at or above the sample rate leave the sound alone.
    void configure(double bits, double rate, double sampleRate);
    void reset();
    bool isActive() const { return m_levels > 0.0f || m_hold > 1.0; }
    void process(float *interleaved, size_t frames);

private:
    float m_levels = 0.0f; // steps per unit, 0: bits not reduced
    double m_hold = 1.0;   // frames each sample is kept
    double m_counter = 0.0;
    float m_held[2] = {0.0f, 0.0f};
};

} // namespace ojp
