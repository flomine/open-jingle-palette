// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Analyzer.h"

#include "Decoder.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ojp {

namespace {

constexpr int kRate = 48000;
constexpr double kPi = 3.14159265358979323846;

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;
    double process(double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// The two filters of BS.1770 ("K-weighting"): a high shelf that models the head,
// then a high-pass filter.
std::array<Biquad, 2> kWeighting(int sampleRate)
{
    std::array<Biquad, 2> filters;
    {
        const double f0 = 1681.974450955533;
        const double gain = 3.999843853973347;
        const double q = 0.7071752369554196;
        const double k = std::tan(kPi * f0 / sampleRate);
        const double vh = std::pow(10.0, gain / 20.0);
        const double vb = std::pow(vh, 0.4996667741545416);
        const double a0 = 1.0 + k / q + k * k;
        filters[0].b0 = (vh + vb * k / q + k * k) / a0;
        filters[0].b1 = 2.0 * (k * k - vh) / a0;
        filters[0].b2 = (vh - vb * k / q + k * k) / a0;
        filters[0].a1 = 2.0 * (k * k - 1.0) / a0;
        filters[0].a2 = (1.0 - k / q + k * k) / a0;
    }
    {
        const double f0 = 38.13547087602444;
        const double q = 0.5003270373238773;
        const double k = std::tan(kPi * f0 / sampleRate);
        const double a0 = 1.0 + k / q + k * k;
        filters[1].b0 = 1.0;
        filters[1].b1 = -2.0;
        filters[1].b2 = 1.0;
        filters[1].a1 = 2.0 * (k * k - 1.0) / a0;
        filters[1].a2 = (1.0 - k / q + k * k) / a0;
    }
    return filters;
}

// Accumulates the energy of K-weighted audio in sub-blocks of 100 ms; a
// gating block is 400 ms, that is 4 sub-blocks, with 75 % overlap.
class LoudnessMeter {
public:
    explicit LoudnessMeter(int sampleRate)
        : m_subBlockFrames(sampleRate / 10)
        , m_left(kWeighting(sampleRate))
        , m_right(kWeighting(sampleRate))
    {
    }

    void add(float left, float right)
    {
        double l = left;
        double r = right;
        for (Biquad &filter : m_left)
            l = filter.process(l);
        for (Biquad &filter : m_right)
            r = filter.process(r);
        m_energy += l * l + r * r;
        if (++m_frames == m_subBlockFrames)
            closeSubBlock();
    }

    double integratedLoudness()
    {
        // A sound shorter than one sub-block still has a loudness.
        if (m_frames > 0 && m_subBlocks.empty())
            m_subBlocks.push_back(m_energy / static_cast<double>(m_frames));
        // Energy of every 400 ms block (or of the whole sound if it is shorter).
        std::vector<double> blocks;
        if (m_subBlocks.size() < 4) {
            if (!m_subBlocks.empty()) {
                double sum = 0.0;
                for (double e : m_subBlocks)
                    sum += e;
                blocks.push_back(sum / static_cast<double>(m_subBlocks.size()));
            }
        } else {
            for (size_t i = 0; i + 4 <= m_subBlocks.size(); ++i)
                blocks.push_back((m_subBlocks[i] + m_subBlocks[i + 1] + m_subBlocks[i + 2] + m_subBlocks[i + 3]) / 4.0);
        }
        auto toLufs = [](double energy) { return energy > 0.0 ? -0.691 + 10.0 * std::log10(energy) : Analysis::kSilence; };
        auto meanAbove = [&](double threshold, double &mean) {
            double sum = 0.0;
            size_t count = 0;
            for (double e : blocks) {
                if (toLufs(e) > threshold) {
                    sum += e;
                    ++count;
                }
            }
            if (count == 0)
                return false;
            mean = sum / static_cast<double>(count);
            return true;
        };
        double mean = 0.0;
        if (!meanAbove(-70.0, mean)) // absolute gate
            return Analysis::kSilence;
        const double relative = toLufs(mean) - 10.0; // relative gate
        double gated = 0.0;
        if (!meanAbove(std::max(-70.0, relative), gated))
            return toLufs(mean);
        return toLufs(gated);
    }

private:
    void closeSubBlock()
    {
        m_subBlocks.push_back(m_energy / static_cast<double>(m_subBlockFrames));
        m_energy = 0.0;
        m_frames = 0;
    }

    const int m_subBlockFrames;
    std::array<Biquad, 2> m_left;
    std::array<Biquad, 2> m_right;
    double m_energy = 0.0;
    int m_frames = 0;
    std::vector<double> m_subBlocks;
};

} // namespace

double measureLoudness(const std::vector<float> &stereo, int sampleRate)
{
    LoudnessMeter meter(sampleRate);
    for (size_t i = 0; i + 1 < stereo.size(); i += 2)
        meter.add(stereo[i], stereo[i + 1]);
    return meter.integratedLoudness();
}

Analysis analyzeFile(const std::string &path, const std::atomic<bool> *cancel)
{
    Analysis result;
    result.sampleRate = kRate;
    Decoder decoder;
    if (!decoder.open(path, kRate, &result.error))
        return result;
    result.duration = decoder.duration();

    LoudnessMeter meter(kRate);
    std::vector<float> chunk(1024 * Decoder::kChannels);
    const int bucket = result.bucketFrames;
    float low = 0.0f;
    float high = 0.0f;
    int inBucket = 0;
    long total = 0;
    float peak = 0.0f;
    for (;;) {
        if (cancel && cancel->load()) {
            result.error = "cancelled";
            return result;
        }
        const long n = decoder.read(chunk.data(), 1024);
        if (n < 0) {
            result.error = "decoding error";
            return result;
        }
        if (n == 0)
            break;
        for (long i = 0; i < n; ++i) {
            const float l = chunk[static_cast<size_t>(i) * 2];
            const float r = chunk[static_cast<size_t>(i) * 2 + 1];
            meter.add(l, r);
            peak = std::max({peak, std::fabs(l), std::fabs(r)});
            const float mixed = 0.5f * (l + r);
            low = std::min(low, mixed);
            high = std::max(high, mixed);
            if (++inBucket == bucket) {
                result.minimum.push_back(low);
                result.maximum.push_back(high);
                low = high = 0.0f;
                inBucket = 0;
            }
        }
        total += n;
    }
    if (inBucket > 0) {
        result.minimum.push_back(low);
        result.maximum.push_back(high);
    }
    // The decoder's duration is only an estimate for some formats.
    result.duration = static_cast<double>(total) / kRate;
    result.samplePeak = peak;
    result.loudness = meter.integratedLoudness();
    result.ok = total > 0;
    if (!result.ok)
        result.error = "empty file";
    return result;
}

} // namespace ojp
