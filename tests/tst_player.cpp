// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "app/Player.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace ojp;

class TestPlayer : public QObject {
    Q_OBJECT
private:
    QTemporaryDir m_dir;
    QString m_long;
    QString m_short;
    Palette m_palette;

    bool waitFor(const std::function<bool()> &condition, int timeoutMs = 3000)
    {
        return QTest::qWaitFor(condition, timeoutMs);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        m_long = m_dir.filePath(QStringLiteral("long.wav"));
        m_short = m_dir.filePath(QStringLiteral("short.wav"));
        QVERIFY(test::writeSineWav(m_long, 4.0));
        QVERIFY(test::writeSineWav(m_short, 0.4));
        m_palette = Palette::create(QStringLiteral("Test"));
        m_palette.jingles[0].path = m_long;
        m_palette.jingles[1].path = m_long;
        m_palette.jingles[2].path = m_short;
        m_palette.jingles[3].path = m_dir.filePath(QStringLiteral("missing.wav"));
    }

    void slotStates()
    {
        Player player;
        player.startAudio(QString());
        QVERIFY(player.isSilentOutput());
        player.setPalette(m_palette);
        QCOMPARE(player.slotInfo(3).state, Player::SlotState::Missing);
        QCOMPARE(player.slotInfo(4).state, Player::SlotState::Empty);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QVERIFY(qAbs(player.slotInfo(0).duration - 4.0) < 0.01);
    }

