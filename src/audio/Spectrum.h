// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <complex>
#include <vector>

namespace ojp {

// Splits a short piece of sound into a few bands, for the bar display: a windowed FFT whose bins
// are grouped on a logarithmic scale, as the ear hears them.
class Spectrum {
public:
    static constexpr int kSize = 2048; // samples analysed at a time

    explicit Spectrum(int bands = 24, int sampleRate = 48000, double lowHz = 40.0, double highHz = 16000.0);

    int bands() const { return m_bands; }
    // `samples` holds kSize mono samples. Fills `levels` with one value per band, from 0 (silence)
    // to 1 (full scale), on a decibel scale; the highs are lifted a little, as music has less
    // energy there.
    void analyse(const float *samples, std::vector<float> &levels);

private:
    int m_bands;
    std::vector<float> m_window;
    std::vector<int> m_first; // first bin of each band
    std::vector<int> m_last;  // last bin of each band
    std::vector<std::complex<float>> m_twiddle;
    std::vector<std::complex<float>> m_buffer;
};

} // namespace ojp
