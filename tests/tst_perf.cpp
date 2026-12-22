// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

// Performance checks: how long the pieces that matter for latency and smoothness take.
// The limits are generous (they must hold on a slow CI machine) but they catch a change
// that makes a path ten times slower. Measured values are printed with qInfo.

#include "TestUtils.h"
#include "audio/Engine.h"
#include "app/Player.h"
#include "audio/Voice.h"
#include "model/Palette.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"

#include <QApplication>
#include <QDir>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <chrono>
#include <memory>
#include <vector>

#ifdef Q_OS_WIN
#include <windows.h>
#else
#include <sys/resource.h>
#endif

using namespace ojp;

namespace {

constexpr int kRate = Engine::kSampleRate;
QTemporaryDir *g_home = nullptr;

using Clock = std::chrono::steady_clock;

double microseconds(Clock::time_point from, Clock::time_point to)
{
    return std::chrono::duration<double, std::micro>(to - from).count();
}

// CPU time used by the whole process, in milliseconds. (std::clock() gives the elapsed time
// with the Windows runtime, which would make a sleeping process look busy.)
double processCpuMs()
{
#ifdef Q_OS_WIN
    FILETIME created, exited, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        return 0.0;
    auto ms = [](const FILETIME &t) {
        return static_cast<double>((static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime) / 1e4;
    };
    return ms(kernel) + ms(user);
#else
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    auto ms = [](const timeval &t) { return 1000.0 * t.tv_sec + t.tv_usec / 1000.0; };
    return ms(usage.ru_utime) + ms(usage.ru_stime);
#endif
}

QString soundPath()
{
    const QString path = g_home->filePath(QStringLiteral("perf.wav"));
    if (!QFile::exists(path))
        test::writeSineWav(path, 4.0);
    return path;
}

// An effects chain with everything switched on.
Effects everything()
{
    Effects e;
    for (double &gain : e.eq)
        gain = 3.0;
    e.highPass = 80.0;
    e.lowPass = 12000.0;
    e.compThreshold = -18.0;
    e.limitCeiling = -3.0;
    e.distortion = 20.0;
    e.crushBits = 10.0;
    e.crushRate = 12000.0;
    e.reverbMix = 30.0;
    e.echoMix = 30.0;
    e.width = 150.0;
    return e;
}

} // namespace

class TestPerf : public QObject {
    Q_OBJECT

    // Waits until the voice is decoded and primed, as the engine would be running.
    static void prime(Engine &engine, const std::shared_ptr<Voice> &voice)
    {
        std::vector<float> block(256 * 2);
        for (int i = 0; i < 2000 && !voice->isLoaded(); ++i) {
            engine.process(block.data(), 256);
            QTest::qWait(1);
        }
        QVERIFY(voice->isLoaded());
        QTest::qWait(100); // the decoding thread fills the buffer
    }

private slots:
    // First of the tests, so that the memory it measures is not memory that others freed.
    void aReadyVoiceDoesNotHoldMuchMemory()
    {
#ifdef Q_OS_LINUX
        // A project keeps a voice for every filled button, a hundred or more: the echo and the
        // reverb must only take their memory when an effect uses them.
        auto residentKb = [] {
            QFile f(QStringLiteral("/proc/self/statm"));
            return f.open(QIODevice::ReadOnly) ? f.readAll().split(' ')[1].toLong() * 4 : 0L;
        };
        Engine engine;
        const long before = residentKb();
        std::vector<std::shared_ptr<Voice>> voices;
        for (int i = 0; i < 100; ++i) {
            voices.push_back(std::make_shared<Voice>(soundPath().toStdString(), kRate));
            engine.addVoice(voices.back());
        }
        for (const auto &voice : voices)
            prime(engine, voice);
        const long perVoice = (residentKb() - before) / 100;
        qInfo("a ready voice holds %ld KB", perVoice);
        QVERIFY2(perVoice < 1100, "a ready voice holds more than 1.1 MB");
#else
        QSKIP("Memory is only measured on Linux");
#endif
    }

    void aPressReachesTheOutputInTheNextBlock()
    {
        Engine engine;
        auto voice = std::make_shared<Voice>(soundPath().toStdString(), kRate);
        engine.addVoice(voice);
        prime(engine, voice);

        // play() is what a button press does on the audio side.
        std::vector<double> calls;
        std::vector<int> firstSound;
        for (int round = 0; round < 20; ++round) {
            voice->stop();
            std::vector<float> block(128 * 2);
            for (int i = 0; i < 400 && voice->isActive(); ++i)
                engine.process(block.data(), 128);
            // The audio callback acknowledges the rewind, then the sound is primed again.
            for (int i = 0; i < 100; ++i) {
                engine.process(block.data(), 128);
                QTest::qWait(2);
            }
            const auto before = Clock::now();
            voice->play();
            calls.push_back(microseconds(before, Clock::now()));
            engine.process(block.data(), 128);
            int first = -1;
            for (int i = 0; i < 128 && first < 0; ++i) {
                if (std::fabs(block[static_cast<size_t>(i) * 2]) > 0.001f)
                    first = i;
            }
            firstSound.push_back(first);
        }
        std::sort(calls.begin(), calls.end());
        qInfo("play(): median %.1f us, worst %.1f us", calls[calls.size() / 2], calls.back());
        QVERIFY2(calls.back() < 5000.0, "play() took more than 5 ms");
        // The sound is in the very first block that follows (a 440 Hz sine starts at zero).
        for (int first : firstSound)
            QVERIFY2(first >= 0 && first < 100, qPrintable(QStringLiteral("first sound at %1").arg(first)));
    }

