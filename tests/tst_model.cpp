// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "app/UpdateChecker.h"
#include "model/LegacyImport.h"
#include "model/MidiMap.h"
#include "model/Palette.h"

#include <cmath>
#include <QDir>
#include <QTemporaryDir>
#include <QTest>

using namespace ojp;

class TestModel : public QObject {
    Q_OBJECT
private slots:
    void displayName()
    {
        Jingle j;
        j.path = QStringLiteral("/music/Station_ID_long.mp3");
        QCOMPARE(j.displayName(), QStringLiteral("Station ID long"));
        j.path = QStringLiteral("C:\\Jingles\\Morning_show.wav");
        QCOMPARE(j.displayName(), QStringLiteral("Morning show"));
        j.path = QStringLiteral("http://radio.example.org:8000/live.mp3");
        QCOMPARE(j.displayName(), QStringLiteral("live"));
    }

    void volumePercentConversion()
    {
        // 100 % is the original level; the percent scale is the linear amplitude.
        QCOMPARE(std::lround(gainFromDb(0.0) * 100.0), 100L);
        QCOMPARE(std::lround(gainFromDb(dbFromGain(0.5)) * 100.0), 50L);
        QCOMPARE(std::lround(gainFromDb(-6.0) * 100.0), 50L);
        QCOMPARE(std::lround(gainFromDb(12.0) * 100.0), 398L);
        QCOMPARE(std::lround(gainFromDb(-40.0) * 100.0), 1L);
    }

    void jsonRoundTrip()
    {
        Library library;
        Palette a = Palette::create(QStringLiteral("Morning"));
        a.jingles[0].path = QStringLiteral("/a.wav");
        a.jingles[0].gainDb = -3.5;
        a.jingles[29].path = QStringLiteral("/b.ogg");
        a.jingles[29].loop = true;
        a.jingles[29].mode = PlayMode::Touch;
        a.jingles[29].noStop = true;
        a.jingles[29].startSeconds = 1.25;
        a.jingles[29].endSeconds = 4.5;
        a.jingles[29].effects.eq[1] = -3.0;
        a.jingles[29].effects.reverbMix = 30.0;
        a.jingles[29].effects.reverbRoom = 70.0;
        a.jingles[29].effects.tempo = 10.0;
        a.jingles[29].effects.pitch = -2.5;
        a.jingles[29].label = QStringLiteral("Big intro");
        a.jingles[29].color = QStringLiteral("#1565c0");
        library.palettes.append(a);
        library.palettes.append(Palette::create(QStringLiteral("Evening")));
        library.hot.jingles[3].path = QStringLiteral("/hot.wav");

        Library copy;
        QString error;
        QVERIFY2(copy.fromJson(library.toJson(), &error), qPrintable(error));
        QCOMPARE(copy.palettes.size(), 2);
        QCOMPARE(copy.palettes[0].id, a.id);
        QCOMPARE(copy.palettes[0].name, QStringLiteral("Morning"));
        QCOMPARE(copy.palettes[0].jingles[0], a.jingles[0]);
        QCOMPARE(copy.palettes[0].jingles[29], a.jingles[29]);
        QCOMPARE(copy.palettes[0].jingles[29].caption(), QStringLiteral("Big intro"));
        QCOMPARE(copy.palettes[0].jingles[0].caption(), QStringLiteral("a"));
        QVERIFY(copy.palettes[0].jingles[1].isEmpty());
        QCOMPARE(copy.hot.jingles[3].path, QStringLiteral("/hot.wav"));
        QCOMPARE(copy.hot.id, QStringLiteral("hot"));
    }

