// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Reverb.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

// Delay lengths of the original design, in samples at 44.1 kHz.
constexpr int kCombTuning[] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
constexpr int kAllPassTuning[] = {556, 441, 341, 225};
constexpr int kStereoSpread = 23;
constexpr float kFixedGain = 0.015f;

} // namespace

void Reverb::prepare(double sampleRate)
{
    if (sampleRate == m_allocatedRate)
        return;
    const double scale = sampleRate / 44100.0;
    for (int channel = 0; channel < 2; ++channel) {
        const int spread = channel * kStereoSpread;
        for (int i = 0; i < kCombs; ++i)
            m_combs[channel][i].buffer.assign(static_cast<size_t>((kCombTuning[i] + spread) * scale), 0.0f);
        for (int i = 0; i < kAllPasses; ++i)
            m_allPasses[channel][i].buffer.assign(static_cast<size_t>((kAllPassTuning[i] + spread) * scale), 0.0f);
    }
    m_allocatedRate = sampleRate;
    reset();
}

void Reverb::configure(double mix, double room, double damping)
{
    mix = std::clamp(mix, 0.0, 1.0);
    m_wet = static_cast<float>(mix);
    // Equal-power-ish crossfade keeps the loudness steady.
    m_dry = static_cast<float>(std::cos(mix * 1.5707963267948966 * 0.5));
    m_feedback = static_cast<float>(0.7 + 0.28 * std::clamp(room, 0.0, 1.0));
    m_damp1 = static_cast<float>(0.4 * std::clamp(damping, 0.0, 1.0));
    m_damp2 = 1.0f - m_damp1;
}

void Reverb::reset()
{
    for (auto &channel : m_combs) {
        for (Comb &comb : channel) {
            std::fill(comb.buffer.begin(), comb.buffer.end(), 0.0f);
            comb.index = 0;
            comb.store = 0.0f;
        }
    }
    for (auto &channel : m_allPasses) {
        for (AllPass &allPass : channel) {
            std::fill(allPass.buffer.begin(), allPass.buffer.end(), 0.0f);
            allPass.index = 0;
        }
    }
}

void Reverb::process(float *interleaved, size_t frames)
{
    if (m_wet <= 0.0f || m_allocatedRate <= 0.0)
        return;
    for (size_t i = 0; i < frames; ++i) {
        float &left = interleaved[i * 2];
        float &right = interleaved[i * 2 + 1];
        const float input = (left + right) * kFixedGain;
        float outL = 0.0f;
        float outR = 0.0f;
        for (int c = 0; c < kCombs; ++c) {
            outL += m_combs[0][c].process(input, m_feedback, m_damp1, m_damp2);
            outR += m_combs[1][c].process(input, m_feedback, m_damp1, m_damp2);
        }
        for (int a = 0; a < kAllPasses; ++a) {
            outL = m_allPasses[0][a].process(outL);
            outR = m_allPasses[1][a].process(outR);
        }
        // The wet signal is scaled so that a 100 % mix has a usable level.
        left = left * m_dry + outL * m_wet * 3.0f;
        right = right * m_dry + outR * m_wet * 3.0f;
    }
}

} // namespace ojp
