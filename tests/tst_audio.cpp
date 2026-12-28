// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "audio/Analyzer.h"
#include "audio/Decoder.h"
#include "audio/Engine.h"
#include "audio/Distortion.h"
#include "audio/EffectPresets.h"
#include "audio/Dynamics.h"
#include "audio/Width.h"
#include "audio/Echo.h"
#include "audio/Equalizer.h"
#include "audio/Filters.h"
#include "audio/PcmCache.h"
#include "audio/Reverb.h"
#include "audio/Spectrum.h"
#include "audio/OutputFeed.h"
#include "audio/Voice.h"
#include "model/Palette.h"

#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

using namespace ojp;

namespace {

constexpr int kRate = Engine::kSampleRate;

// Drives the engine by hand, as an audio device would, but faster than real time.
struct Driver {
    Engine engine;
    std::vector<float> buffer = std::vector<float>(480 * 2);
    float lastPeak = 0.0f;

    // Processes `seconds` of audio; returns the peak level seen.
    float run(double seconds)
    {
        float peak = 0.0f;
        const int blocks = static_cast<int>(seconds * kRate / 480);
        for (int i = 0; i < blocks; ++i) {
            engine.process(buffer.data(), 480);
            for (float s : buffer)
                peak = std::max(peak, std::fabs(s));
            std::this_thread::sleep_for(std::chrono::microseconds(300));
        }
        lastPeak = peak;
        return peak;
    }

    // Processes `seconds` of audio and returns what was played, as interleaved left/right samples.
    std::vector<float> collect(double seconds)
    {
        std::vector<float> out;
        const int blocks = static_cast<int>(seconds * kRate / 480);
        for (int i = 0; i < blocks; ++i) {
            engine.process(buffer.data(), 480);
            out.insert(out.end(), buffer.begin(), buffer.end());
            std::this_thread::sleep_for(std::chrono::microseconds(300));
        }
        return out;
    }

    // Waits until a condition is met, processing audio meanwhile.
    template<typename F>
    bool runUntil(F condition, double timeoutSeconds = 5.0)
    {
        const int blocks = static_cast<int>(timeoutSeconds * kRate / 480);
        for (int i = 0; i < blocks; ++i) {
            if (condition())
                return true;
            engine.process(buffer.data(), 480);
            std::this_thread::sleep_for(std::chrono::microseconds(300));
        }
        return condition();
    }
};

// Highest level of one channel (0 left, 1 right) between two times, in seconds.
float peakBetween(const std::vector<float> &samples, int channel, double from, double to)
{
    float peak = 0.0f;
    const size_t first = static_cast<size_t>(from * kRate);
    const size_t last = std::min(samples.size() / 2, static_cast<size_t>(to * kRate));
    for (size_t i = first; i < last; ++i)
        peak = std::max(peak, std::fabs(samples[i * 2 + static_cast<size_t>(channel)]));
    return peak;
}

} // namespace