    void aSoundCanBePlayedAgainRightAfterItsEnd()
    {
        // The decoding thread of an idle voice sleeps for a long time: it must not sleep
        // through the rewind that follows the end of a sound.
        const QString shortSound = g_home->filePath(QStringLiteral("short.wav"));
        QVERIFY(test::writeSineWav(shortSound, 0.3));
        Engine engine;
        auto voice = std::make_shared<Voice>(shortSound.toStdString(), kRate);
        engine.addVoice(voice);
        prime(engine, voice);
        std::vector<float> block(128 * 2);
        for (int round = 0; round < 3; ++round) {
            voice->play();
            for (int i = 0; i < 600 && voice->isActive(); ++i)
                engine.process(block.data(), 128);
            QVERIFY(!voice->isActive());
            // Back at the start and primed within a few blocks of audio, not a long sleep.
            const auto from = Clock::now();
            bool ready = false;
            while (microseconds(from, Clock::now()) < 150000.0 && !ready) {
                engine.process(block.data(), 128);
                voice->play();
                ready = voice->isPlaying();
                if (!ready)
                    QTest::qWait(1);
            }
            QVERIFY2(ready, "the sound was not ready again within 150 ms of its end");
            voice->stop();
            for (int i = 0; i < 200; ++i) {
                engine.process(block.data(), 128);
                QTest::qWait(1);
            }
        }
    }

    void aBigLibrarySavesAndLoadsQuickly()
    {
        // The library is written on the main thread after every change (400 ms later).
        Library library;
        for (int p = 0; p < 30; ++p) {
            Palette palette = Palette::create(QStringLiteral("Palette %1").arg(p + 1));
            palette.setGrid(12, 10);
            for (int slot = 0; slot < palette.size(); ++slot) {
                palette.jingles[slot].path = QStringLiteral("/home/someone/sounds/effects/ambiences/file %1.wav").arg(slot);
                palette.jingles[slot].label = QStringLiteral("Sound %1").arg(slot + 1);
                palette.jingles[slot].effects.reverbMix = 20.0;
            }
            library.palettes.append(palette);
        }
        const QString file = g_home->filePath(QStringLiteral("big-library.json"));
        const auto beforeSave = Clock::now();
        QVERIFY(library.save(file));
        const double saveMs = microseconds(beforeSave, Clock::now()) / 1000.0;
        Library back;
        const auto beforeLoad = Clock::now();
        QVERIFY(back.load(file));
        const double loadMs = microseconds(beforeLoad, Clock::now()) / 1000.0;
        qInfo("3600 buttons: save %.1f ms, load %.1f ms", saveMs, loadMs);
        QCOMPARE(back.palettes.size(), 30);
        QVERIFY2(saveMs < 250.0, "saving the library takes more than 250 ms");
        QVERIFY2(loadMs < 250.0, "loading the library takes more than 250 ms");
    }

    void switchingToABigPaletteDoesNotFreezeTheWindow()
    {
        Library library;
        for (int p = 0; p < 2; ++p) {
            Palette palette = Palette::create(QStringLiteral("Palette %1").arg(p + 1));
            palette.setGrid(12, 10);
            for (int slot = 0; slot < palette.size(); ++slot)
                palette.jingles[slot].path = soundPath();
            library.palettes.append(palette);
        }
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        std::vector<double> times;
        for (int round = 0; round < 6; ++round) {
            const auto before = Clock::now();
            player.setPalette(library.palettes[round % 2]);
            times.push_back(microseconds(before, Clock::now()) / 1000.0);
            QTest::qWait(300); // the old sounds are released, the new ones load
        }
        // They are all ready to play a moment later, even if they load a few at a time.
        const auto loadStart = Clock::now();
        auto allReady = [&] {
            for (int slot = 0; slot < 120; ++slot) {
                if (player.slotInfo(slot).state != Player::SlotState::Ready)
                    return false;
            }
            return true;
        };
        while (!allReady() && microseconds(loadStart, Clock::now()) < 5e6)
            QTest::qWait(20);
        QVERIFY2(allReady(), "the 120 sounds are not all ready after 5 s");
        qInfo("all 120 sounds ready %.0f ms after the last switch", microseconds(loadStart, Clock::now()) / 1000.0);
        std::sort(times.begin(), times.end());
        qInfo("switching to a palette of 120 sounds: median %.1f ms, worst %.1f ms", times[times.size() / 2], times.back());
        QVERIFY2(times.back() < 150.0, "switching palettes blocks the window for more than 150 ms");
    }

