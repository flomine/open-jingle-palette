// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "SegmentReader.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ojp {

SegmentReader::SegmentReader(Decoder &decoder, int sampleRate)
    : m_decoder(decoder)
    , m_sampleRate(sampleRate)
    , m_chunk(kChunkFrames * Decoder::kChannels)
{
}

void SegmentReader::reset(double loopSeconds, long loopFrames, long firstFrames)
{
    m_loopSeconds = loopSeconds;
    m_loopFrames = loopFrames;
    m_framesLeft = firstFrames;
    m_reversed = false;
    m_reversedSound.clear();
    m_reversedSound.shrink_to_fit();
    m_reversedPos = 0;
    m_hold.clear();
}

bool SegmentReader::loadReversed(double seconds, long frames, long skip, const std::atomic<bool> &quit)
{
    if (!m_decoder.seek(seconds))
        return false;
    m_reversedSound.reserve(static_cast<size_t>(frames) * 2);
    long left = frames;
    while (left > 0 && !quit.load()) {
        const long n = m_decoder.read(m_chunk.data(), std::min(left, kChunkFrames));
        if (n <= 0)
            break;
        m_reversedSound.insert(m_reversedSound.end(), m_chunk.begin(), m_chunk.begin() + n * 2);
        left -= n;
    }
    const size_t read = m_reversedSound.size() / 2;
    for (size_t i = 0; i < read / 2; ++i) {
        std::swap(m_reversedSound[i * 2], m_reversedSound[(read - 1 - i) * 2]);
        std::swap(m_reversedSound[i * 2 + 1], m_reversedSound[(read - 1 - i) * 2 + 1]);
    }
    m_reversed = read > 0;
    m_reversedPos = m_reversed ? std::min(read - 1, static_cast<size_t>(skip)) : 0;
    return m_reversed;
}

long SegmentReader::read(float *data)
{
    if (m_reversed) {
        const size_t total = m_reversedSound.size() / 2;
        const size_t n = std::min<size_t>(kChunkFrames, total - std::min(total, m_reversedPos));
        std::copy(m_reversedSound.begin() + m_reversedPos * 2, m_reversedSound.begin() + (m_reversedPos + n) * 2, data);
        m_reversedPos += n;
        return static_cast<long>(n);
    }
    if (m_framesLeft == 0)
        return 0;
    const long want = m_framesLeft < 0 ? kChunkFrames : std::min(m_framesLeft, kChunkFrames);
    const long n = m_decoder.read(data, want);
    if (n > 0 && m_framesLeft > 0)
        m_framesLeft -= n;
    return n;
}

bool SegmentReader::rewind()
{
    if (m_reversed) {
        m_reversedPos = 0;
        return true;
    }
    if (!m_decoder.seek(m_loopSeconds))
        return false;
    m_framesLeft = m_loopFrames;
    return true;
}

long SegmentReader::longestFade(double duration) const
{
    const long sound = m_loopFrames > 0 ? m_loopFrames : std::lround((duration - m_loopSeconds) * m_sampleRate);
    return sound / 3;
}

long SegmentReader::readLooped(float *data, long fadeFrames)
{
    if (fadeFrames <= 0 && m_hold.empty())
        return read(data);
    auto give = [&](long frames) {
        frames = std::min<long>(frames, std::min<long>(kChunkFrames, static_cast<long>(m_hold.size() / 2)));
        std::copy(m_hold.begin(), m_hold.begin() + frames * 2, data);
        m_hold.erase(m_hold.begin(), m_hold.begin() + frames * 2);
        return frames;
    };
    if (fadeFrames <= 0)
        return give(kChunkFrames); // the loop was turned off: let the rest go out
    for (;;) {
        const long n = read(data);
        if (n > 0) {
            m_hold.insert(m_hold.end(), data, data + n * 2);
            const long out = static_cast<long>(m_hold.size() / 2) - fadeFrames;
            if (out > 0)
                return give(out);
            continue;
        }
        const long tail = static_cast<long>(m_hold.size() / 2);
        if (tail <= 0)
            return 0;
        if (!rewind())
            return give(kChunkFrames); // cannot loop: play the tail and end
        std::vector<float> head(static_cast<size_t>(tail) * 2);
        long got = 0;
        while (got < tail) {
            const long m = read(m_chunk.data());
            if (m <= 0)
                break;
            const long use = std::min(m, tail - got);
            std::copy(m_chunk.begin(), m_chunk.begin() + use * 2, head.begin() + got * 2);
            got += use;
        }
        if (got <= 0) {
            m_hold.clear();
            return 0;
        }
        // Equal-power mix of the tail (going down) with the head (coming up).
        std::vector<float> mixed(static_cast<size_t>(got) * 2);
        const long tailStart = tail - got;
        for (long i = 0; i < got; ++i) {
            const double t = (static_cast<double>(i) + 0.5) / static_cast<double>(got);
            const float down = static_cast<float>(std::cos(t * 1.5707963267948966));
            const float up = static_cast<float>(std::sin(t * 1.5707963267948966));
            for (int c = 0; c < 2; ++c)
                mixed[i * 2 + c] = m_hold[(tailStart + i) * 2 + c] * down + head[i * 2 + c] * up;
        }
        m_hold = std::move(mixed);
    }
}

} // namespace ojp
