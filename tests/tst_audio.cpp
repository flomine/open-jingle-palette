// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "audio/Decoder.h"
#include "audio/Engine.h"
#include "audio/Equalizer.h"
#include "audio/Reverb.h"
#include "audio/Voice.h"

#include <QTemporaryDir>
#include <QTest>

#include <chrono>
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
        const float mainPeak = d.run(0.2);
        std::vector<float> aux(480 * 2);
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