    void renderingTheVoicesLeavesPlentyOfTime()
    {
        constexpr unsigned kFrames = 256; // 5.3 ms: a typical low-latency buffer
        const double budgetUs = kFrames * 1e6 / kRate;
        for (bool withEffects : {false, true}) {
            Engine engine;
            std::vector<std::shared_ptr<Voice>> voices;
            const int count = withEffects ? 4 : 48; // four voices with the whole chain is already a lot
            for (int i = 0; i < count; ++i) {
                auto voice = std::make_shared<Voice>(soundPath().toStdString(), kRate);
                voice->setLoop(true);
                voice->setGain(0.05f);
                if (withEffects)
                    voice->setEffects(everything());
                engine.addVoice(voice);
                voices.push_back(voice);
            }
            for (const auto &voice : voices)
                prime(engine, voice);
            for (const auto &voice : voices)
                voice->play();
            std::vector<float> block(kFrames * 2);
            for (int i = 0; i < 20; ++i) { // warm up, effects settings are applied
                engine.process(block.data(), kFrames);
                QTest::qWait(2);
            }
            std::vector<double> times;
            for (int i = 0; i < 300; ++i) {
                const auto before = Clock::now();
                engine.process(block.data(), kFrames);
                times.push_back(microseconds(before, Clock::now()));
                if (i % 20 == 0)
                    QTest::qWait(1); // let the decoding threads keep up
            }
            std::sort(times.begin(), times.end());
            const double median = times[times.size() / 2];
            const double worst = times.back();
            qInfo("%d voices%s: median %.0f us, worst %.0f us, budget %.0f us per block", count,
                  withEffects ? " with every effect" : "", median, worst, budgetUs);
            // Without effects a quarter of the buffer is plenty; with the whole chain on four
            // voices, three quarters: a slow machine must still never miss a buffer.
            const double limit = withEffects ? 0.75 : 0.25;
            QVERIFY2(median < budgetUs * limit, "rendering takes too large a part of the audio buffer");
            for (const auto &voice : voices)
                voice->stop();
        }
    }

    void aBigProjectKeepsTheWindowLight()
    {
        // 30 palettes of 12 x 10 buttons; a few buttons of the other palettes are in groups,
        // so that the player keeps them ready, as in a real show.
        Library library;
        const Group group = library.addGroup(QStringLiteral("Hot"));
        for (int p = 0; p < 30; ++p) {
            Palette palette = Palette::create(QStringLiteral("Palette %1").arg(p + 1));
            palette.setGrid(12, 10);
            for (int slot = 0; slot < palette.size(); ++slot) {
                palette.jingles[slot].path = soundPath();
                palette.jingles[slot].label = QStringLiteral("Sound %1").arg(slot + 1);
                if (p > 0 && slot < 3)
                    palette.jingles[slot].groupId = group.id;
            }
            library.palettes.append(palette);
        }
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));

        // Progress marks: if a slow machine hangs here, the log says where.
        qInfo("big project: library saved, opening the window");
        Settings settings;
        // Another test may have left a last project behind (macOS shares its settings between
        // the programs): the window would ask about it in a dialog nobody closes.
        settings.setLastProject(QString());
        MainWindow window(settings);
        qInfo("big project: window built");
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        qInfo("big project: window shown, waiting for the sounds");
        QTest::qWait(5000); // the sounds are loaded in the background
        qInfo("big project: measuring");

        int ticks = 0;
        const QMetaObject::Connection connection =
            connect(&window.player(), &Player::tick, this, [&ticks] { ++ticks; });
        const double cpuBefore = processCpuMs();
        const auto wallBefore = Clock::now();
        QTest::qWait(2000);
        const double cpuMs = processCpuMs() - cpuBefore;
        const double wallMs = microseconds(wallBefore, Clock::now()) / 1000.0;
        disconnect(connection);
        QVERIFY(ticks > 10);
        const double perTick = cpuMs / ticks;
        qInfo("idle, 120 buttons and 30 palettes: %.2f ms of CPU per tick (%d ticks in %.0f ms, %.1f %% of one core)",
              perTick, ticks, wallMs, 100.0 * cpuMs / wallMs);
        // A tick comes every 25 ms; the window must not use more than a fifth of it.
        QVERIFY2(perTick < 5.0, "a tick of the window takes more than 5 ms");
    }
};

int main(int argc, char **argv)
{
    QTemporaryDir home;
    g_home = &home;
    qputenv("XDG_DATA_HOME", QDir(home.path()).filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CONFIG_HOME", QDir(home.path()).filePath(QStringLiteral("config")).toUtf8());
    qputenv("OJP_NULL_AUDIO", "1");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    // macOS and Windows ignore XDG_CONFIG_HOME: keep the settings in the temporary folder too.
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir(home.path()).filePath(QStringLiteral("config")));
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    TestPerf test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_perf.moc"
