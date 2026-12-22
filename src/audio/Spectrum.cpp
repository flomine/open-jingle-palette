// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Spectrum.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr float kFloorDb = -66.0f; // the level shown as empty
constexpr float kTiltDb = 12.0f;   // lift of the last band over the first
} // namespace

Spectrum::Spectrum(int bands, int sampleRate, double lowHz, double highHz)
    : m_bands(std::max(1, bands))
    , m_window(kSize)
    , m_first(static_cast<size_t>(m_bands))
    , m_last(static_cast<size_t>(m_bands))
    , m_twiddle(kSize / 2)
    , m_buffer(kSize)
{
    for (int i = 0; i < kSize; ++i)
        m_window[static_cast<size_t>(i)] = static_cast<float>(0.5 - 0.5 * std::cos(2.0 * kPi * i / kSize));
    for (int i = 0; i < kSize / 2; ++i)
        m_twiddle[static_cast<size_t>(i)] = std::polar(1.0f, static_cast<float>(-2.0 * kPi * i / kSize));
    const double binHz = static_cast<double>(sampleRate) / kSize;
    const double top = std::min(highHz, sampleRate / 2.0 - binHz);
    const double ratio = std::pow(top / lowHz, 1.0 / m_bands);
    for (int b = 0; b < m_bands; ++b) {
        const double from = lowHz * std::pow(ratio, b);
        const double to = from * ratio;
        int first = static_cast<int>(std::lround(from / binHz));
        int last = static_cast<int>(std::lround(to / binHz)) - 1;
        first = std::clamp(first, 1, kSize / 2 - 1);
        last = std::clamp(std::max(first, last), first, kSize / 2 - 1);
        m_first[static_cast<size_t>(b)] = first;
        m_last[static_cast<size_t>(b)] = last;
    }
}

void Spectrum::analyse(const float *samples, std::vector<float> &levels)
{
    for (int i = 0; i < kSize; ++i)
        m_buffer[static_cast<size_t>(i)] = samples[i] * m_window[static_cast<size_t>(i)];

    // Iterative radix-2 FFT.
    for (unsigned i = 1, j = 0; i < kSize; ++i) {
        unsigned bit = kSize >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap(m_buffer[i], m_buffer[j]);
    }
    for (unsigned length = 2; length <= kSize; length <<= 1) {
        const unsigned step = kSize / length;
        for (unsigned start = 0; start < kSize; start += length) {
            for (unsigned k = 0; k < length / 2; ++k) {
                const std::complex<float> t = m_twiddle[k * step] * m_buffer[start + k + length / 2];
                const std::complex<float> u = m_buffer[start + k];
                m_buffer[start + k] = u + t;
                m_buffer[start + k + length / 2] = u - t;
            }
        }
    }

    levels.assign(static_cast<size_t>(m_bands), 0.0f);
    // A sine of amplitude 1 gives a peak of kSize / 4 with a Hann window.
    const float scale = 4.0f / kSize;
    for (int b = 0; b < m_bands; ++b) {
        float power = 0.0f;
        const int first = m_first[static_cast<size_t>(b)];
        const int last = m_last[static_cast<size_t>(b)];
        for (int bin = first; bin <= last; ++bin)
            power = std::max(power, std::norm(m_buffer[static_cast<size_t>(bin)]));
        const float amplitude = std::sqrt(power) * scale;
        float db = amplitude > 1e-9f ? 20.0f * std::log10(amplitude) : -200.0f;
        db += kTiltDb * static_cast<float>(b) / static_cast<float>(std::max(1, m_bands - 1));
        levels[static_cast<size_t>(b)] = std::clamp((db - kFloorDb) / -kFloorDb, 0.0f, 1.0f);
    }
}

} // namespace ojp
