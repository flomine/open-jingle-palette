// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <cstddef>

namespace ojp {

// Stereo width: 1 leaves the sound as it is, 0 makes it mono (both sides get the middle of the
// two), and above 1 the difference between the sides is exaggerated.
inline void applyStereoWidth(float *interleaved, size_t frames, float width)
{
    if (width == 1.0f)
        return;
    for (size_t i = 0; i < frames; ++i) {
        const float mid = (interleaved[i * 2] + interleaved[i * 2 + 1]) * 0.5f;
        const float side = (interleaved[i * 2] - interleaved[i * 2 + 1]) * 0.5f * width;
        interleaved[i * 2] = mid + side;
        interleaved[i * 2 + 1] = mid - side;
    }
}

} // namespace ojp