class TestAudio : public QObject {
    Q_OBJECT
private:
    QTemporaryDir m_dir;
    QString m_oneSecond;

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        m_oneSecond = m_dir.filePath(QStringLiteral("one.wav"));
        QVERIFY(test::writeSineWav(m_oneSecond, 1.0));
    }

    void decoderReadsAndSeeks()
    {
        Decoder decoder;
        std::string error;
        QVERIFY2(decoder.open(m_oneSecond.toStdString(), kRate, &error), error.c_str());
        QVERIFY(qAbs(decoder.duration() - 1.0) < 0.01);
        QVERIFY(decoder.isSeekable());
        std::vector<float> data(kRate * 2 * 2);
        long total = 0;
        for (;;) {
            const long n = decoder.read(data.data(), 4096);
            if (n <= 0)
                break;
            total += n;
        }
        QVERIFY(qAbs(total - kRate) < 64);
        QVERIFY(decoder.seek(0.5));
        total = 0;
        for (;;) {
            const long n = decoder.read(data.data(), 4096);
            if (n <= 0)
                break;
            total += n;
        }
        QVERIFY2(qAbs(total - kRate / 2) < 600, qPrintable(QString::number(total)));
    }

    void decoderRejectsMissingFile()
    {
        Decoder decoder;
        std::string error;
        QVERIFY(!decoder.open("/definitely/not/here.wav", kRate, &error));
        QVERIFY(!error.empty());
        QVERIFY(Decoder::isUrl("http://example.org/a.mp3"));
        QVERIFY(!Decoder::isUrl("C:\\a.mp3"));
        QVERIFY(!Decoder::isUrl("/home/a.mp3"));
    }

    void playsToTheEndAndRewinds()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(d.run(0.3) > 0.2f);
        QVERIFY(voice->position() > 0.2);
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 3.0));
        QVERIFY(voice->takeEnded());
        QVERIFY(!voice->takeEnded());
        // Silence after the end.
        QVERIFY(d.run(0.1) == 0.0f);
        // Playing again starts from the beginning.
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(d.run(0.2) > 0.2f);
        QVERIFY(voice->position() < 0.5);
        d.engine.removeVoice(voice);
    }

    void startsInstantlyOncePrimed()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.1);
        voice->play();
        // No decoding round-trip is needed: the very next block has sound.
        QVERIFY(voice->isPlaying());
        QVERIFY(d.run(0.01) > 0.2f);
    }

    void loops()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(2.5);
        QVERIFY(voice->isPlaying());
        QVERIFY(d.run(0.2) > 0.2f);
        QVERIFY(voice->position() < 1.0);
        voice->stop();
        QVERIFY(d.run(0.05) == 0.0f);
    }

    // A sound whose level says where it was read: 1/10 of full scale per second.
    QString steps()
    {
        const QString file = m_dir.filePath(QStringLiteral("steps.wav"));
        if (!QFile::exists(file)) {
            QFile parts(file);
            QByteArray data;
            for (int second = 0; second < 5; ++second) {
                const QString one = m_dir.filePath(QStringLiteral("step.wav"));
                test::writeSineWav(one, 1.0, 1000.0, 44100, 0.1 * (second + 1));
                QFile in(one);
                in.open(QIODevice::ReadOnly);
                const QByteArray bytes = in.readAll();
                if (data.isEmpty())
                    data = bytes.left(44);
                data += bytes.mid(44);
            }
            const auto size = static_cast<uint32_t>(data.size());
            for (int i = 0; i < 4; ++i) {
                data[4 + i] = static_cast<char>(((size - 8) >> (8 * i)) & 0xff);
                data[40 + i] = static_cast<char>(((size - 44) >> (8 * i)) & 0xff);
            }
            parts.open(QIODevice::WriteOnly);
            parts.write(data);
        }
        return file;
    }
    // Which second of steps() is heard around `t`.
    static int stepAt(const std::vector<float> &samples, double t)
    {
        return static_cast<int>(std::lround(peakBetween(samples, 0, t - 0.02, t + 0.02) * 10.0)) - 1;
    }

    void aPartIsRepeated()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(steps().toStdString(), kRate);
        voice->setLoopPart(1.0, 2.0, 3);
        d.engine.addVoice(voice);
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        const auto samples = d.collect(4.5);
        // 0, then 1 three times, then the rest: each pass is 10 ms shorter than the part.
        const int expected[] = {0, 1, 1, 1, 2};
        for (int i = 0; i < 5; ++i)
            QCOMPARE(stepAt(samples, i + 0.4), expected[i]);
        QVERIFY2(std::fabs(voice->position() - 2.52) < 0.05, qPrintable(QString::number(voice->position())));
        QVERIFY2(std::fabs(voice->remaining() - 2.48) < 0.05, qPrintable(QString::number(voice->remaining())));
        QVERIFY(!voice->isVamping());
        // The jump is not heard as a hole nor as a click.
        for (double t = 1.1; t < 3.9; t += 0.004)
            QVERIFY2(std::fabs(peakBetween(samples, 0, t, t + 0.004) - 0.2f) < 0.02f, qPrintable(QString::number(t)));
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }));
        QVERIFY(voice->takeEnded());
    }

    void devampFinishesThePartThenGoesOn_data()
    {
        QTest::addColumn<double>("at");
        QTest::addColumn<double>("tempo");
        QTest::newRow("in the first pass") << 1.3 << 0.0;
        QTest::newRow("in a later pass, the next one already read") << 3.7 << 0.0;
        QTest::newRow("with another speed") << 2.8 << 25.0;
    }
    void devampFinishesThePartThenGoesOn()
    {
        QFETCH(double, at);
        QFETCH(double, tempo);
        Driver d;
        auto voice = std::make_shared<Voice>(steps().toStdString(), kRate);
        voice->setLoopPart(1.0, 2.0, 0);
        Effects fx;
        fx.tempo = tempo;
        voice->setEffects(fx);
        d.engine.addVoice(voice);
        d.run(0.05);
        QVERIFY(!voice->devamp());
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(voice->isEndless());
        const double speed = 1.0 + tempo / 100.0;
        auto samples = d.collect(at / speed);
        QVERIFY(voice->isVamping());
        QVERIFY(voice->devamp());
        const auto more = d.collect(2.0 / speed);
        samples.insert(samples.end(), more.begin(), more.end());
        // The end of the current pass, in seconds of sound.
        const double end = 1.0 + std::ceil(at - 1.0);
        for (double t = 0.1; t < at + 1.9; t += 0.1) {
            const int expected = t < 1.0 ? 0 : t < end - 0.02 ? 1 : 2 + static_cast<int>(t - end);
            if (std::fabs(t - std::round(t)) < 0.09)
                continue; // around a change of level
            QVERIFY2(stepAt(samples, t / speed) == expected,
                     qPrintable(QStringLiteral("%1 s: %2").arg(t).arg(stepAt(samples, t / speed))));
        }
        for (double t = 0.1; t < at + 1.8; t += 0.01)
            QVERIFY2(peakBetween(samples, 0, t / speed, (t + 0.01) / speed) > 0.05f, qPrintable(QString::number(t)));
        QVERIFY(!voice->isVamping());
        QVERIFY(!voice->isEndless());
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }));
        QVERIFY(voice->takeEnded());
        // The next play repeats again.
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(voice->isVamping());
    }

    void aSeamlessLoopMixesTheEndIntoTheStart()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        Effects fx;
        fx.loopFade = 0.2;
        voice->setEffects(fx);
        d.engine.addVoice(voice);
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        const auto samples = d.collect(2.8);
        QVERIFY(voice->isPlaying());
        // The sound never drops out, also where the end meets the start.
        for (double t = 0.1; t < 2.3; t += 0.02)
            QVERIFY2(peakBetween(samples, 0, t, t + 0.02) > 0.05f, qPrintable(QString::number(t)));
        // Each loop is 0.2 s shorter than the sound: after 0.8 s of the first pass the loops
        // last 0.8 s, so 2.8 s played is 2.0 s into the loops: 2 loops and 0.4 s (without the
        // seamless loop the position would be 0.8).
        const double pos = voice->position();
        QVERIFY2(pos > 0.25 && pos < 0.55, qPrintable(QString::number(pos)));
        voice->stop();
    }

    void reversePlaysTheSoundBackwards()
    {
        // 0.5 s of sound followed by 0.5 s of silence.
        const QString half = m_dir.filePath(QStringLiteral("half.wav"));
        QVERIFY(test::writeSineWav(half, 1.0, 440.0, 44100, 0.5, 0.5));
        for (const bool reverse : {false, true}) {
            Driver d;
            auto voice = std::make_shared<Voice>(half.toStdString(), kRate);
            Effects fx;
            fx.reverse = reverse;
            voice->setEffects(fx);
            d.engine.addVoice(voice);
            d.run(0.1);
            voice->play();
            QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
            const auto samples = d.collect(0.9);
            const float early = peakBetween(samples, 0, 0.05, 0.4);
            const float late = peakBetween(samples, 0, 0.6, 0.85);
            if (reverse) {
                QVERIFY(early < 0.01f && late > 0.2f);
                QVERIFY(voice->position() < 0.5); // going down from the end
            } else {
                QVERIFY(early > 0.2f && late < 0.01f);
            }
        }
    }

    void presetsReplaceTheSoundShapingEffectsOnly()
    {
        Effects base;
        base.eq[3] = 6.0;
        base.echoMix = 50.0;
        base.pan = -30.0;
        base.fadeIn = 1.0;
        base.pitch = 2.0;
        base.reverse = true;
        for (int i = 0; i < kEffectPresetCount; ++i) {
            const Effects fx = withPreset(base, static_cast<EffectPreset>(i));
            QVERIFY(fx.eq[3] == 0.0 && fx.echoMix != 50.0); // the old shaping is gone
            QVERIFY(fx != base);
            // The rest is kept.
            QCOMPARE(fx.pan, -30.0);
            QCOMPARE(fx.fadeIn, 1.0);
            QCOMPARE(fx.pitch, 2.0);
            QVERIFY(fx.reverse);
            // The values stay in range: they survive a save and a load.
            Jingle j = Jingle::fromPath(QStringLiteral("/a.wav"));
            j.effects = fx;
            QCOMPARE(Jingle::fromJson(j.toJson()).effects, fx);
        }
        const Effects phone = withPreset(base, EffectPreset::Telephone);
        QVERIFY(phone.highPass > 0.0 && phone.lowPass > 0.0 && phone.lowPass < 4000.0);
        QVERIFY(withPreset(base, EffectPreset::Cathedral).reverbMix > withPreset(base, EffectPreset::SmallRoom).reverbMix);
    }

    void fadesOut()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.1);
        voice->fadeOutAndStop(200);
        QVERIFY(voice->isFadingOut());
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 1.0));
        QVERIFY(!voice->takeEnded()); // a fade is not a natural end
        QVERIFY(d.run(0.05) == 0.0f);
    }

    void pausesAndResumes()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.3);
        voice->pause();
        const double at = voice->position();
        QVERIFY(d.run(0.2) == 0.0f);
        QCOMPARE(voice->position(), at);
        voice->resume();
        QVERIFY(d.run(0.1) > 0.2f);
        QVERIFY(voice->position() > at);
    }

    void restartsFromTheBeginning()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.6);
        QVERIFY(voice->position() > 0.5);
        voice->restart();
        QVERIFY(d.runUntil([&] { return voice->isPlaying() && voice->position() > 0.0; }));
        QVERIFY(voice->position() < 0.3);
    }

    void startPosition()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setStart(0.6);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.1);
        QVERIFY2(voice->position() > 0.6 && voice->position() < 0.8, qPrintable(QString::number(voice->position())));
        // Only the end of the file remains to be played.
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 0.5));

        // Loops come back to the start position, not to zero.
        voice->setLoop(true);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.9);
        QVERIFY(voice->isPlaying());
        QVERIFY2(voice->position() >= 0.6, qPrintable(QString::number(voice->position())));

        // Changing the start of a stopped voice takes effect immediately.
        voice->stop();
        voice->setStart(0.0);
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.05);
        QVERIFY(voice->position() < 0.2);
    }

    void endPosition()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setEnd(0.3);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 0.5));
        QVERIFY(voice->takeEnded());

        // Loops stay between the start and end positions.
        voice->setStart(0.2);
        voice->setEnd(0.5);
        voice->setLoop(true);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(1.0);
        QVERIFY(voice->isPlaying());
        QVERIFY2(voice->position() >= 0.2 && voice->position() <= 0.5,
                 qPrintable(QString::number(voice->position())));
    }

    // Starts a voice and returns what it plays during `seconds`, once it is running.
    std::vector<float> playAndCollect(Driver &d, const std::shared_ptr<Voice> &voice, double seconds)
    {
        d.engine.addVoice(voice);
        if (!d.runUntil([&] { return voice->isLoaded(); }))
            return {};
        d.run(0.05);
        voice->play();
        if (!d.runUntil([&] { return voice->isPlaying(); }))
            return {};
        return d.collect(seconds);
    }

    void panMovesTheSound()
    {
        for (const double pan : {100.0, -100.0, 0.0}) {
            Driver d;
            auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
            Effects fx;
            fx.pan = pan;
            voice->setEffects(fx);
            const auto samples = playAndCollect(d, voice, 0.4);
            QVERIFY(!samples.empty());
            const float left = peakBetween(samples, 0, 0.1, 0.4);
            const float right = peakBetween(samples, 1, 0.1, 0.4);
            if (pan > 0) {
                QVERIFY(left < 0.01f);
                QVERIFY(right > 0.3f);
            } else if (pan < 0) {
                QVERIFY(right < 0.01f);
                QVERIFY(left > 0.3f);
            } else {
                QVERIFY(left > 0.3f && right > 0.3f);
            }
        }
    }

    void stereoWidthMakesMonoOrWidens()
    {
        const float pair[2] = {0.8f, 0.2f};
        float data[2] = {pair[0], pair[1]};
        applyStereoWidth(data, 1, 1.0f);
        QCOMPARE(data[0], 0.8f);
        QCOMPARE(data[1], 0.2f);
        applyStereoWidth(data, 1, 0.0f);
        QVERIFY(qAbs(data[0] - 0.5f) < 1e-6f && qAbs(data[1] - 0.5f) < 1e-6f);
        data[0] = pair[0];
        data[1] = pair[1];
        applyStereoWidth(data, 1, 2.0f);
        QVERIFY(qAbs(data[0] - 1.1f) < 1e-6f && qAbs(data[1] + 0.1f) < 1e-6f);
    }

    void fadeInAndOut()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        Effects fx;
        fx.fadeIn = 0.4;
        fx.fadeOut = 0.4;
        voice->setEffects(fx);
        const auto samples = playAndCollect(d, voice, 1.1);
        QVERIFY(samples.size() >= static_cast<size_t>(kRate * 2));
        // Rises from silence, plays at full level in the middle, falls to silence.
        QVERIFY(peakBetween(samples, 0, 0.0, 0.05) < 0.1f);
        QVERIFY(peakBetween(samples, 0, 0.45, 0.55) > 0.4f);
        QVERIFY(peakBetween(samples, 0, 0.95, 1.0) < 0.1f);
        // The middle of a linear fade is about half the level.
        const float half = peakBetween(samples, 0, 0.19, 0.21);
        QVERIFY2(half > 0.15f && half < 0.35f, qPrintable(QString::number(half)));
    }

    void fadeCurves()
    {
        QCOMPARE(fadeGain(FadeCurve::Linear, 0.0f), 0.0f);
        QCOMPARE(fadeGain(FadeCurve::Linear, 1.0f), 1.0f);
        QVERIFY(qAbs(fadeGain(FadeCurve::Linear, 0.5f) - 0.5f) < 1e-6f);
        // The logarithmic curve rises faster at first, the S-curve is slow at both ends.
        QVERIFY(fadeGain(FadeCurve::Logarithmic, 0.2f) > 0.2f);
        QVERIFY(qAbs(fadeGain(FadeCurve::Logarithmic, 1.0f) - 1.0f) < 1e-6f);
        QVERIFY(fadeGain(FadeCurve::SCurve, 0.2f) < 0.2f);
        QVERIFY(qAbs(fadeGain(FadeCurve::SCurve, 0.5f) - 0.5f) < 1e-6f);
        QCOMPARE(fadeGain(FadeCurve::SCurve, 2.0f), 1.0f);
    }

    void offsetDelaysTheFirstPlayback()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setOffset(0.6);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.05);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.05);
        QVERIFY2(voice->position() >= 0.6, qPrintable(QString::number(voice->position())));
        // Only 0.4 s are left to play.
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 0.8));
        QVERIFY(voice->takeEnded());

        // A loop goes back to the start position, not to the offset.
        voice->setStart(0.1);
        voice->setEnd(0.8);
        voice->setOffset(0.3);
        voice->setLoop(true);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.05);
        QVERIFY(voice->position() >= 0.4);
        d.run(0.7);
        QVERIFY(voice->isPlaying());
        QVERIFY2(voice->position() >= 0.1 && voice->position() <= 0.8, qPrintable(QString::number(voice->position())));
    }

    void analyzerMeasuresLoudnessAndWaveform()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString quiet = dir.filePath(QStringLiteral("quiet.wav"));
        const QString loud = dir.filePath(QStringLiteral("loud.wav"));
        QVERIFY(ojp::test::writeSineWav(quiet, 5.0, 997.0, 48000, 0.0708)); // about -23 dBFS
        QVERIFY(ojp::test::writeSineWav(loud, 5.0, 997.0, 48000, 0.1416));

        const Analysis a = analyzeFile(quiet.toStdString());
        QVERIFY2(a.ok, a.error.c_str());
        QVERIFY(std::fabs(a.loudness - (-23.0)) < 0.3);
        QVERIFY(std::fabs(a.duration - 5.0) < 0.05);
        QVERIFY(std::fabs(a.samplePeak - 0.0708f) < 0.002f);
        const double expectedBuckets = 5.0 * 48000 / a.bucketFrames;
        QVERIFY(std::fabs(static_cast<double>(a.maximum.size()) - expectedBuckets) < 3.0);
        QCOMPARE(a.minimum.size(), a.maximum.size());
        QVERIFY(a.maximum[100] > 0.06f && a.minimum[100] < -0.06f);

        // Twice the amplitude is 6.02 LU louder.
        const Analysis b = analyzeFile(loud.toStdString());
        QVERIFY(b.ok);
        QVERIFY(std::fabs((b.loudness - a.loudness) - 6.02) < 0.05);

        // Silence is below the absolute gate; a missing file fails cleanly.
        QVERIFY(measureLoudness(std::vector<float>(48000 * 2, 0.0f), 48000) <= Analysis::kSilence);
        QVERIFY(!analyzeFile(dir.filePath(QStringLiteral("none.wav")).toStdString()).ok);

        // A sound shorter than one gating block still has a loudness.
        const QString tiny = dir.filePath(QStringLiteral("tiny.wav"));
        QVERIFY(ojp::test::writeSineWav(tiny, 0.2, 997.0, 48000, 0.0708));
        const Analysis c = analyzeFile(tiny.toStdString());
        QVERIFY(c.ok);
        QVERIFY(std::fabs(c.loudness - (-23.0)) < 1.0);
    }

    void soundsLoadedInAdvancePlayFromMemory()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("mem.wav"));
        QVERIFY(ojp::test::writeSineWav(file, 1.0, 440.0, 48000, 0.5));
        const std::string path = file.toStdString();
        PcmCache &cache = PcmCache::instance();
        cache.clear();
        QVERIFY(!cache.contains(path, kRate));

        // What the decoder gives from the disk...
        std::vector<float> fromDisk;
        {
            Decoder decoder;
            QVERIFY(decoder.open(path, kRate));
            std::vector<float> chunk(4096 * 2);
            long n;
            while ((n = decoder.read(chunk.data(), 4096)) > 0)
                fromDisk.insert(fromDisk.end(), chunk.begin(), chunk.begin() + n * 2);
        }
        // ...is what it gives from memory, including after a seek.
        QVERIFY(cache.load(path, kRate));
        QVERIFY(cache.contains(path, kRate));
        QCOMPARE(cache.count(), 1);
        QVERIFY(cache.bytes() >= fromDisk.size() * sizeof(float));
        Decoder memory;
        QVERIFY(memory.open(path, kRate));
        QVERIFY(std::fabs(memory.duration() - 1.0) < 0.01);
        std::vector<float> chunk(4096 * 2);
        std::vector<float> fromMemory;
        long n;
        while ((n = memory.read(chunk.data(), 4096)) > 0)
            fromMemory.insert(fromMemory.end(), chunk.begin(), chunk.begin() + n * 2);
        QCOMPARE(fromMemory.size(), fromDisk.size());
        QVERIFY(fromMemory == fromDisk);
        QVERIFY(memory.seek(0.5));
        QCOMPARE(memory.read(chunk.data(), 4096), 4096L);
        QVERIFY(std::fabs(chunk[0] - fromDisk[static_cast<size_t>(0.5 * kRate) * 2]) < 1e-6f);
        QVERIFY(memory.seek(0.0));
        QCOMPARE(memory.read(chunk.data(), 16), 16L);

        // A voice plays it from memory.
        Driver d;
        auto voice = std::make_shared<Voice>(path, kRate);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        voice->play();
        QVERIFY(d.run(0.3) > 0.3f);
        voice->stop();

        // A changed file is forgotten.
        QTest::qWait(1100);
        QVERIFY(ojp::test::writeSineWav(file, 0.5, 440.0, 48000, 0.5));
        QVERIFY(!cache.contains(path, kRate));

        // The memory limit is respected.
        cache.clear();
        cache.setBudget(1000);
        std::string reason;
        QVERIFY(!cache.load(path, kRate, &reason));
        QVERIFY(!reason.empty());
        QCOMPARE(cache.count(), 0);
        cache.setBudget(static_cast<size_t>(1024) * 1024 * 1024);
        QVERIFY(!cache.load("http://example.org/a.mp3", kRate, &reason)); // a stream cannot
        QVERIFY(!cache.load(dir.filePath(QStringLiteral("none.wav")).toStdString(), kRate, &reason));
        cache.clear();
    }

    void gainAndMaster()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setGain(0.5f);
        d.engine.addVoice(voice);
        d.engine.setMasterGain(0.5f);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        const float peak = d.run(0.2);
        QVERIFY2(qAbs(peak - 0.125f) < 0.01f, qPrintable(QString::number(peak)));
    }

    void equalizerShapesTheSpectrum()
    {
        auto peakAfter = [](const std::array<double, Effects::kBands> &gains, double frequency) {
            Equalizer eq;
            eq.configure(gains, kRate);
            std::vector<float> data(kRate * 2);
            for (int i = 0; i < kRate; ++i)
                data[i * 2] = data[i * 2 + 1] = 0.1f * static_cast<float>(std::sin(2.0 * 3.141592653589793 * frequency * i / kRate));
            eq.process(data.data(), kRate);
            float peak = 0.0f;
            for (int i = kRate / 2; i < kRate; ++i) // after the filters settled
                peak = std::max(peak, std::fabs(data[i * 2]));
            return 20.0 * std::log10(peak / 0.1);
        };
        std::array<double, Effects::kBands> gains{};
        QVERIFY(qAbs(peakAfter(gains, 1000.0)) < 0.01);
        gains[3] = 12.0; // 1 kHz
        QVERIFY(qAbs(peakAfter(gains, 1000.0) - 12.0) < 0.5);
        QVERIFY(peakAfter(gains, 100.0) < 1.0);
        gains = {};
        gains[0] = -12.0; // low shelf
        QVERIFY(peakAfter(gains, 40.0) < -9.0);
        QVERIFY(qAbs(peakAfter(gains, 4000.0)) < 0.5);
    }

    void distortionRoundsOffAndTheCrusherMakesTheSoundCoarser()
    {
        Distortion distortion;
        distortion.configure(0.0);
        QVERIFY(!distortion.isActive());
        distortion.configure(1.0);
        QVERIFY(distortion.isActive());
        std::vector<float> data(kRate * 2);
        for (int i = 0; i < kRate; ++i)
            data[i * 2] = data[i * 2 + 1] = 0.1f * static_cast<float>(std::sin(2.0 * 3.141592653589793 * 440.0 * i / kRate));
        distortion.process(data.data(), kRate);
        float peak = 0.0f;
        for (float v : data)
            peak = std::max(peak, std::fabs(v));
        QVERIFY(peak > 0.9f && peak <= 1.0f); // a quiet sound is pushed to the rounded-off top

        BitCrusher crusher;
        crusher.configure(16.0, kRate, kRate);
        QVERIFY(!crusher.isActive());
        crusher.configure(3.0, kRate, kRate); // 3 bits: steps of 1/4
        std::vector<float> coarse(256 * 2);
        for (int i = 0; i < 256; ++i)
            coarse[i * 2] = coarse[i * 2 + 1] = 0.9f * static_cast<float>(std::sin(i * 0.1));
        crusher.process(coarse.data(), 256);
        for (int i = 0; i < 256; ++i)
            QVERIFY(qAbs(coarse[i * 2] * 4.0f - std::round(coarse[i * 2] * 4.0f)) < 1e-5f);
        crusher.configure(16.0, kRate / 4.0, kRate); // the rate divided by 4: samples are held
        crusher.reset();
        std::vector<float> held(64 * 2);
        for (int i = 0; i < 64; ++i)
            held[i * 2] = held[i * 2 + 1] = static_cast<float>(i) / 100.0f;
        crusher.process(held.data(), 64);
        for (int i = 0; i < 64; ++i)
            QVERIFY(qAbs(held[i * 2] - static_cast<float>(i / 4 * 4) / 100.0f) < 1e-6f);
    }

    void compressorEvensOutTheLevelAndLimiterStopsPeaks()
    {
        auto sine = [](double amplitude) {
            std::vector<float> data(kRate * 2);
            for (int i = 0; i < kRate; ++i)
                data[i * 2] = data[i * 2 + 1] = static_cast<float>(amplitude * std::sin(2.0 * 3.141592653589793 * 440.0 * i / kRate));
            return data;
        };
        auto peakOfSecondHalf = [](const std::vector<float> &data) {
            float peak = 0.0f;
            for (int i = kRate / 2; i < kRate; ++i)
                peak = std::max(peak, std::fabs(data[i * 2]));
            return peak;
        };
        Compressor compressor;
        compressor.configure(0.0, 4.0, 10.0, 100.0, 0.0, kRate);
        QVERIFY(!compressor.isActive());
        // Threshold -20 dB, ratio 4:1: a full-scale sound ends 20 dB above the threshold,
        // which becomes 5 dB: the output settles at -15 dBFS.
        compressor.configure(-20.0, 4.0, 10.0, 100.0, 0.0, kRate);
        std::vector<float> loud = sine(1.0);
        compressor.process(loud.data(), kRate);
        const double loudDb = 20.0 * std::log10(peakOfSecondHalf(loud));
        QVERIFY2(qAbs(loudDb + 15.0) < 1.0, qPrintable(QString::number(loudDb)));
        // Below the threshold nothing changes.
        std::vector<float> soft = sine(0.05); // -26 dBFS
        compressor.reset();
        compressor.process(soft.data(), kRate);
        QVERIFY(qAbs(peakOfSecondHalf(soft) - 0.05f) < 0.001f);
        // The make-up gain raises the result.
        compressor.configure(-20.0, 4.0, 10.0, 100.0, 6.0, kRate);
        compressor.reset();
        std::vector<float> made = sine(1.0);
        compressor.process(made.data(), kRate);
        QVERIFY(qAbs(20.0 * std::log10(peakOfSecondHalf(made)) + 9.0) < 1.0);

        Limiter limiter;
        limiter.configure(0.0, kRate);
        QVERIFY(!limiter.isActive());
        limiter.configure(-6.0, kRate);
        std::vector<float> peaks = sine(1.0);
        limiter.process(peaks.data(), kRate);
        float most = 0.0f;
        for (float v : peaks)
            most = std::max(most, std::fabs(v));
        QVERIFY2(most <= 0.5013f, qPrintable(QString::number(most))); // -6 dB, and never above
        QVERIFY(most > 0.45f);
    }

    void echoRepeatsTheSoundAndDiesAway()
    {
        Echo echo;
        echo.prepare(kRate);
        echo.configure(0.0, 0.1, 0.5);
        QVERIFY(!echo.isActive());
        echo.configure(1.0, 0.1, 0.5); // an echo every 0.1 s, half as loud each time
        std::vector<float> data(kRate * 2, 0.0f);
        data[0] = data[1] = 1.0f; // one click
        echo.process(data.data(), kRate);
        const int step = kRate / 10;
        QCOMPARE(data[0], 1.0f);
        QVERIFY(qAbs(data[step * 2] - 1.0f) < 1e-6f);        // first echo: as loud as the sound
        QVERIFY(qAbs(data[step * 4] - 0.5f) < 1e-6f);        // second echo: half
        QVERIFY(qAbs(data[step * 6] - 0.25f) < 1e-6f);       // third echo: a quarter
        QCOMPARE(data[step * 2 + 2], 0.0f);                  // nothing between the echoes
        // A new playback must not hear the echoes of the previous one.
        echo.reset();
        std::vector<float> silence(kRate, 0.0f);
        echo.process(silence.data(), kRate / 2);
        for (float v : silence)
            QCOMPARE(v, 0.0f);
    }

    void highPassAndLowPassCutTheirSide()
    {
        auto level = [](double highPass, double lowPass, double frequency) {
            Filters filters;
            filters.configure(highPass, lowPass, kRate);
            std::vector<float> data(kRate * 2);
            for (int i = 0; i < kRate; ++i)
                data[i * 2] = data[i * 2 + 1] = 0.1f * static_cast<float>(std::sin(2.0 * 3.141592653589793 * frequency * i / kRate));
            filters.process(data.data(), kRate);
            float peak = 0.0f;
            for (int i = kRate / 2; i < kRate; ++i)
                peak = std::max(peak, std::fabs(data[i * 2]));
            return 20.0 * std::log10(peak / 0.1);
        };
        QVERIFY(!Filters().isActive());
        QVERIFY(qAbs(level(0.0, 0.0, 1000.0)) < 0.01); // off: untouched
        // High-pass at 1 kHz: the octave below is cut by about 24 dB, the octaves above are kept.
        QVERIFY(level(1000.0, 0.0, 500.0) < -18.0);
        QVERIFY(level(1000.0, 0.0, 100.0) < -50.0);
        QVERIFY(qAbs(level(1000.0, 0.0, 4000.0)) < 0.5);
        // Low-pass at 1 kHz: the other way round.
        QVERIFY(level(0.0, 1000.0, 2000.0) < -18.0);
        QVERIFY(level(0.0, 1000.0, 8000.0) < -50.0);
        QVERIFY(qAbs(level(0.0, 1000.0, 250.0)) < 0.5);
        // Both: a band.
        QVERIFY(qAbs(level(300.0, 3000.0, 1000.0)) < 1.0);
        QVERIFY(level(300.0, 3000.0, 50.0) < -30.0);
    }

    void reverbAddsATail()
    {
        Reverb reverb;
        reverb.prepare(kRate);
        reverb.configure(0.0, 0.5, 0.5);
        QVERIFY(!reverb.isActive());
        reverb.configure(0.5, 0.8, 0.3);
        QVERIFY(reverb.isActive());
        // An impulse followed by silence: the reverb keeps sounding.
        std::vector<float> data(kRate * 2, 0.0f);
        data[0] = data[1] = 1.0f;
        reverb.process(data.data(), kRate);
        float tail = 0.0f;
        for (int i = kRate / 4; i < kRate / 2; ++i)
            tail = std::max(tail, std::fabs(data[i * 2]));
        QVERIFY(tail > 1e-4f);
        QVERIFY(tail < 0.5f);
        reverb.reset();
        std::fill(data.begin(), data.end(), 0.0f);
        reverb.process(data.data(), kRate);
        QCOMPARE(*std::max_element(data.begin(), data.end()), 0.0f);
    }

    void speedChanges()
    {
        auto playTime = [&](const Effects &effects) {
            Driver d;
            auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
            voice->setEffects(effects);
            d.engine.addVoice(voice);
            QTest::qWait(50);
            voice->play();
            if (!d.runUntil([&] { return voice->isPlaying(); }))
                return -1.0;
            int blocks = 0;
            while (voice->isActive() && blocks < 1000) {
                d.engine.process(d.buffer.data(), 480);
                std::this_thread::sleep_for(std::chrono::microseconds(300));
                ++blocks;
            }
            return blocks * 480.0 / kRate;
        };
        Effects faster;
        faster.tempo = 100.0;
        const double fast = playTime(faster);
        QVERIFY2(qAbs(fast - 0.5) < 0.08, qPrintable(QString::number(fast)));
        Effects slower;
        slower.rate = -50.0;
        const double slow = playTime(slower);
        QVERIFY2(qAbs(slow - 2.0) < 0.15, qPrintable(QString::number(slow)));
        Effects higher;
        higher.pitch = 7.0;
        const double same = playTime(higher);
        QVERIFY2(qAbs(same - 1.0) < 0.1, qPrintable(QString::number(same)));

        // Remaining time is real time.
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setEffects(faster);
        d.engine.addVoice(voice);
        QTest::qWait(50);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.1);
        QVERIFY2(qAbs(voice->remaining() - 0.4) < 0.06, qPrintable(QString::number(voice->remaining())));
    }

    void aSpeedChangeReachesASoundThatWasAlreadyBuffered()
    {
        Driver d;
        const QString longSound = m_dir.filePath(QStringLiteral("four.wav"));
        QVERIFY(test::writeSineWav(longSound, 4.0));
        auto voice = std::make_shared<Voice>(longSound.toStdString(), kRate);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.3); // primed at the normal speed
        Effects faster;
        faster.tempo = 100.0;
        voice->setEffects(faster);
        d.run(0.3);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        // Twice as fast: two seconds of sound, not two seconds and a third.
        long sounding = 0;
        int blocks = 0;
        while (voice->isActive() && blocks < 20000) {
            d.engine.process(d.buffer.data(), 480);
            for (int i = 0; i < 480; ++i)
                sounding += std::fabs(d.buffer[i * 2]) > 1e-6f || std::fabs(d.buffer[i * 2 + 1]) > 1e-6f;
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            ++blocks;
        }
        const double seconds = static_cast<double>(sounding) / kRate;
        QVERIFY2(qAbs(seconds - 2.0) < 0.12, qPrintable(QString::number(seconds)));
    }

    void aPressRightAfterAPitchChangeUsesTheNewPitch()
    {
        // The pitch varies at each press: it is set, then the button is played at once.
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        d.run(0.3); // primed at the normal pitch
        Effects higher;
        higher.pitch = 12.0; // an octave: 880 Hz instead of 440 Hz
        voice->setEffects(higher);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        const std::vector<float> samples = d.collect(0.3);
        int crossings = 0;
        for (size_t i = 1; i < samples.size() / 2; ++i)
            crossings += (samples[(i - 1) * 2] < 0.0f) != (samples[i * 2] < 0.0f);
        // 0.3 s of 880 Hz is about 528 zero crossings, of 440 Hz about 264.
        QVERIFY2(crossings > 420, qPrintable(QString::number(crossings)));
    }

    void theSpectrumPutsASineInItsBand()
    {
        Spectrum spectrum(24, kRate);
        std::vector<float> samples(Spectrum::kSize);
        std::vector<float> levels;
        spectrum.analyse(samples.data(), levels); // silence
        QCOMPARE(int(levels.size()), 24);
        for (float level : levels)
            QCOMPARE(level, 0.0f);
        for (int i = 0; i < Spectrum::kSize; ++i)
            samples[size_t(i)] = 0.5f * std::sin(2.0f * 3.14159265f * 1000.0f * float(i) / kRate);
        spectrum.analyse(samples.data(), levels);
        const int loudest = int(std::max_element(levels.begin(), levels.end()) - levels.begin());
        // 1 kHz on a scale from 40 Hz to 16 kHz in 24 bands is about band 13.
        QVERIFY2(loudest >= 11 && loudest <= 14, qPrintable(QString::number(loudest)));
        QVERIFY(levels[size_t(loudest)] > 0.8f);
        QVERIFY(levels[2] < 0.5f);  // far below
        QVERIFY(levels[22] < 0.5f); // far above
        // A louder sound moves the bars up.
        for (float &x : samples)
            x *= 0.1f;
        std::vector<float> quiet;
        spectrum.analyse(samples.data(), quiet);
        QVERIFY(quiet[size_t(loudest)] < levels[size_t(loudest)]);
    }

    void theEngineKeepsTheLastFramesForTheSpectrum()
    {
        Driver d;
        std::vector<float> recent(Spectrum::kSize, 1.0f);
        d.engine.recentOutput(recent.data(), Spectrum::kSize);
        for (float x : recent)
            QCOMPARE(x, 0.0f); // nothing played yet
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        d.engine.addVoice(voice);
        QVERIFY(d.runUntil([&] { return voice->isLoaded(); }));
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        QVERIFY(d.run(0.3) > 0.2f);
        d.engine.recentOutput(recent.data(), Spectrum::kSize);
        float peak = 0.0f;
        for (float x : recent)
            peak = std::max(peak, std::fabs(x));
        QVERIFY(peak > 0.2f);
        // After the end only silence is left in the last frames.
        QVERIFY(d.runUntil([&] { return !voice->isActive(); }, 3.0));
        d.run(0.2);
        d.engine.recentOutput(recent.data(), Spectrum::kSize);
        for (float x : recent)
            QCOMPARE(x, 0.0f);
    }

    void theEngineSaysWhenItHasNoPlaceLeft()
    {
        Engine engine;
        std::vector<std::shared_ptr<Voice>> voices;
        for (int i = 0; i < Engine::kMaxVoices; ++i) {
            voices.push_back(std::make_shared<Voice>("/nonexistent/sound.wav", kRate));
            QVERIFY(engine.addVoice(voices.back()));
        }
        auto extra = std::make_shared<Voice>("/nonexistent/sound.wav", kRate);
        QVERIFY(!engine.addVoice(extra));
        QVERIFY(engine.addVoice(voices.front())); // already there
        engine.removeVoice(voices.back());
        QVERIFY(engine.addVoice(extra)); // a place was freed
    }

    void effectsAreAppliedLive()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        voice->setGain(0.1f); // keep the boosted signal below clipping
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        const float before = d.run(0.1);
        Effects effects;
        effects.eq[2] = 12.0; // 400 Hz band, close to the 440 Hz test tone
        voice->setEffects(effects);
        d.run(0.05);
        const float after = d.run(0.1);
        QVERIFY2(after > before * 2.5f, qPrintable(QStringLiteral("%1 -> %2").arg(before).arg(after)));
    }

    void auxiliaryCopyIgnoresTheMasterVolume()
    {
        Driver d;
        d.engine.enableAuxBuffer(true);
        d.engine.setMasterGain(0.25f);
        d.engine.setAuxGain(1.0f);
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        // Waiting for the voice can take longer than the copy buffer holds (half a second of
        // audio, which is quick when driven by hand): start the copy afresh, so that it holds
        // what the voice plays and not the silence before it.
        d.engine.enableAuxBuffer(false);
        d.engine.enableAuxBuffer(true);
        // What it held is thrown away by the next read: until then there may be no room.
        std::vector<float> aux(480 * 2);
        d.engine.pullAux(aux.data(), 480);
        const float mainPeak = d.run(0.2);
        float auxPeak = 0.0f;
        for (int i = 0; i < 10; ++i) {
            d.engine.pullAux(aux.data(), 480);
            for (float s : aux)
                auxPeak = std::max(auxPeak, std::fabs(s));
        }
        QVERIFY2(qAbs(mainPeak - 0.125f) < 0.01f, qPrintable(QString::number(mainPeak)));
        QVERIFY2(qAbs(auxPeak - 0.5f) < 0.02f, qPrintable(QString::number(auxPeak)));
        // The buffer never grows without bound when the aux side is slower.
        d.run(1.0);
        d.engine.pullAux(aux.data(), 480);
        d.engine.enableAuxBuffer(false);
    }

    void aMissingOutputFallsBackToTheMainOne()
    {
        Driver d;
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        voice->setOutputs((1u << 0) | (1u << 1));
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        // Output 2 is not set up: its sounds go to the main one, and only once.
        const float both = d.run(0.1);
        QVERIFY2(std::abs(both - 0.5f) < 0.02f, qPrintable(QString::number(both)));
        voice->setOutputs(1u << 1);
        d.run(0.05);
        QVERIFY(d.run(0.1) > 0.4f);
        // What is meant for the headphones is never heard elsewhere.
        voice->setOutputs(1u << Engine::kPreListen);
        d.run(0.05);
        QCOMPARE(d.run(0.1), 0.0f);
    }

    void anOutputCanBeHeldBack()
    {
        Driver d;
        d.engine.setOutputDelay(Engine::kMainOutput, 200);
        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->isPlaying(); }));
        d.run(0.4);
        // The sound leaves the main output (for the headphones, which are not set up): what
        // was already on its way is still heard for the time of the delay.
        voice->setOutputs(1u << Engine::kPreListen);
        const std::vector<float> after = d.collect(0.4);
        QVERIFY(peakBetween(after, 0, 0.05, 0.18) > 0.4f);
        QCOMPARE(peakBetween(after, 0, 0.23, 0.4), 0.0f);
        // And it comes back that much later.
        voice->setOutputs(1u << Engine::kMainOutput);
        const std::vector<float> back = d.collect(0.4);
        QCOMPARE(peakBetween(back, 0, 0.0, 0.18), 0.0f);
        QVERIFY(peakBetween(back, 0, 0.23, 0.4) > 0.4f);
    }

    void outputsOnTheirOwnDevice()
    {
        Engine engine;
        Engine::OutputConfigs configs;
        configs[1].device = "Backstage";
        configs[2].device = "Monitors";
        configs[2].fallback = false;
        configs[Engine::kPreListen].device = "Headphones";
        engine.setOutputs(configs);
        QVERIFY(!engine.isOutputReady(1));
        engine.start(std::string()); // silent devices, which run in real time
        for (int output : {1, 2, Engine::kPreListen})
            QVERIFY(engine.isOutputReady(output));
        QVERIFY(engine.isOutputConfigured(1) && !engine.isOutputConfigured(3));

        auto voice = std::make_shared<Voice>(m_oneSecond.toStdString(), kRate);
        voice->setLoop(true);
        voice->setOutputs(1u << 1);
        engine.addVoice(voice);
        voice->play();
        auto peakOf = [&](int output, int ms = 150) {
            float l = 0.0f;
            float r = 0.0f;
            QTest::qWait(60);
            engine.takePeak(output, l, r);
            QTest::qWait(ms);
            engine.takePeak(output, l, r);
            return std::max(l, r);
        };
        QTRY_VERIFY(voice->isPlaying());
        QVERIFY(peakOf(1) > 0.4f);
        QCOMPARE(peakOf(0), 0.0f);
        QCOMPARE(peakOf(2), 0.0f);
        engine.setOutputGain(1, 0.5f);
        QVERIFY(std::abs(peakOf(1) - 0.25f) < 0.02f);
        engine.setOutputGain(1, 1.0f);
        engine.setOutputLimiter(1, -12.0f);
        QVERIFY(peakOf(1) < 0.26f);
        engine.setOutputLimiter(1, 0.0f);

        // Its device is unplugged: the sound is heard on the main output, then goes back.
        engine.simulateUnplugged("Backstage", true);
        engine.maintainOutputs(true);
        QVERIFY(!engine.isOutputReady(1));
        QVERIFY(peakOf(0) > 0.4f);
        engine.simulateUnplugged("Backstage", false);
        engine.maintainOutputs(false);
        QVERIFY(!engine.isOutputReady(1)); // only when asked to look for devices
        engine.maintainOutputs(true);
        QVERIFY(engine.isOutputReady(1));
        QCOMPARE(peakOf(0), 0.0f);

        // An output without fallback, and the headphones, just go quiet.
        for (int output : {2, Engine::kPreListen}) {
            engine.simulateUnplugged(output == 2 ? "Monitors" : "Headphones", true);
            engine.maintainOutputs(true);
            voice->setOutputs(1u << output);
            QVERIFY(!engine.isOutputReady(output));
            QCOMPARE(peakOf(0), 0.0f);
        }
    }

    void aFeedFollowsADeviceOfAnotherSpeed()
    {
        // The other device runs 0.05 % faster or slower for ten minutes: without a correction
        // the buffer would run dry, or overflow, several times.
        for (const double speed : {1.0005, 0.9995}) {
            OutputFeed feed;
            feed.enable(true, kRate);
            std::vector<float> block(480 * 2);
            double phase = 0.0;
            double due = 0.0;
            float last = 0.0f;
            float biggestStep = 0.0f;
            int silentBlocks = 0;
            for (int i = 0; i < 60000; ++i) {
                for (size_t f = 0; f < 480; ++f) {
                    phase += 2.0 * 3.14159265358979 * 200.0 / kRate;
                    block[f * 2] = block[f * 2 + 1] = static_cast<float>(0.5 * std::sin(phase));
                }
                feed.noteBurst(480);
                feed.push(block.data(), 480);
                for (due += speed; due >= 1.0; due -= 1.0) {
                    feed.pull(block.data(), 480);
                    float peak = 0.0f;
                    for (size_t f = 0; f < 480; ++f) {
                        if (i > 20)
                            biggestStep = std::max(biggestStep, std::fabs(block[f * 2] - last));
                        last = block[f * 2];
                        peak = std::max(peak, std::fabs(last));
                    }
                    if (i > 20 && peak < 0.4f)
                        ++silentBlocks;
                }
            }
            QCOMPARE(silentBlocks, 0);
            // A 200 Hz sine at half level moves by 0.0131 between two frames: no jump, no click.
            QVERIFY2(biggestStep < 0.014f, qPrintable(QString::number(biggestStep)));
        }
    }

    void reportsErrors()
    {
        Driver d;
        auto voice = std::make_shared<Voice>("/no/such/file.mp3", kRate);
        d.engine.addVoice(voice);
        voice->play();
        QVERIFY(d.runUntil([&] { return voice->hasError(); }));
        QVERIFY(!voice->isActive());
        QVERIFY(!voice->errorMessage().empty());
    }
};

QTEST_GUILESS_MAIN(TestAudio)
#include "tst_audio.moc"
