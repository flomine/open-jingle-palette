// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace ojp {

// How a fade in or fade out follows the position in the fade.
enum class FadeCurve {
    Linear,
    Logarithmic, // quick at first, then slow: follows the way the ear hears
    SCurve,      // slow at both ends, quick in the middle
};

// Gain, from 0 (silence) to 1, `x` of the way through a fade in (x from 0 to 1).
// A fade out uses the same function with the position counted backwards.
inline float fadeGain(FadeCurve curve, float x)
{
    x = std::clamp(x, 0.0f, 1.0f);
    switch (curve) {
    case FadeCurve::Logarithmic:
        return std::log10(1.0f + 9.0f * x);
    case FadeCurve::SCurve:
        return x * x * (3.0f - 2.0f * x);
    case FadeCurve::Linear:
        break;
    }
    return x;
}

// Sound processing settings of one jingle.
struct Effects {
    static constexpr int kBands = 7;
    // Centre frequencies of the graphic equalizer, in hertz.
    static constexpr std::array<double, kBands> kBandFrequencies{63.0, 160.0, 400.0, 1000.0, 2500.0, 6300.0, 16000.0};
    static constexpr double kMaxBandGain = 12.0;

    std::array<double, kBands> eq{}; // gain of each band, in dB

    // Filters: the sounds below the high-pass frequency, or above the low-pass frequency, are
    // cut, in hertz. 0 turns a filter off.
    static constexpr double kMinHighPassHz = 20.0;
    static constexpr double kMaxHighPassHz = 2000.0;
    static constexpr double kMinLowPassHz = 500.0;
    static constexpr double kMaxLowPassHz = 20000.0;
    double highPass = 0.0;
    double lowPass = 0.0;

    // Compressor: it works above the threshold in dB (0 turns it off); the ratio, the attack and
    // release times in milliseconds and the make-up gain in dB. Limiter: the ceiling in dB
    // that nothing goes above (0 turns it off).
    static constexpr double kMinThresholdDb = -60.0;
    static constexpr double kMinRatio = 1.5;
    static constexpr double kMaxRatio = 20.0;
    static constexpr double kMinAttackMs = 1.0;
    static constexpr double kMaxAttackMs = 100.0;
    static constexpr double kMinReleaseMs = 20.0;
    static constexpr double kMaxReleaseMs = 1000.0;
    static constexpr double kMaxMakeupDb = 24.0;
    static constexpr double kMinCeilingDb = -24.0;
    static constexpr double kMaxCeilingDb = -0.5;
    double compThreshold = 0.0;
    double compRatio = 4.0;
    double compAttack = 10.0;
    double compRelease = 150.0;
    double compMakeup = 0.0;
    double limitCeiling = 0.0;

    // Distortion: the drive in percent (0 turns it off). Bit crusher: the bits kept for each
    // sample (16 leaves them as they are) and the sample rate in hertz (the highest leaves it).
    static constexpr double kMinCrushBits = 3.0;
    static constexpr double kFullBits = 16.0;
    static constexpr double kMinCrushRate = 1000.0;
    static constexpr double kFullRate = 24000.0;
    double distortion = 0.0;
    double crushBits = kFullBits;
    double crushRate = kFullRate;

    // Reverberation, in percent. A mix of 0 turns it off.
    double reverbMix = 0.0;
    double reverbRoom = 50.0;
    double reverbDamping = 50.0;

    // Echo: the amount in percent (0 turns it off), the time between two echoes in
    // milliseconds, and the repeats, the share of each echo that comes back in percent.
    static constexpr double kMinEchoMs = 20.0;
    static constexpr double kMaxEchoMs = 1500.0;
    static constexpr double kMaxEchoRepeats = 90.0;
    double echoMix = 0.0;
    double echoTime = 350.0;
    double echoRepeats = 35.0;

    // Speed changes. Tempo keeps the pitch, pitch keeps the tempo, rate
    // changes both like a turntable. Tempo and rate are in percent.
    static constexpr double kMinSpeedPercent = -50.0;
    static constexpr double kMaxSpeedPercent = 100.0;
    static constexpr double kMaxPitchSemitones = 12.0;
    double tempo = 0.0;
    double pitch = 0.0; // semitones
    double rate = 0.0;

    // Pan, from -100 (left) to 100 (right); 0 is the centre and leaves the sound as it is.
    double pan = 0.0;

