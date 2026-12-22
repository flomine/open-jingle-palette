// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <cstddef>

namespace ojp {

// A compressor: when the sound goes above the threshold, it is lowered, which evens out the
// level of a spoken jingle or an ambience. The two channels are lowered together so that the
// stereo image does not move.
class Compressor {
public:
    // `thresholdDb` of 0 or more turns it off. `ratio` is the number of decibels above the
    // threshold that become one decibel at the output. Times in milliseconds, make-up in dB.
    void configure(double thresholdDb, double ratio, double attackMs, double releaseMs, double makeupDb,
                   double sampleRate);
    void reset();
    bool isActive() const { return m_active; }
    void process(float *interleaved, size_t frames);

private:
    bool m_active = false;
    double m_threshold = 0.0;
    double m_slope = 0.0;  // 1 - 1 / ratio
    double m_attack = 0.0; // smoothing coefficients, per frame
    double m_release = 0.0;
    float m_makeup = 1.0f;
    double m_envelopeDecay = 0.0; // how fast the peak follower lets go, per frame
    double m_envelope = 0.0;      // level of the last peaks, linear
    double m_reduction = 0.0;     // current reduction, in dB
};

// A limiter: nothing goes above the ceiling. It reacts at once, so that no peak gets through,
// and lets go slowly.
class Limiter {
public:
    // `ceilingDb` of 0 or more turns it off.
    void configure(double ceilingDb, double sampleRate);
    void reset();
    bool isActive() const { return m_active; }
    void process(float *interleaved, size_t frames);

private:
    bool m_active = false;
    float m_ceiling = 1.0f;
    float m_release = 0.0f;
    float m_gain = 1.0f;
};

} // namespace ojp
