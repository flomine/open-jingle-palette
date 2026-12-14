// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Decoder.h"

#include "PcmCache.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
}

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <mutex>

namespace ojp {

namespace {

std::string errorString(int code)
{
    char buffer[AV_ERROR_MAX_STRING_SIZE] = {0};
    av_strerror(code, buffer, sizeof(buffer));
    return buffer;
}

void initFfmpegOnce()
{
    static std::once_flag flag;
    std::call_once(flag, [] {
        av_log_set_level(AV_LOG_ERROR);
        avformat_network_init();
    });
}

} // namespace

Decoder::Decoder() = default;

Decoder::~Decoder()
{
    close();
}

bool Decoder::isUrl(const std::string &source)
{
    const auto pos = source.find("://");
    if (pos == std::string::npos || pos < 2)
        return false;
    // A Windows drive letter ("C:\") never contains "://".
    return std::all_of(source.begin(), source.begin() + static_cast<long>(pos),
                       [](char c) { return std::isalpha(static_cast<unsigned char>(c)); });
}

int Decoder::interruptCallback(void *opaque)
{
    auto *self = static_cast<Decoder *>(opaque);
    return self->m_abort.load() ? 1 : 0;
}

bool Decoder::open(const std::string &source, int outputRate, std::string *error)
{
    initFfmpegOnce();
    close();
    m_outputRate = outputRate;
    if (!isUrl(source)) {
        if (auto cached = PcmCache::instance().find(source, outputRate)) {
            m_memory = std::move(cached);
            m_memoryPos = 0;
            m_duration = static_cast<double>(m_memory->size() / kChannels) / outputRate;
            m_seekable = true;
            return true;
        }
    }

    auto fail = [&](const std::string &message) {
        if (error)
            *error = message;
        close();
        return false;
    };

    m_format = avformat_alloc_context();
    if (!m_format)
        return fail("out of memory");
    m_format->interrupt_callback.callback = &Decoder::interruptCallback;
    m_format->interrupt_callback.opaque = this;

    // FFmpeg's file protocol does not understand "file:///C:/..." on Windows:
    // open file URLs as plain paths.
    std::string location = source;
    if (location.rfind("file://", 0) == 0) {
        std::string path;
        for (size_t i = 7; i < location.size(); ++i) {
            if (location[i] == '%' && i + 2 < location.size() && std::isxdigit(static_cast<unsigned char>(location[i + 1]))
                && std::isxdigit(static_cast<unsigned char>(location[i + 2]))) {
                path += static_cast<char>(std::stoi(location.substr(i + 1, 2), nullptr, 16));
                i += 2;
            } else {
                path += location[i];
            }
        }
        if (path.size() > 2 && path[0] == '/' && path[2] == ':')
            path.erase(0, 1); // "/C:/..." -> "C:/..."
        location = path;
    }

    AVDictionary *options = nullptr;
    if (isUrl(location)) {
        // Do not hang forever on a dead server, and follow Icecast/Shoutcast servers.
        av_dict_set(&options, "rw_timeout", "10000000", 0);
        av_dict_set(&options, "reconnect", "1", 0);
        av_dict_set(&options, "user_agent", "OpenJinglePalette", 0);
    }
    int ret = avformat_open_input(&m_format, location.c_str(), nullptr, &options);
    av_dict_free(&options);
    if (ret < 0) {
        m_format = nullptr; // freed by avformat_open_input on failure
        return fail(errorString(ret));
    }

    ret = avformat_find_stream_info(m_format, nullptr);
    if (ret < 0)
        return fail(errorString(ret));

    const AVCodec *codec = nullptr;
    m_streamIndex = av_find_best_stream(m_format, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
    if (m_streamIndex < 0 || !codec)
        return fail("no audio stream found");

    AVStream *stream = m_format->streams[m_streamIndex];
    m_codec = avcodec_alloc_context3(codec);
    if (!m_codec)
        return fail("out of memory");
    avcodec_parameters_to_context(m_codec, stream->codecpar);
    m_codec->pkt_timebase = stream->time_base;
    ret = avcodec_open2(m_codec, codec, nullptr);
    if (ret < 0)
        return fail(errorString(ret));

    if (stream->duration != AV_NOPTS_VALUE && stream->duration > 0)
        m_duration = static_cast<double>(stream->duration) * av_q2d(stream->time_base);
    else if (m_format->duration != AV_NOPTS_VALUE && m_format->duration > 0)
        m_duration = static_cast<double>(m_format->duration) / AV_TIME_BASE;
    else
        m_duration = 0.0;

    m_seekable = m_format->pb && (m_format->pb->seekable & AVIO_SEEKABLE_NORMAL) && m_duration > 0;

    m_packet = av_packet_alloc();
    m_frame = av_frame_alloc();
    if (!m_packet || !m_frame)
        return fail("out of memory");

    resetConverter();
    if (!m_swr)
        return fail("cannot create the audio converter");
    return true;
}

void Decoder::resetConverter()
{
    swr_free(&m_swr);
    if (!m_codec)
        return;
    AVChannelLayout inLayout;
    if (m_codec->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC || m_codec->ch_layout.nb_channels <= 0)
        av_channel_layout_default(&inLayout, std::max(1, m_codec->ch_layout.nb_channels));
    else
        av_channel_layout_copy(&inLayout, &m_codec->ch_layout);
    AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
    swr_alloc_set_opts2(&m_swr, &outLayout, AV_SAMPLE_FMT_FLT, m_outputRate, &inLayout,
                        m_codec->sample_fmt, m_codec->sample_rate, 0, nullptr);
    av_channel_layout_uninit(&inLayout);
    if (m_swr && swr_init(m_swr) < 0)
        swr_free(&m_swr);
}

void Decoder::close()
{
    m_memory.reset();
    m_memoryPos = 0;
    swr_free(&m_swr);
    if (m_codec)
        avcodec_free_context(&m_codec);
    if (m_format)
        avformat_close_input(&m_format);
    av_packet_free(&m_packet);
    av_frame_free(&m_frame);
    m_streamIndex = -1;
    m_duration = 0.0;
    m_seekable = false;
    m_inputDone = false;
    m_decoderDone = false;
    m_skipUntil = -1.0;
    m_pending.clear();
    m_pendingPos = 0;
}

bool Decoder::decodeMore()
{
    if (!m_format || m_decoderDone)
        return false;

    for (;;) {
        int ret = avcodec_receive_frame(m_codec, m_frame);
        if (ret == 0) {
            if (m_frame->sample_rate != m_codec->sample_rate || !m_swr) {
                // Some streams change parameters mid-way; rebuild the converter.
                resetConverter();
                if (!m_swr)
                    return false;
            }
            const int maxOut = swr_get_out_samples(m_swr, m_frame->nb_samples) + 16;
            const size_t base = m_pending.size();
            m_pending.resize(base + static_cast<size_t>(maxOut) * kChannels);
            uint8_t *outPlanes[1] = {reinterpret_cast<uint8_t *>(m_pending.data() + base)};
            const int got = swr_convert(m_swr, outPlanes, maxOut,
                                        const_cast<const uint8_t **>(m_frame->extended_data),
                                        m_frame->nb_samples);
            m_pending.resize(base + static_cast<size_t>(std::max(got, 0)) * kChannels);

            // After a seek, drop what lies before the requested position.
            if (m_skipUntil >= 0.0 && got > 0) {
                const int64_t pts = m_frame->best_effort_timestamp;
                if (pts != AV_NOPTS_VALUE) {
                    const double start =
                        static_cast<double>(pts) * av_q2d(m_format->streams[m_streamIndex]->time_base);
                    const double end = start + static_cast<double>(got) / m_outputRate;
                    if (end <= m_skipUntil) {
                        m_pending.resize(base);
                    } else if (start < m_skipUntil) {
                        const auto drop = static_cast<size_t>((m_skipUntil - start) * m_outputRate);
                        m_pending.erase(m_pending.begin() + static_cast<long>(base),
                                        m_pending.begin() + static_cast<long>(base + drop * kChannels));
                        m_skipUntil = -1.0;
                    } else {
                        m_skipUntil = -1.0;
                    }
                } else {
                    m_skipUntil = -1.0;
                }
            }
            av_frame_unref(m_frame);
            if (m_pending.size() > m_pendingPos)
                return true;
            continue;
        }
        if (ret == AVERROR_EOF) {
            // Flush what the resampler still holds.
            if (m_swr) {
                const int maxOut = 4096;
                const size_t base = m_pending.size();
                m_pending.resize(base + maxOut * kChannels);
                uint8_t *outPlanes[1] = {reinterpret_cast<uint8_t *>(m_pending.data() + base)};
                const int got = swr_convert(m_swr, outPlanes, maxOut, nullptr, 0);
                m_pending.resize(base + static_cast<size_t>(std::max(got, 0)) * kChannels);
            }
            m_decoderDone = true;
            return m_pending.size() > m_pendingPos;
        }
        if (ret != AVERROR(EAGAIN))
            return false; // decoding error

        // The decoder needs more input.
        if (m_inputDone)
            return false;
        ret = av_read_frame(m_format, m_packet);
        if (ret < 0) {
            // End of file, network error or abort: drain the decoder.
            m_inputDone = true;
            avcodec_send_packet(m_codec, nullptr);
            continue;
        }
        if (m_packet->stream_index == m_streamIndex)
            avcodec_send_packet(m_codec, m_packet);
        av_packet_unref(m_packet);
    }
}

long Decoder::read(float *out, long frames)
{
    if (m_memory) {
        const size_t available = (m_memory->size() - m_memoryPos) / kChannels;
        const size_t take = std::min<size_t>(available, static_cast<size_t>(frames));
        std::memcpy(out, m_memory->data() + m_memoryPos, take * kChannels * sizeof(float));
        m_memoryPos += take * kChannels;
        return static_cast<long>(take);
    }
    if (!m_format)
        return -1;
    long done = 0;
    while (done < frames) {
        if (m_pendingPos >= m_pending.size()) {
            m_pending.clear();
            m_pendingPos = 0;
            if (!decodeMore())
                break;
            continue;
        }
        const size_t available = (m_pending.size() - m_pendingPos) / kChannels;
        const size_t take = std::min<size_t>(available, static_cast<size_t>(frames - done));
        std::memcpy(out + done * kChannels, m_pending.data() + m_pendingPos, take * kChannels * sizeof(float));
        m_pendingPos += take * kChannels;
        done += static_cast<long>(take);
    }
    return done;
}

bool Decoder::seek(double seconds)
{
    if (m_memory) {
        const auto frame = static_cast<size_t>(std::max(0.0, seconds) * m_outputRate);
        m_memoryPos = std::min(frame * kChannels, m_memory->size());
        return true;
    }
    if (!m_format)
        return false;
    seconds = std::max(0.0, seconds);
    if (!m_seekable) {
        // Only a rewind to the start of a non seekable source is meaningful.
        return seconds <= 0.0 && m_duration <= 0.0;
    }
    const auto target = static_cast<int64_t>(seconds * AV_TIME_BASE);
    int ret = avformat_seek_file(m_format, -1, INT64_MIN, target, target, AVSEEK_FLAG_BACKWARD);
    if (ret < 0)
        ret = av_seek_frame(m_format, -1, target, AVSEEK_FLAG_BACKWARD);
    if (ret < 0)
        return false;
    avcodec_flush_buffers(m_codec);
    resetConverter();
    m_pending.clear();
    m_pendingPos = 0;
    m_inputDone = false;
    m_decoderDone = false;
    m_skipUntil = seconds > 0.0 ? seconds : -1.0;
    return true;
}

} // namespace ojp
