// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "audio/Decoder.h"
#include "audio/Engine.h"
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