    void pressStartsAndStops()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(waitFor([&] { return player.displayInfo().active; }));
        const Player::DisplayInfo info = player.displayInfo();
        QVERIFY(info.active);
        QCOMPARE(info.title, QStringLiteral("long"));
        QVERIFY(info.remaining > 3.0);
        // A second press stops the jingle (no auto repeat).
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
    }

    void autoRepeatRestarts()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        player.setAutoRepeat(true);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QTest::qWait(700);
        QVERIFY(player.slotInfo(0).position > 0.5);
        player.press(0);
        QVERIFY(waitFor([&] {
            const auto info = player.slotInfo(0);
            return info.state == Player::SlotState::Playing && info.position < 0.3;
        }));
    }

    void touchPlayStopsOnRelease()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        player.setTouchPlay(true);
        QVERIFY(!player.autoRepeat());
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Playing; }));
        player.release(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
    }

    void autoMixFadesTheOthers()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        player.setAutoMix(true);
        player.setFadeMilliseconds(300);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Playing; }));
        player.press(1);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Playing; }));
        QVERIFY(player.slotInfo(0).fadingOut);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }, 1500));
        QCOMPARE(player.slotInfo(1).state, Player::SlotState::Playing);
        QCOMPARE(player.displayInfo().title, QStringLiteral("long"));
    }

    void withoutAutoMixBothPlay()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(0);
        player.press(1);
        QTest::qWait(400);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Playing);
        QCOMPARE(player.slotInfo(1).state, Player::SlotState::Playing);
        player.stopAll();
        QVERIFY(waitFor([&] { return !player.isSlotActive(0) && !player.isSlotActive(1); }));
    }

    void pauseAndResume()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QTest::qWait(300);
        player.togglePause(0);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Paused);
        const double at = player.slotInfo(0).position;
        QTest::qWait(200);
        QCOMPARE(player.slotInfo(0).position, at);
        player.press(0); // pressing a paused button resumes it
        QVERIFY(waitFor([&] { return player.slotInfo(0).position > at; }));
    }

    void perButtonModes()
    {
        Player player;
        player.startAudio(QString());
        Palette palette = m_palette;
        palette.jingles[0].mode = PlayMode::AutoRepeat;
        palette.jingles[1].mode = PlayMode::Touch;
        player.setPalette(palette);
        player.setTouchPlay(true); // global mode is overridden by button 0
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));

        player.press(0);
        player.release(0); // not a touch button: keeps playing
        QTest::qWait(600);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Playing);
        player.press(0); // restarts
        QVERIFY(waitFor([&] { return player.slotInfo(0).position < 0.3; }));
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Playing);

        player.setTouchPlay(false);
        player.press(1);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Playing; }));
        player.release(1); // touch button: stops
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
    }

    void noStopIgnoresPressesAndAutoMix()
    {
        Player player;
        player.startAudio(QString());
        Palette palette = m_palette;
        palette.jingles[0].noStop = true;
        player.setPalette(palette);
        player.setAutoMix(true);
        player.setFadeMilliseconds(100);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Playing; }));
        player.press(0);
        player.press(1);
        QTest::qWait(400);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Playing);
        QVERIFY(!player.slotInfo(0).fadingOut);
        player.stopSlot(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
    }

    void hotJinglesSurvivePaletteChanges()
    {
        Player player;
        player.startAudio(QString());
        Palette hot = Library::hotPalette();
        hot.jingles[0].path = m_long;
        player.setHotJingles(hot);
        player.setPalette(m_palette);
        const int slot = Player::kFirstHotSlot;
        QCOMPARE(player.jingleAt(slot).path, m_long);
        QVERIFY(waitFor([&] { return player.slotInfo(slot).state == Player::SlotState::Ready; }));
        player.press(slot);
        QVERIFY(waitFor([&] { return player.slotInfo(slot).state == Player::SlotState::Playing; }));
        player.setPalette(Palette::create(QStringLiteral("Other")));
        QCOMPARE(player.slotInfo(slot).state, Player::SlotState::Playing);
        // Auto mix also applies to hot jingles.
        player.setPalette(m_palette);
        player.setAutoMix(true);
        player.setFadeMilliseconds(100);
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(slot).state == Player::SlotState::Ready; }));
    }

    void switchingPaletteKeepsSoundsOnAir()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Playing; }));
        Palette other = Palette::create(QStringLiteral("Other"));
        other.jingles[0].path = m_short;
        player.setPalette(other);
        QVERIFY(player.displayInfo().active); // still counting down the first jingle
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.setPalette(m_palette);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Playing);
    }

    void rowRemovedMovesSounds()
    {
        Player player;
        player.startAudio(QString());
        Palette palette = Palette::create(QStringLiteral("Rows"));
        palette.jingles[24].path = m_long; // row 4, first column
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(24).state == Player::SlotState::Ready; }));
        // Deleting the empty first row moves the button to number 18.
        QVERIFY(palette.removeRow(0));
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(18).state == Player::SlotState::Ready; }));
        QCOMPARE(player.slotInfo(24).state, Player::SlotState::Empty);
        QVERIFY(!player.isValidSlot(24));
        QVERIFY(player.isValidSlot(23));
    }

    void timeAnnounce()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        Player::AnnounceSettings settings;
        settings.minute = 59;
        settings.second = 55;
        settings.jingleDelay = 1;
        settings.signalPath = m_short;
        settings.jingle.path = m_short;
        player.setAnnounceSettings(settings);

        const QDateTime base(QDate(2026, 1, 1), QTime(10, 59, 50));
        player.setClockOverride(base);
        player.setAnnounceArmed(true);
        QCOMPARE(player.announceState(), Player::AnnounceState::Armed);
        QCOMPARE(player.nextAnnounce(), QDateTime(QDate(2026, 1, 1), QTime(10, 59, 55)));
        QTest::qWait(300); // let the sounds load

        player.setClockOverride(base.addSecs(5));
        QVERIFY(waitFor([&] { return player.announceState() == Player::AnnounceState::Signal; }));
        player.setClockOverride(base.addSecs(6));
        QVERIFY(waitFor([&] { return player.announceState() == Player::AnnounceState::Jingle; }));
        QVERIFY(waitFor([&] { return player.announceState() == Player::AnnounceState::Off; }));
    }

    void timeAnnounceEveryHourAndMissed()
    {
        Player player;
        player.startAudio(QString());
        Player::AnnounceSettings settings;
        settings.minute = 0;
        settings.second = 0;
        settings.signalPath = m_short;
        settings.everyHour = true;
        player.setAnnounceSettings(settings);
        player.setClockOverride(QDateTime(QDate(2026, 1, 1), QTime(23, 30, 0)));
        player.setAnnounceArmed(true);
        QCOMPARE(player.nextAnnounce(), QDateTime(QDate(2026, 1, 2), QTime(0, 0, 0)));
        // Waking up long after the planned time does not play a late signal.
        player.setClockOverride(QDateTime(QDate(2026, 1, 2), QTime(0, 10, 0)));
        QTest::qWait(100);
        QCOMPARE(player.announceState(), Player::AnnounceState::Armed);
        QCOMPARE(player.nextAnnounce(), QDateTime(QDate(2026, 1, 2), QTime(1, 0, 0)));
        player.setClockOverride(QDateTime(QDate(2026, 1, 2), QTime(1, 0, 1)));
        QVERIFY(waitFor([&] { return player.announceState() == Player::AnnounceState::Signal; }));
        QVERIFY(waitFor([&] { return player.announceState() == Player::AnnounceState::Armed; }));
        QCOMPARE(player.nextAnnounce(), QDateTime(QDate(2026, 1, 2), QTime(2, 0, 0)));
    }

    void streamFromLocalFileUrl()
    {
        Player player;
        player.startAudio(QString());
        player.playStream(QUrl::fromLocalFile(m_long).toString());
        QVERIFY(waitFor([&] { return player.streamState() == Player::StreamState::Playing; }, 5000));
        player.stopStream();
        QCOMPARE(player.streamState(), Player::StreamState::Stopped);
        player.playStream(QStringLiteral("http://127.0.0.1:9/none"));
        QVERIFY(waitFor([&] { return player.streamState() == Player::StreamState::Error; }, 15000));
        QVERIFY(!player.streamError().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPlayer)
#include "tst_player.moc"
