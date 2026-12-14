// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <vector>

struct AVFormatContext;
struct AVCodecContext;
struct SwrContext;
struct AVPacket;
struct AVFrame;

namespace ojp {

// Decodes any file or network stream supported by FFmpeg into interleaved
// stereo 32-bit float samples at a fixed output sample rate.
// Not thread-safe: one Decoder is owned by exactly one decoding thread,
// except for abort(), which may be called from any thread.
class Decoder {
public:
    static constexpr int kChannels = 2;

    Decoder();
    ~Decoder();
    Decoder(const Decoder &) = delete;
    Decoder &operator=(const Decoder &) = delete;

    // Opens a local file path or a URL (http, https, ...).
    bool open(const std::string &source, int outputRate, std::string *error = nullptr);
    void close();
    bool isOpen() const { return m_format != nullptr || m_memory != nullptr; }

    // Reads up to `frames` stereo frames into `out`.
    // Returns the number of frames read, 0 at end of stream, -1 on error.
    long read(float *out, long frames);

    // Seeks to a position in seconds. Sample accurate for most formats.
    bool seek(double seconds);

    // Duration in seconds, or a value <= 0 if unknown (live streams).
    double duration() const { return m_duration; }
    bool isSeekable() const { return m_seekable; }
    int outputRate() const { return m_outputRate; }

    // Interrupts a blocking network read, now and for every later call.
    // Safe to call from any thread.
    void abort() { m_abort.store(true); }

    static bool isUrl(const std::string &source);

private:
    bool decodeMore();
    void resetConverter();
    static int interruptCallback(void *opaque);

    // A sound that was loaded in advance (see PcmCache) is read from memory.
    std::shared_ptr<const std::vector<float>> m_memory;
    size_t m_memoryPos = 0; // in samples
    AVFormatContext *m_format = nullptr;
    AVCodecContext *m_codec = nullptr;
    SwrContext *m_swr = nullptr;
    AVPacket *m_packet = nullptr;
    AVFrame *m_frame = nullptr;
    int m_streamIndex = -1;
    int m_outputRate = 48000;
    double m_duration = 0.0;
    bool m_seekable = false;
    bool m_inputDone = false;  // no more packets to read
    bool m_decoderDone = false; // decoder fully drained
    double m_skipUntil = -1.0; // drop samples before this time after a seek
    std::vector<float> m_pending; // converted samples not yet returned
    size_t m_pendingPos = 0;
    std::atomic<bool> m_abort{false};
};

} // namespace ojp