    void uniqueNames()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("Show")));
        QCOMPARE(library.uniqueName(QStringLiteral("show")), QStringLiteral("show (2)"));
        QCOMPARE(library.uniqueName(QStringLiteral("Other")), QStringLiteral("Other"));
    }

    void midiMessages()
    {
        auto on = MidiMessage::parse({0x92, 60, 100});
        QVERIFY(on);
        QCOMPARE(on->kind, MidiMessage::Kind::Note);
        QCOMPARE(on->channel, 2);
        QCOMPARE(on->number, 60);
        QVERIFY(on->pressed);
        QVERIFY(!MidiMessage::parse({0x92, 60, 0})->pressed); // note on with velocity 0
        QVERIFY(!MidiMessage::parse({0x82, 60, 64})->pressed);
        QVERIFY(MidiMessage::parse({0xB0, 7, 127})->pressed);
        QVERIFY(!MidiMessage::parse({0xB0, 7, 10})->pressed);
        QCOMPARE(MidiMessage::parse({0xC0, 4})->kind, MidiMessage::Kind::Program);
        QVERIFY(!MidiMessage::parse({0xF8}));
        QVERIFY(!MidiMessage::parse({}));

        MidiMap map;
        map.bind(*on, QStringLiteral("button:1"));
        QCOMPARE(map.actionFor(*on), QStringLiteral("button:1"));
        QCOMPARE(map.actionFor(*MidiMessage::parse({0x92, 60, 0})), QStringLiteral("button:1")); // release too
        QVERIFY(map.actionFor(*MidiMessage::parse({0x91, 60, 100})).isEmpty()); // other channel
        // Binding the same note elsewhere moves it.
        map.bind(*on, QStringLiteral("stop-all"));
        QVERIFY(!map.bindingFor(QStringLiteral("button:1")));
        map.bind(*MidiMessage::parse({0xB0, 20, 127}), QStringLiteral("hot:3"));
        MidiMap copy;
        copy.fromJson(map.toJson());
        QCOMPARE(copy.bindings().size(), 2);
        QCOMPARE(copy.actionFor(*MidiMessage::parse({0xB0, 20, 0})), QStringLiteral("hot:3"));
        QCOMPARE(MidiMap::allActions().size(), 50);
    }

    void versionComparison()
    {
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("v0.2.0"), QStringLiteral("0.1.0")), 1);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("0.1.0"), QStringLiteral("0.1")), 0);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("1.2.9"), QStringLiteral("1.2.10")), -1);
        QCOMPARE(UpdateChecker::compareVersions(QStringLiteral("v1.0.0-beta"), QStringLiteral("1.0.0")), 0);
    }

    void legacyImport()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDir(dir.path()).mkpath(QStringLiteral("Audio_Sample"));
        QVERIFY(test::writeSineWav(dir.filePath(QStringLiteral("Audio_Sample/Country Club.wav")), 0.1));
        QVERIFY(test::writeSineWav(dir.filePath(QStringLiteral("moved.wav")), 0.1));

        QFile ini(dir.filePath(QStringLiteral("palette.ini")));
        QVERIFY(ini.open(QIODevice::WriteOnly));
        ini.write("[Demo]\r\n"
                  "Path_0=audio_sample\\country club.wav\r\n"
                  "Volm_0=50\r\n"
                  "Loop_0=0\r\n"
                  "Path_2=D:\\Old\\Folder\\Moved.wav\r\n"
                  "Volm_2=100\r\n"
                  "Loop_2=255\r\n"
                  "Path_5=Z:\\nowhere\\gone.mp3\r\n"
                  "[Second show]\r\n"
                  "Path_29=http://example.org/stream\r\n");
        ini.close();

        const LegacyImportResult result = importLegacyPalettes(ini.fileName());
        QVERIFY2(result.error.isEmpty(), qPrintable(result.error));
        QCOMPARE(result.palettes.size(), 2);
        const Palette &demo = result.palettes[0];
        QCOMPARE(demo.name, QStringLiteral("Demo"));
        QCOMPARE(demo.jingles[0].path, dir.filePath(QStringLiteral("Audio_Sample/Country Club.wav")));
        QVERIFY(qAbs(demo.jingles[0].gainDb - -6.0) < 0.1);
        QVERIFY(!demo.jingles[0].loop);
        QCOMPARE(demo.jingles[2].path, dir.filePath(QStringLiteral("moved.wav")));
        QVERIFY(demo.jingles[2].loop);
        QCOMPARE(demo.jingles[2].gainDb, 0.0);
        QVERIFY(!demo.jingles[5].isEmpty());
        QCOMPARE(result.jingleCount, 4);
        QCOMPARE(result.missingCount, 1);
        QCOMPARE(result.palettes[1].jingles[29].path, QStringLiteral("http://example.org/stream"));
    }
};

QTEST_GUILESS_MAIN(TestModel)
#include "tst_model.moc"
