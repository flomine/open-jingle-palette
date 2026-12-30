// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "RingBuffer.h"
#include "SegmentReader.h"

#include <cstddef>
#include <deque>
#include <vector>

namespace ojp {

// A part of a sound that is played several times before the rest: reads it from a decoder,
// with the end of the part mixed into its beginning, and remembers where each jump back falls
// in the output, so that the repeats can be ended after they were read but before they are
// heard. Positions in the file are frames counted from its beginning, positions in the output
// are frames counted from the start of the playback.
class RepeatedPart {
public:
    RepeatedPart(Decoder &decoder, int sampleRate);

    struct Setup {
        long from = 0;
        long to = 0;
        long fade = 0;   // how much of the end is mixed into the beginning
        long cursor = 0; // the next frame to read
        long end = -1;   // where the sound ends, -1 = the end of the file
        int jumps = 0;   // how many are wanted, -1 = no end
    };
    // Forgets everything: there is no part until begin().
    void clear();
    void begin(const Setup &setup);
    // How many jumps back there will be, -1 = no end.
    int jumps() const { return m_limit; }
    // Without a longer seamless fade, a jump is mixed over this long.
    long shortestFade() const;

    // Like SegmentReader::read(), with the repeats.
    long read(float *data);
    // Counts what was given out, as it comes out (speed changes included).
    void advance(double frames) { m_given += frames; }

    // --- Ending the repeats ---
    // Forgets the jumps heard more than a second ago.
    void forgetBefore(size_t frame);
    // The output frame of the first jump from this one on, or -1 when none was read yet.
    long long nextJump(size_t frame) const;
    // No jump after those already read.
    void stopRepeating() { m_limit = m_done; }
    // The buffer was cut just before a jump: goes on with the end of the part instead. What had
    // been read there is faded out under it (see mixDropped).
    void resumeBefore(const RingBuffer &ring);
    // Mixes what was dropped into what is about to be written.
    void mixDropped(float *data, long frames);

private:
    struct Jump {
        size_t frame = 0; // in the output
        int number = 0;   // 1 for the first one
    };
    long readFrames(std::vector<float> &out, long frames);
    long giveReady(float *data);

    Decoder &m_decoder;
    const int m_sampleRate;
    std::vector<float> m_chunk;
    Setup m_setup;
    long m_cursor = 0;
    long m_end = -1;
    int m_done = 0;  // jumps made
    int m_limit = 0; // jumps wanted, -1 = no end
    double m_given = 0.0;
    std::vector<float> m_ready; // mixed frames, to be given first
    std::deque<Jump> m_jumps;
    std::vector<float> m_dropped;
    size_t m_droppedPos = 0;
};

} // namespace ojp
