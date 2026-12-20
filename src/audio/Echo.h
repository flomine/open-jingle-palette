// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <cstddef>
#include <vector>

namespace ojp {

// A stereo echo: a delay line whose output is fed back into its input, so that the sound is
// repeated, each time softer.
class Echo {
public:
    // Longest delay, in seconds.
    static constexpr double kMaxSeconds = 2.0;

    // Allocates the delay line. Not real-time safe: call it before use.
    void prepare(double sampleRate);
    // `mix` and `repeats` are in the 0..1 range (a mix of 0 turns the echo off; the repeats
    // are the share of each echo that comes back); `seconds` is the time between two echoes.
    // Real-time safe.
    void configure(double mix, double seconds, double repeats);
    void reset();
    bool isActive() const { return m_mix > 0.0f; }
    void process(float *interleaved, size_t frames);

private:
    std::vector<float> m_buffer; // interleaved stereo, a circular buffer
    size_t m_frames = 0;         // its length, in frames
    size_t m_index = 0;          // next frame to write
    size_t m_delay = 1;          // delay, in frames
    float m_mix = 0.0f;
    float m_feedback = 0.0f;
    double m_sampleRate = 44100.0;
};

} // namespace ojp
