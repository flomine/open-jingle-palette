// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "RingBuffer.h"

#include <atomic>
#include <cstddef>

namespace ojp {

// Carries a stereo signal from the main output, which mixes the sounds, to another audio
// device. Two devices never run at exactly the same speed: the signal is played very slightly
// faster or slower so that the buffer between them neither fills up nor runs dry.
//
// push() is called by the main device, pull() by the other one, the rest by the control thread.
class OutputFeed {
public:
    // The signal waits at least this long in the buffer, so the other device is late by as much.
    static constexpr double kCushionSeconds = 0.05;

    // Starts or stops accepting audio. The buffer is allocated the first time only.
    void enable(bool on, int sampleRate);
    bool isEnabled() const { return m_enabled.load(std::memory_order_acquire); }

    // Adds frames; what does not fit (the other device stalled) is dropped.
    void push(const float *interleaved, size_t frames);
    // How many frames the main device asks for at once: the buffer must hold more than that.
    void noteBurst(size_t frames);
    // Always fills `frames` frames, with silence when there is nothing to play.
    void pull(float *interleaved, size_t frames);

private:
    bool nextFrame();

    RingBuffer m_ring;
    int m_sampleRate = 48000;
    std::atomic<bool> m_enabled{false};
    std::atomic<size_t> m_skipTo{0};  // the puller must forget what was written before this
    std::atomic<size_t> m_burst{0};   // the most frames the main device mixed at once
    // The puller only.
    bool m_primed = false;
    double m_phase = 0.0;    // position between m_history[1] and m_history[2]
    double m_ratio = 1.0;    // frames read for each frame played
    float m_history[4][2]{}; // the frames around the position, for the interpolation
};

} // namespace ojp
