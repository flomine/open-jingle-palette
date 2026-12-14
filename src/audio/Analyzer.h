// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <atomic>
#include <string>
#include <vector>

namespace ojp {

// What a pass over a whole sound file tells: its waveform, for display, and
// its integrated loudness (ITU-R BS.1770 / EBU R128).
struct Analysis {
    bool ok = false;
    std::string error;
    double duration = 0.0;
    // Waveform: the lowest and highest sample of each bucket of `bucketFrames`
    // frames (the two channels mixed), from -1 to 1.
    int bucketFrames = 256;
    int sampleRate = 48000;
    std::vector<float> minimum;
    std::vector<float> maximum;
    // Integrated loudness in LUFS; kSilence if the file is silent.
    double loudness = 0.0;
    float samplePeak = 0.0f; // highest absolute sample, 0..1

    static constexpr double kSilence = -200.0;
    double bucketSeconds() const { return static_cast<double>(bucketFrames) / sampleRate; }
};

// Reads a local file completely. `cancel` may be set from another thread to
// stop early; the result is then not ok. Takes a few hundred times less time
// than the sound lasts.
Analysis analyzeFile(const std::string &path, const std::atomic<bool> *cancel = nullptr);

// Measures loudness without a file: interleaved stereo float samples.
// Exposed for tests.
double measureLoudness(const std::vector<float> &stereo, int sampleRate);

} // namespace ojp
