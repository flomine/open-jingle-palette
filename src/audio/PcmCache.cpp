// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "PcmCache.h"

#include "Decoder.h"

#include <filesystem>
#include <map>
#include <mutex>

namespace ojp {

namespace fs = std::filesystem;

struct PcmCache::Entry {
    Samples samples;
    uintmax_t size = 0;
    fs::file_time_type modified;
};

struct PcmCache::Impl {
    std::mutex mutex;
    std::map<std::string, Entry> entries; // key: rate and path
    size_t bytes = 0;
    size_t budget = static_cast<size_t>(1024) * 1024 * 1024;
};

namespace {

std::string keyFor(const std::string &path, int rate)
{
    return std::to_string(rate) + "|" + path;
}

bool statFile(const std::string &path, uintmax_t &size, fs::file_time_type &modified)
{
    std::error_code ec;
    size = fs::file_size(fs::u8path(path), ec);
    if (ec)
        return false;
    modified = fs::last_write_time(fs::u8path(path), ec);
    return !ec;
}

} // namespace

PcmCache &PcmCache::instance()
{
    static PcmCache cache;
    return cache;
}

PcmCache::Impl &PcmCache::impl() const
{
    static Impl impl;
    return impl;
}

PcmCache::Samples PcmCache::find(const std::string &path, int sampleRate)
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    const auto it = d.entries.find(keyFor(path, sampleRate));
    if (it == d.entries.end())
        return {};
    uintmax_t size = 0;
    fs::file_time_type modified;
    if (!statFile(path, size, modified) || size != it->second.size || modified != it->second.modified) {
        d.bytes -= it->second.samples->size() * sizeof(float); // the file changed: forget it
        d.entries.erase(it);
        return {};
    }
    return it->second.samples;
}

bool PcmCache::contains(const std::string &path, int sampleRate)
{
    return static_cast<bool>(find(path, sampleRate));
}

bool PcmCache::load(const std::string &path, int sampleRate, std::string *reason, const std::atomic<bool> *cancel)
{
    if (Decoder::isUrl(path)) {
        if (reason)
            *reason = "a stream cannot be loaded in memory";
        return false;
    }
    if (contains(path, sampleRate))
        return true;
    Impl &d = impl();
    uintmax_t size = 0;
    fs::file_time_type modified;
    if (!statFile(path, size, modified)) {
        if (reason)
            *reason = "file not found";
        return false;
    }
    Decoder decoder; // reads from the file: it finds nothing in the cache for it yet
    std::string error;
    if (!decoder.open(path, sampleRate, &error)) {
        if (reason)
            *reason = error;
        return false;
    }
    auto samples = std::make_shared<std::vector<float>>();
    const double seconds = decoder.duration();
    if (seconds > 0.0)
        samples->reserve(static_cast<size_t>(seconds * sampleRate) * Decoder::kChannels);
    std::vector<float> chunk(4096 * Decoder::kChannels);
    for (;;) {
        if (cancel && cancel->load()) {
            if (reason)
                *reason = "cancelled";
            return false;
        }
        const long n = decoder.read(chunk.data(), 4096);
        if (n < 0) {
            if (reason)
                *reason = "decoding error";
            return false;
        }
        if (n == 0)
            break;
        samples->insert(samples->end(), chunk.begin(), chunk.begin() + n * Decoder::kChannels);
        // Stop early rather than fill the memory with one huge file.
        if (samples->size() * sizeof(float) > budget()) {
            if (reason)
                *reason = "too large for the memory limit";
            return false;
        }
    }
    if (samples->empty()) {
        if (reason)
            *reason = "empty file";
        return false;
    }
    const size_t cost = samples->size() * sizeof(float);
    std::lock_guard<std::mutex> lock(d.mutex);
    if (d.bytes + cost > d.budget) {
        if (reason)
            *reason = "memory limit reached";
        return false;
    }
    d.bytes += cost;
    Entry entry;
    entry.samples = samples;
    entry.size = size;
    entry.modified = modified;
    d.entries[keyFor(path, sampleRate)] = entry;
    return true;
}

void PcmCache::clear()
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    d.entries.clear();
    d.bytes = 0;
}

size_t PcmCache::bytes() const
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    return d.bytes;
}

void PcmCache::setBudget(size_t bytes)
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    d.budget = bytes;
}

size_t PcmCache::budget() const
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    return d.budget;
}

int PcmCache::count() const
{
    Impl &d = impl();
    std::lock_guard<std::mutex> lock(d.mutex);
    return static_cast<int>(d.entries.size());
}

} // namespace ojp
