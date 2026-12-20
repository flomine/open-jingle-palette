// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "EffectPresets.h"

namespace ojp {

Effects withPreset(const Effects &base, EffectPreset preset)
{
    // Start from the base, with the sound-shaping effects cleared.
    Effects fx = base;
    const Effects clear;
    fx.eq = clear.eq;
    fx.highPass = clear.highPass;
    fx.lowPass = clear.lowPass;
    fx.compThreshold = clear.compThreshold;
    fx.compRatio = clear.compRatio;
    fx.compAttack = clear.compAttack;
    fx.compRelease = clear.compRelease;
    fx.compMakeup = clear.compMakeup;
    fx.limitCeiling = clear.limitCeiling;
    fx.distortion = clear.distortion;
    fx.crushBits = clear.crushBits;
    fx.crushRate = clear.crushRate;
    fx.reverbMix = clear.reverbMix;
    fx.reverbRoom = clear.reverbRoom;
    fx.reverbDamping = clear.reverbDamping;
    fx.echoMix = clear.echoMix;
    fx.echoTime = clear.echoTime;
    fx.echoRepeats = clear.echoRepeats;

    switch (preset) {
    case EffectPreset::Telephone:
        // The narrow band of a telephone line, a little squashed and rough.
        fx.highPass = 300.0;
        fx.lowPass = 3400.0;
        fx.compThreshold = -24.0;
        fx.compRatio = 4.0;
        fx.compMakeup = 6.0;
        fx.distortion = 10.0;
        break;
    case EffectPreset::BehindADoor:
        // Highs gone, a little room around the voice.
        fx.lowPass = 700.0;
        fx.reverbMix = 12.0;
        fx.reverbRoom = 25.0;
        fx.reverbDamping = 80.0;
        break;
    case EffectPreset::Megaphone:
        fx.highPass = 500.0;
        fx.lowPass = 4500.0;
        fx.compThreshold = -20.0;
        fx.compRatio = 8.0;
        fx.compMakeup = 8.0;
        fx.distortion = 35.0;
        fx.limitCeiling = -2.0;
        break;
    case EffectPreset::Cathedral:
        fx.highPass = 80.0;
        fx.reverbMix = 55.0;
        fx.reverbRoom = 95.0;
        fx.reverbDamping = 30.0;
        fx.echoMix = 12.0;
        fx.echoTime = 420.0;
        fx.echoRepeats = 40.0;
        break;
    case EffectPreset::SmallRoom:
        fx.reverbMix = 20.0;
        fx.reverbRoom = 20.0;
        fx.reverbDamping = 60.0;
        break;
    }
    return fx;
}

} // namespace ojp
