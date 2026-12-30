// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Decoder.h"
#include "Effects.h"

#include <SoundTouch.h>

#include <algorithm>
#include <type_traits>
#include <vector>

namespace ojp {

// Changes the tempo, pitch and rate of a sound with SoundTouch, fed with float samples
// whatever its compiled sample type.
class TimeStretcher {
public:
    explicit TimeStretcher(int sampleRate)
    {
        m_stretch.setChannels(Decoder::kChannels);
        m_stretch.setSampleRate(static_cast<unsigned>(sampleRate));
    }

    void configure(const Effects &effects)
    {
        m_stretch.setTempoChange(effects.tempo);
        m_stretch.setPitchSemiTones(effects.pitch);
        m_stretch.setRateChange(effects.rate);
        m_active = effects.hasSpeedChange();
    }
    bool isActive() const { return m_active; }
    void clear() { m_stretch.clear(); }
    void flush() { m_stretch.flush(); }
    unsigned available() const { return m_stretch.numSamples(); }

    void put(const float *data, long frames)
    {
        if constexpr (std::is_same_v<soundtouch::SAMPLETYPE, float>) {
            m_stretch.putSamples(data, static_cast<unsigned>(frames));
        } else {
            m_convert.resize(static_cast<size_t>(frames) * Decoder::kChannels);
            for (size_t i = 0; i < m_convert.size(); ++i)
                m_convert[i] = static_cast<soundtouch::SAMPLETYPE>(std::clamp(data[i], -1.0f, 1.0f) * 32767.0f);
            m_stretch.putSamples(m_convert.data(), static_cast<unsigned>(frames));
        }
    }

    long receive(float *data, long maxFrames)
    {
        if constexpr (std::is_same_v<soundtouch::SAMPLETYPE, float>) {
            return m_stretch.receiveSamples(data, static_cast<unsigned>(maxFrames));
        } else {
            m_convert.resize(static_cast<size_t>(maxFrames) * Decoder::kChannels);
            const long got = m_stretch.receiveSamples(m_convert.data(), static_cast<unsigned>(maxFrames));
            for (long i = 0; i < got * Decoder::kChannels; ++i)
                data[i] = static_cast<float>(m_convert[static_cast<size_t>(i)]) / 32768.0f;
            return got;
        }
    }

private:
    soundtouch::SoundTouch m_stretch;
    std::vector<soundtouch::SAMPLETYPE> m_convert;
    bool m_active = false;
};

} // namespace ojp
