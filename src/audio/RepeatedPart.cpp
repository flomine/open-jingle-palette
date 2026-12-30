// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "RepeatedPart.h"

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {
// The short mix that only avoids a click, in seconds.
constexpr double kFadeSeconds = 0.01;
} // namespace

RepeatedPart::RepeatedPart(Decoder &decoder, int sampleRate)
    : m_decoder(decoder)
    , m_sampleRate(sampleRate)
    , m_chunk(kChunkFrames * Decoder::kChannels)
{
}

void RepeatedPart::clear()
{
    m_setup = Setup();
    m_cursor = 0;
    m_end = -1;
    m_done = 0;
    m_limit = 0;
    m_given = 0.0;
    m_ready.clear();
    m_jumps.clear();
    m_dropped.clear();
    m_droppedPos = 0;
}

void RepeatedPart::begin(const Setup &setup)
{
    m_setup = setup;
    m_cursor = setup.cursor;
    m_end = setup.end;
    m_limit = setup.jumps;
}

long RepeatedPart::shortestFade() const
{
    return std::lround(kFadeSeconds * m_sampleRate);
}

long RepeatedPart::readFrames(std::vector<float> &out, long frames)
{
    out.clear();
    while (static_cast<long>(out.size() / 2) < frames) {
        const long n = m_decoder.read(m_chunk.data(), std::min(kChunkFrames, frames - static_cast<long>(out.size() / 2)));
        if (n <= 0)
            break;
        out.insert(out.end(), m_chunk.begin(), m_chunk.begin() + n * 2);
    }
    return static_cast<long>(out.size() / 2);
}

long RepeatedPart::giveReady(float *data)
{
    const long n = std::min<long>(kChunkFrames, static_cast<long>(m_ready.size() / 2));
    std::copy(m_ready.begin(), m_ready.begin() + n * 2, data);
    m_ready.erase(m_ready.begin(), m_ready.begin() + n * 2);
    return n;
}

long RepeatedPart::read(float *data)
{
    if (!m_ready.empty())
        return giveReady(data);
    if (m_limit >= 0 && m_done >= m_limit) {
        // The repeats are over: the rest of the sound.
        const long left = m_end < 0 ? kChunkFrames : std::min(kChunkFrames, m_end - m_cursor);
        if (left <= 0)
            return 0;
        const long n = m_decoder.read(data, left);
        if (n > 0)
            m_cursor += n;
        return n;
    }

    const long untilJump = m_setup.to - m_setup.fade - m_cursor;
    if (untilJump > 0) {
        const long n = m_decoder.read(data, std::min(kChunkFrames, untilJump));
        if (n > 0) {
            m_cursor += n;
            return n;
        }
    }
    std::vector<float> tail;
    std::vector<float> head;
    const long tailFrames = readFrames(tail, m_setup.fade);
    const long headFrames = m_decoder.seek(static_cast<double>(m_setup.from) / m_sampleRate)
                                ? readFrames(head, m_setup.fade)
                                : 0;
    if (headFrames <= 0) {
        m_limit = m_done; // cannot go back: play the end of the part and stop
        m_end = 0;
        m_ready = std::move(tail);
        return tailFrames > 0 ? giveReady(data) : 0;
    }
    // A long mix keeps the power, a short one (which only avoids a click) the level.
    const bool equalPower = headFrames > std::lround(2.0 * kFadeSeconds * m_sampleRate);
    for (long i = 0; i < std::min(tailFrames, headFrames); ++i) {
        const double t = (static_cast<double>(i) + 0.5) / static_cast<double>(headFrames);
        const auto up = static_cast<float>(equalPower ? std::sin(t * 1.5707963267948966) : t);
        const auto down = static_cast<float>(equalPower ? std::cos(t * 1.5707963267948966) : 1.0 - t);
        for (int c = 0; c < 2; ++c)
            head[i * 2 + c] = tail[i * 2 + c] * down + head[i * 2 + c] * up;
    }
    m_cursor = m_setup.from + headFrames;
    ++m_done;
    m_jumps.push_back({static_cast<size_t>(std::llround(m_given)), m_done});
    m_ready = std::move(head);
    return giveReady(data);
}

void RepeatedPart::forgetBefore(size_t frame)
{
    while (!m_jumps.empty() && m_jumps.front().frame + static_cast<size_t>(m_sampleRate) < frame)
        m_jumps.pop_front();
}

long long RepeatedPart::nextJump(size_t frame) const
{
    const auto next = std::find_if(m_jumps.begin(), m_jumps.end(), [&](const Jump &jump) { return jump.frame >= frame; });
    return next == m_jumps.end() ? -1 : static_cast<long long>(next->frame);
}

void RepeatedPart::resumeBefore(const RingBuffer &ring)
{
    const size_t from = ring.written();
    m_dropped.resize(static_cast<size_t>(shortestFade()) * 2);
    m_droppedPos = 0;
    ring.peek(from, m_dropped.data(), m_dropped.size());
    while (m_jumps.size() > 1 && m_jumps.back().frame > from / 2)
        m_jumps.pop_back();
    m_done = m_limit = m_jumps.back().number - 1;
    m_jumps.pop_back();
    m_ready.clear();
    m_given = static_cast<double>(from / 2);
    m_cursor = m_setup.to - m_setup.fade;
    m_decoder.seek(static_cast<double>(m_cursor) / m_sampleRate);
}

void RepeatedPart::mixDropped(float *data, long frames)
{
    const size_t total = m_dropped.size() / 2;
    for (long i = 0; i < frames && m_droppedPos < total; ++i, ++m_droppedPos) {
        const float up = (static_cast<float>(m_droppedPos) + 0.5f) / static_cast<float>(total);
        for (int c = 0; c < 2; ++c)
            data[i * 2 + c] = m_dropped[m_droppedPos * 2 + c] * (1.0f - up) + data[i * 2 + c] * up;
    }
}

} // namespace ojp
