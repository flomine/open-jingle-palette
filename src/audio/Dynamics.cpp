// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Dynamics.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

// Coefficient of a one-pole smoother that covers most of the way in `milliseconds`.
double smoothing(double milliseconds, double sampleRate)
{
    const double frames = std::max(1.0, milliseconds / 1000.0 * sampleRate);
    return 1.0 - std::exp(-1.0 / frames);
}

} // namespace

void Compressor::configure(double thresholdDb, double ratio, double attackMs, double releaseMs, double makeupDb,
                           double sampleRate)
{
    m_active = thresholdDb < 0.0;
    m_threshold = thresholdDb;
    m_slope = 1.0 - 1.0 / std::max(1.0, ratio);
    m_attack = smoothing(attackMs, sampleRate);
    m_release = smoothing(releaseMs, sampleRate);
    m_envelopeDecay = 1.0 - smoothing(8.0, sampleRate);
    m_makeup = static_cast<float>(std::pow(10.0, makeupDb / 20.0));
}

void Compressor::reset()
{
    m_envelope = 0.0;
    m_reduction = 0.0;
}

void Compressor::process(float *interleaved, size_t frames)
{
    if (!m_active)
        return;
    for (size_t i = 0; i < frames; ++i) {
        float &l = interleaved[i * 2];
        float &r = interleaved[i * 2 + 1];
        // The level is that of the last peaks, not of each sample, so that a low sound is not
        // compressed differently at every moment of its wave.
        m_envelope = std::max(static_cast<double>(std::max(std::fabs(l), std::fabs(r))), m_envelope * m_envelopeDecay);
        const double levelDb = m_envelope > 1e-9 ? 20.0 * std::log10(m_envelope) : -180.0;
        const double wanted = std::max(0.0, levelDb - m_threshold) * m_slope;
        // More reduction is reached at the attack speed, less at the release speed.
        m_reduction += (wanted - m_reduction) * (wanted > m_reduction ? m_attack : m_release);
        const float gain = static_cast<float>(std::pow(10.0, -m_reduction / 20.0)) * m_makeup;
        l *= gain;
        r *= gain;
    }
}

void Limiter::configure(double ceilingDb, double sampleRate)
{
    m_active = ceilingDb < 0.0;
    m_ceiling = static_cast<float>(std::pow(10.0, std::min(0.0, ceilingDb) / 20.0));
    m_release = static_cast<float>(smoothing(80.0, sampleRate));
}

void Limiter::reset()
{
    m_gain = 1.0f;
}

void Limiter::process(float *interleaved, size_t frames)
{
    if (!m_active)
        return;
    for (size_t i = 0; i < frames; ++i) {
        float &l = interleaved[i * 2];
        float &r = interleaved[i * 2 + 1];
        const float peak = std::max(std::fabs(l), std::fabs(r));
        const float wanted = peak > m_ceiling ? m_ceiling / peak : 1.0f;
        if (wanted < m_gain)
            m_gain = wanted; // at once: no peak gets through
        else
            m_gain += (wanted - m_gain) * m_release;
        l *= m_gain;
        r *= m_gain;
    }
}

} // namespace ojp
