// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace ojp {

// Holds a stereo signal back by a chosen number of frames, to line up loudspeakers that do not
// play at the same time. Used by the audio thread only.
class DelayLine {
public:
    explicit DelayLine(size_t maxFrames = 0) { allocate(maxFrames); }
    // Before the audio starts.
    void allocate(size_t maxFrames) { m_ring.assign((maxFrames + 1) * 2, 0.0f); }
    // Forgets the signal: what was played before is not heard again.
    void clear() { m_filled = 0; }

    // Replaces each frame by the one received `delay` frames earlier (silence if there is none).
    void process(float *interleaved, size_t frames, size_t delay)
    {
        const size_t size = m_ring.size() / 2;
        delay = std::min(delay, size - 1);
        for (size_t i = 0; i < frames; ++i, m_at = (m_at + 1) % size) {
            // Kept even without a delay, so that one can be set while a sound plays.
            m_ring[m_at * 2] = interleaved[i * 2];
            m_ring[m_at * 2 + 1] = interleaved[i * 2 + 1];
            const bool known = delay <= m_filled;
            const size_t from = (m_at + size - delay) % size;
            interleaved[i * 2] = known ? m_ring[from * 2] : 0.0f;
            interleaved[i * 2 + 1] = known ? m_ring[from * 2 + 1] : 0.0f;
            m_filled = std::min(m_filled + 1, size);
        }
    }

private:
    std::vector<float> m_ring;
    size_t m_at = 0;
    size_t m_filled = 0;
};

} // namespace ojp
