// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QByteArray>
#include <QFile>
#include <QString>

#include <cmath>
#include <cstdint>

namespace ojp::test {

// Writes a 16-bit stereo PCM WAV file containing a sine wave.
inline bool writeSineWav(const QString &fileName, double seconds, double frequency = 440.0,
                         int sampleRate = 44100, double amplitude = 0.5, double silentFrom = -1.0)
{
    const auto frames = static_cast<uint32_t>(seconds * sampleRate);
    const uint32_t dataBytes = frames * 4;
    QByteArray data;
    auto put32 = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i)
            data.append(static_cast<char>((v >> (8 * i)) & 0xff));
    };
    auto put16 = [&](uint16_t v) {
        data.append(static_cast<char>(v & 0xff));
        data.append(static_cast<char>(v >> 8));
    };
    data.append("RIFF");
    put32(36 + dataBytes);
    data.append("WAVEfmt ");
    put32(16);
    put16(1);
    put16(2);
    put32(static_cast<uint32_t>(sampleRate));
    put32(static_cast<uint32_t>(sampleRate) * 4);
    put16(4);
    put16(16);
    data.append("data");
    put32(dataBytes);
    for (uint32_t i = 0; i < frames; ++i) {
        const bool silent = silentFrom >= 0.0 && i >= silentFrom * sampleRate;
        const auto s = static_cast<int16_t>(silent ? 0.0 : amplitude * 32767.0
                                            * std::sin(2.0 * 3.14159265358979323846 * frequency * i / sampleRate));
        put16(static_cast<uint16_t>(s));
        put16(static_cast<uint16_t>(s));
    }
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    return file.write(data) == data.size();
}

} // namespace ojp::test
