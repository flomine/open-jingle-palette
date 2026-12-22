// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <cstddef>
#include <vector>

namespace ojp {

// Stereo reverberation based on the classic public domain "Freeverb"
// design by Jezar at Dreampoint: eight parallel comb filters followed by
// four series all-pass filters per channel.
class Reverb {
public:
    Reverb() = default;

    // Allocates the delay lines. Not real-time safe: call it before use.
    void prepare(double sampleRate);
    // mix, room and damping are in the 0..1 range. A mix of 0 disables it.
    // Real-time safe.
    void configure(double mix, double room, double damping);
    void reset();
    bool isActive() const { return m_wet > 0.0f; }
    void process(float *interleaved, size_t frames);

private:
    struct Comb {
        std::vector<float> buffer;
        size_t index = 0;
        float store = 0.0f;
        float process(float input, float feedback, float damp1, float damp2)
        {
            const float output = buffer[index];
            store = output * damp2 + store * damp1;
            buffer[index] = input + store * feedback;
            if (++index >= buffer.size())
                index = 0;
            return output;
        }
    };
    struct AllPass {
        std::vector<float> buffer;
        size_t index = 0;
        float process(float input)
        {
            const float buffered = buffer[index];
            const float output = buffered - input;
            buffer[index] = input + buffered * 0.5f;
            if (++index >= buffer.size())
                index = 0;
            return output;
        }
    };

    static constexpr int kCombs = 8;
    static constexpr int kAllPasses = 4;
    Comb m_combs[2][kCombs];
    AllPass m_allPasses[2][kAllPasses];
    double m_allocatedRate = 0.0;
    float m_feedback = 0.84f;
    float m_damp1 = 0.2f;
    float m_damp2 = 0.8f;
    float m_wet = 0.0f;
    float m_dry = 1.0f;
};

} // namespace ojp
