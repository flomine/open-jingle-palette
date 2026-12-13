// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <array>

namespace ojp {

// Sound processing settings of one jingle.
struct Effects {
    static constexpr int kBands = 7;
    // Centre frequencies of the graphic equalizer, in hertz.
    static constexpr std::array<double, kBands> kBandFrequencies{63.0, 160.0, 400.0, 1000.0, 2500.0, 6300.0, 16000.0};
    static constexpr double kMaxBandGain = 12.0;

    std::array<double, kBands> eq{}; // gain of each band, in dB

    // Reverberation, in percent. A mix of 0 turns it off.
    double reverbMix = 0.0;
    double reverbRoom = 50.0;
    double reverbDamping = 50.0;

    // Speed changes. Tempo keeps the pitch, pitch keeps the tempo, rate
    // changes both like a turntable. Tempo and rate are in percent.
    static constexpr double kMinSpeedPercent = -50.0;
    static constexpr double kMaxSpeedPercent = 100.0;
    static constexpr double kMaxPitchSemitones = 12.0;
    double tempo = 0.0;
    double pitch = 0.0; // semitones
    double rate = 0.0;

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
    bool hasReverb() const { return reverbMix > 0.0; }
    bool hasSpeedChange() const { return tempo != 0.0 || pitch != 0.0 || rate != 0.0; }
    bool isNeutral() const { return !hasEq() && !hasReverb() && !hasSpeedChange(); }
    bool operator==(const Effects &other) const
    {
        return eq == other.eq && reverbMix == other.reverbMix && reverbRoom == other.reverbRoom
               && reverbDamping == other.reverbDamping && tempo == other.tempo && pitch == other.pitch
               && rate == other.rate;
    }
    bool operator!=(const Effects &other) const { return !(*this == other); }
};

} // namespace ojp