    // Reverse playback, from the end to the start. The sound is kept in memory while it plays,
    // so only a sound up to this length can be reversed; the change is heard at the next play.
    static constexpr double kMaxReverseSeconds = 180.0;
    bool reverse = false;

    // Seamless loop, in seconds: in a looped sound the end fades into the start over this time,
    // so the join cannot be heard. The loop is shorter by the same time. 0 turns it off.
    static constexpr double kMaxLoopFade = 5.0;
    double loopFade = 0.0;

    // Random variation: at each play the pitch (in semitones) and the volume (in dB) are moved by
    // a random amount of up to plus or minus these values, for repeated sounds such as footsteps.
    static constexpr double kMaxVaryPitch = 3.0;
    static constexpr double kMaxVaryVolume = 6.0;
    double varyPitch = 0.0;
    double varyVolume = 0.0;

    // Stereo width, in percent: 100 leaves the sound as it is, 0 makes it mono (to check how a
    // mix sounds on a mono receiver) and more widens it.
    static constexpr double kNormalWidth = 100.0;
    static constexpr double kMaxWidth = 200.0;
    double width = kNormalWidth;

    // Fades, in seconds: the sound rises from silence at its start and falls to
    // silence before its end. Looped sounds only fade in the first time.
    static constexpr double kMaxFadeSeconds = 30.0;
    double fadeIn = 0.0;
    double fadeOut = 0.0;
    FadeCurve fadeCurve = FadeCurve::Linear;

    // Playback speed relative to the original (1 = unchanged).
    double speed() const { return (1.0 + tempo / 100.0) * (1.0 + rate / 100.0); }

    bool hasEq() const
    {
        for (double gain : eq) {
            if (gain != 0.0)
                return true;
        }
        return false;
    }
    bool hasFilters() const { return highPass > 0.0 || lowPass > 0.0; }
    bool hasDistortion() const { return distortion > 0.0; }
    bool hasBitCrusher() const { return crushBits < kFullBits || crushRate < kFullRate; }
    bool hasCompressor() const { return compThreshold < 0.0; }
    bool hasLimiter() const { return limitCeiling < 0.0; }
    bool hasReverb() const { return reverbMix > 0.0; }
    bool hasEcho() const { return echoMix > 0.0; }
    bool hasSpeedChange() const { return tempo != 0.0 || pitch != 0.0 || rate != 0.0; }
    bool hasPan() const { return pan != 0.0; }
    bool hasReverse() const { return reverse; }
    bool hasLoopFade() const { return loopFade > 0.0; }
    bool hasVariation() const { return varyPitch > 0.0 || varyVolume > 0.0; }
    bool hasWidth() const { return width != kNormalWidth; }
    bool hasFades() const { return fadeIn > 0.0 || fadeOut > 0.0; }
    bool isNeutral() const { return !hasEq() && !hasFilters() && !hasDistortion() && !hasBitCrusher() && !hasCompressor() && !hasLimiter() && !hasReverb()
               && !hasEcho() && !hasSpeedChange() && !hasPan() && !hasWidth() && !hasVariation() && !hasLoopFade() && !hasReverse() && !hasFades(); }
    bool operator==(const Effects &other) const
    {
        return eq == other.eq && highPass == other.highPass && lowPass == other.lowPass && reverbMix == other.reverbMix && reverbRoom == other.reverbRoom
               && reverbDamping == other.reverbDamping && echoMix == other.echoMix && echoTime == other.echoTime
               && echoRepeats == other.echoRepeats && distortion == other.distortion && crushBits == other.crushBits && crushRate == other.crushRate
               && compThreshold == other.compThreshold
               && compRatio == other.compRatio && compAttack == other.compAttack
               && compRelease == other.compRelease && compMakeup == other.compMakeup
               && limitCeiling == other.limitCeiling && tempo == other.tempo && pitch == other.pitch
               && rate == other.rate && pan == other.pan && width == other.width && loopFade == other.loopFade && reverse == other.reverse && varyPitch == other.varyPitch && varyVolume == other.varyVolume && fadeIn == other.fadeIn && fadeOut == other.fadeOut
               && fadeCurve == other.fadeCurve;
    }
    bool operator!=(const Effects &other) const { return !(*this == other); }
};

} // namespace ojp
