// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace ojp {

// Decoded sounds kept in memory (stereo float samples), so that playing them
// touches neither the disk nor the decoder. The decoder looks here first.
class PcmCache {
public:
    using Samples = std::shared_ptr<const std::vector<float>>;

    static PcmCache &instance();

    // The samples of a local file at this sample rate, if cached and the file has
    // not changed since.
    Samples find(const std::string &path, int sampleRate);
    // Decodes a whole file into the cache. Returns false if it cannot be read, is
    // too large, or does not fit in the memory budget; `reason` says which.
    bool load(const std::string &path, int sampleRate, std::string *reason = nullptr,
              const std::atomic<bool> *cancel = nullptr);
    bool contains(const std::string &path, int sampleRate);
    void clear();

    // Total size of the cached sounds, and the most the cache may hold.
    size_t bytes() const;
    void setBudget(size_t bytes);
    size_t budget() const;
    int count() const;

private:
    PcmCache() = default;
    struct Entry;
    struct Impl;
    Impl &impl() const;
};

} // namespace ojp
