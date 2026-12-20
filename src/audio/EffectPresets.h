// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Effects.h"

namespace ojp {

// Ready-made settings for the effects that shape the sound: equalizer, filters, compressor,
// limiter, distortion, bit crusher, reverb and echo. Volume, pan, width, fades, speed, random
// variation, reverse and the seamless loop are left as they are.
enum class EffectPreset {
    Telephone,
    BehindADoor,
    Megaphone,
    Cathedral,
    SmallRoom,
};

constexpr int kEffectPresetCount = 5;

Effects withPreset(const Effects &base, EffectPreset preset);

} // namespace ojp
