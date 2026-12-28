// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <vector>

namespace ojp {

// Lock-free single-producer / single-consumer ring buffer of floats.
// The producer only calls write()/writeAvailable(), the consumer only calls
// read()/readAvailable(). reset() must only be called while neither side is
// accessing the buffer.
class RingBuffer {
public:
    explicit RingBuffer(size_t capacity = 0) { setCapacity(capacity); }

    void setCapacity(size_t capacity)
    {
        m_data.assign(capacity, 0.0f);
        reset();
    }

    size_t capacity() const { return m_data.size(); }

    void reset()
    {
        m_read.store(0, std::memory_order_relaxed);
        m_write.store(0, std::memory_order_release);
    }

    size_t readAvailable() const
    {
        return m_write.load(std::memory_order_acquire) - m_read.load(std::memory_order_relaxed);
    }

    size_t writeAvailable() const
    {
        return m_data.size() - (m_write.load(std::memory_order_relaxed) - m_read.load(std::memory_order_acquire));
    }

    size_t write(const float *src, size_t count)
    {
        count = std::min(count, writeAvailable());
        const size_t w = m_write.load(std::memory_order_relaxed);
        copyIn(w, src, count);
        m_write.store(w + count, std::memory_order_release);
        return count;
    }

    size_t read(float *dst, size_t count)
    {
        count = std::min(count, readAvailable());
        const size_t r = m_read.load(std::memory_order_relaxed);
        copyOut(r, dst, count);
        m_read.store(r + count, std::memory_order_release);
        return count;
    }

    // Forgets what was written from this position on (counted from the last reset). Called by the
    // consumer, while the producer waits: see Voice::devamp().
    void truncate(size_t position) { m_write.store(position, std::memory_order_release); }

    // Copies what was last stored at a position, even after truncate(). Called by the producer.
    void peek(size_t position, float *dst, size_t count) const { copyOut(position, dst, count); }

    // Samples written and read since the last reset.
    size_t written() const { return m_write.load(std::memory_order_acquire); }
    size_t taken() const { return m_read.load(std::memory_order_acquire); }

private:
    void copyIn(size_t position, const float *src, size_t count)
    {
        const size_t cap = m_data.size();
        const size_t start = position % cap;
        const size_t first = std::min(count, cap - start);
        std::memcpy(m_data.data() + start, src, first * sizeof(float));
        std::memcpy(m_data.data(), src + first, (count - first) * sizeof(float));
    }

    void copyOut(size_t position, float *dst, size_t count) const
    {
        const size_t cap = m_data.size();
        const size_t start = position % cap;
        const size_t first = std::min(count, cap - start);
        std::memcpy(dst, m_data.data() + start, first * sizeof(float));
        std::memcpy(dst + first, m_data.data(), (count - first) * sizeof(float));
    }

    std::vector<float> m_data;
    // Monotonic counters; their difference is the fill level.
    std::atomic<size_t> m_read{0};
    std::atomic<size_t> m_write{0};
};

} // namespace ojp
