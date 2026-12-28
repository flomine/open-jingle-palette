// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// Listening to the virtual sound cards of tools/testing/with-virtual-cards.sh, and
// unplugging them. Test sounds are recognised by their frequency, so that a test can
// tell which sounds reach a card, and not only that something does.

#pragma once

#include <QElapsedTimer>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cmath>

namespace ojp::test {

inline bool virtualCardsAvailable()
{
    return qEnvironmentVariable("OJP_VIRTUAL_CARDS") == QLatin1String("1");
}

inline QString pactl(const QStringList &arguments)
{
    QProcess process;
    process.start(QStringLiteral("pactl"), arguments);
    process.waitForFinished(5000);
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

// The left channel of what reaches a card during a moment, at 48 kHz. The event loop is
// not run meanwhile: the program under test does nothing but play.
inline QVector<float> record(const QString &card, int milliseconds = 600)
{
    QProcess recorder;
    recorder.start(QStringLiteral("parec"), {QStringLiteral("--device=") + card + QStringLiteral(".monitor"),
                                             QStringLiteral("--format=float32le"), QStringLiteral("--rate=48000"),
                                             QStringLiteral("--channels=2"), QStringLiteral("--latency-msec=50")});
    QVector<float> left;
    if (!recorder.waitForStarted(2000))
        return left;
    // Count from the first samples received: the recorder takes a while to start.
    QByteArray data;
    QElapsedTimer timer;
    timer.start();
    qint64 first = -1;
    while (timer.elapsed() < 5000 && (first < 0 || timer.elapsed() - first < milliseconds)) {
        recorder.waitForReadyRead(50);
        data += recorder.readAllStandardOutput();
        if (first < 0 && !data.isEmpty())
            first = timer.elapsed();
    }
    recorder.kill();
    recorder.waitForFinished(2000);
    const auto *samples = reinterpret_cast<const float *>(data.constData());
    for (qsizetype i = 0; i + 1 < data.size() / qsizetype(sizeof(float)); i += 2)
        left.append(samples[i]);
    return left;
}

// The amplitude of one frequency in a recording (Goertzel). Measured a tenth of a second at
// a time: an output on another card follows its clock by playing very slightly faster or
// slower, which would cancel out over a longer measure.
inline double amplitudeAt(const QVector<float> &samples, double frequency)
{
    constexpr int kBlock = 4800;
    const double step = 2.0 * 3.14159265358979323846 * frequency / 48000.0;
    const double factor = 2.0 * std::cos(step);
    double sum = 0.0;
    int blocks = 0;
    for (qsizetype start = 0; start + kBlock <= samples.size(); start += kBlock, ++blocks) {
        double previous = 0.0, before = 0.0;
        for (qsizetype i = start; i < start + kBlock; ++i) {
            const double value = samples[i] + factor * previous - before;
            before = previous;
            previous = value;
        }
        const double power = previous * previous + before * before - factor * previous * before;
        sum += 2.0 * std::sqrt(std::max(0.0, power)) / kBlock;
    }
    return blocks > 0 ? sum / blocks : 0.0;
}

// Takes a card away, as when it is unplugged.
inline bool unplug(const QString &card)
{
    const QStringList modules = pactl({QStringLiteral("list"), QStringLiteral("short"), QStringLiteral("modules")})
                                    .split(QLatin1Char('\n'));
    for (const QString &line : modules) {
        if (line.contains(QStringLiteral("sink_name=") + card + QLatin1Char(' '))) {
            pactl({QStringLiteral("unload-module"), line.section(QLatin1Char('\t'), 0, 0)});
            return true;
        }
    }
    return false;
}

inline bool plug(const QString &card)
{
    return !pactl({QStringLiteral("load-module"), QStringLiteral("module-null-sink"),
                   QStringLiteral("sink_name=") + card, QStringLiteral("norewinds=1"),
                   QStringLiteral("sink_properties=device.description=") + card})
                .isEmpty();
}

} // namespace ojp::test
