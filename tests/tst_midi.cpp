// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// A MIDI controller played against the whole program, through the MIDI service of
// the system. The controller is a virtual port, so no hardware is needed; the
// tests are skipped where the system cannot make one.

#include "TestUtils.h"
#include "app/DataFolder.h"
#include "app/MidiInput.h"
#include "model/MidiMap.h"
#include "model/Palette.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QTest>

#include <RtMidi.h>

#include <memory>

using namespace ojp;

class TestMidi : public QObject {
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    std::unique_ptr<RtMidiOut> m_controller;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<MainWindow> m_window;

    void send(std::vector<unsigned char> bytes) { m_controller->sendMessage(&bytes); }
    Player &player() { return m_window->player(); }
    bool playing(int slot) { return player().slotInfo(slot).state == Player::SlotState::Playing; }
    bool ready(int slot) { return player().slotInfo(slot).state == Player::SlotState::Ready; }

    static QString controllerPort()
    {
        for (const QString &name : MidiInput::ports()) {
            if (name.contains(QStringLiteral("OJP test pads")))
                return name;
        }
        return QString();
    }

private slots:
    void initTestCase()
    {
        try {
            m_controller = std::make_unique<RtMidiOut>(RtMidi::UNSPECIFIED, "OJP test");
            m_controller->openVirtualPort("OJP test pads");
        } catch (const RtMidiError &) {
            QSKIP("No MIDI service on this system");
        }
        for (int attempt = 0; attempt < 20 && controllerPort().isEmpty(); ++attempt)
            QTest::qWait(50);
        if (controllerPort().isEmpty())
            QSKIP("The virtual MIDI port is not visible on this system");

        DataFolder::use(m_dir.path());
        const QString sound = m_dir.filePath(QStringLiteral("tone.wav"));
        QVERIFY(test::writeSineWav(sound, 5.0));
        Library library;
        for (const char *name : {"First", "Second"}) {
            Palette palette = Palette::create(QLatin1String(name));
            palette.jingles[0].path = sound;
            palette.jingles[1].path = sound;
            library.palettes.append(palette);
        }
        library.hot.jingles[0].path = sound;
        QVERIFY(library.save(Settings::libraryFile()));

        MidiMap map;
        map.bind(*MidiMessage::parse({0x90, 36, 100}), QStringLiteral("button:1"));
        map.bind(*MidiMessage::parse({0x90, 37, 100}), QStringLiteral("button:2"));
        map.bind(*MidiMessage::parse({0x90, 38, 100}), QStringLiteral("hot:1"));
        map.bind(*MidiMessage::parse({0xB0, 20, 127}), QStringLiteral("stop-all"));
        map.bind(*MidiMessage::parse({0xB0, 21, 127}), QStringLiteral("next-palette"));
        m_settings = std::make_unique<Settings>();
        m_settings->setFeaturesAsked(true);
        m_settings->setMidiPort(controllerPort());
        m_settings->setMidiBindings(map.toJson());
        m_settings->setMidiProgramChange(true);
        m_window = std::make_unique<MainWindow>(*m_settings);
        m_window->show();
        QTRY_VERIFY(ready(0) && ready(1));
    }

    void cleanup()
    {
        if (m_window)
            player().stopAll();
    }

    void cleanupTestCase()
    {
        m_window.reset();
        DataFolder::use(QString());
    }

    void padsStartAndStopTheirButtons()
    {
        send({0x90, 36, 100});
        QTRY_VERIFY(playing(0));
        send({0x80, 36, 0}); // the release does not stop it
        QTest::qWait(200);
        QVERIFY(playing(0));
        send({0x90, 36, 100});
        QTRY_VERIFY(!playing(0));
    }

    void aPadPlaysAHotJingle()
    {
        send({0x90, 38, 100});
        QTRY_VERIFY(playing(Player::kFirstHotSlot));
    }

    void aControllerStopsEverything()
    {
        send({0x90, 36, 100});
        send({0x90, 37, 100});
        QTRY_VERIFY(playing(0) && playing(1));
        send({0xB0, 20, 127});
        QTRY_VERIFY(!playing(0) && !playing(1));
    }

    void paletteByControllerAndProgramChange()
    {
        const QString first = player().palette().name;
        send({0xB0, 21, 127});
        QTRY_COMPARE(player().palette().name, QStringLiteral("Second"));
        send({0xC0, 0});
        QTRY_COMPARE(player().palette().name, first);
        send({0xC0, 90}); // no such palette
        QTest::qWait(200);
        QCOMPARE(player().palette().name, first);
    }

    void unknownMessagesDoNothing()
    {
        send({0x90, 99, 100});
        send({0xB0, 99, 127});
        send({0xF8});           // clock
        send({0xE0, 0, 64});    // pitch bend
        send({0x90, 36});       // cut short
        QTest::qWait(300);
        QVERIFY(!playing(0) && !playing(1));
    }

    void aBurstOfPadsLosesNothing()
    {
        for (int i = 0; i < 101; ++i) // an odd number of presses leaves it playing
            send({0x90, 36, 100});
        QTest::qWait(500);
        QTRY_VERIFY(playing(0));
    }

    void unpluggingTheControllerDoesNotStopTheShow()
    {
        send({0x90, 36, 100});
        QTRY_VERIFY(playing(0));
        m_controller.reset();
        QTest::qWait(300);
        QVERIFY(playing(0));
        player().press(1);
        QTRY_VERIFY(playing(1));
    }
};

int main(int argc, char **argv)
{
    qputenv("OJP_NULL_AUDIO", "1");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    TestMidi test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_midi.moc"
