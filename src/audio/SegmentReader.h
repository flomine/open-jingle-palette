// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Decoder.h"

#include <atomic>
#include <vector>

namespace ojp {

// The most frames handled at once, by the decoding thread and by the audio thread.
inline constexpr long kChunkFrames = 1024;

// Reads the part of a sound that is played, from a decoder: up to the end position, forwards
// or turned round, once or in a loop whose end is mixed into its beginning.
// The decoder is moved to the right place by the caller. Every read gives at most kChunkFrames.
class SegmentReader {
public:
    SegmentReader(Decoder &decoder, int sampleRate);

    // A new playback. `loopSeconds` is where loops go back to, `loopFrames` the length of one
    // loop and `firstFrames` the length of the first playback; -1 for both: up to the end of
    // the file.
    void reset(double loopSeconds, long loopFrames, long firstFrames);
    // Reads `frames` frames from `seconds` on and turns them round, to be played backwards,
    // from `skip` frames after the first one. False when nothing could be read.
    bool loadReversed(double seconds, long frames, long skip, const std::atomic<bool> &quit);
    bool isReversed() const { return m_reversed; }

    // Like Decoder::read(), but the end is reported once the end position is reached.
    long read(float *data);
    // Back to the beginning of the loop; false when the sound cannot go back.
    bool rewind();
    // The same in a loop, with a seamless fade of `fadeFrames` (0: none; a fade that is turned
    // off lets out what is held back).
    long readLooped(float *data, long fadeFrames);
    // The longest fade a loop can have: two thirds of the sound are kept as they are.
    long longestFade(double duration) const;

private:
    Decoder &m_decoder;
    const int m_sampleRate;
    std::vector<float> m_chunk;
    double m_loopSeconds = 0.0;
    long m_loopFrames = -1;
    long m_framesLeft = -1; // before the end position, -1 = no end position
    bool m_reversed = false;
    std::vector<float> m_reversedSound; // the whole segment, last frame first
    size_t m_reversedPos = 0;           // frames already given
    // Seamless loop: the sound goes out delayed by the fade. At the end of the sound the
    // delayed part is the tail, which is mixed with the beginning of the next loop.
    std::vector<float> m_hold;
};

} // namespace ojp
