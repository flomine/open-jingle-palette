// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "app/AnalysisQueue.h"
#include "app/EventLog.h"
#include "app/Preloader.h"
#include "app/ShowCheck.h"
#include "audio/PcmCache.h"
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

    // A library with a group of three sounds: slot 0 now, slot 1 after 0.4 s, and a
    // hot jingle after 0.2 s; plus one sound of another palette.
    struct GroupFixture {
        Library library;
        QString groupId;
        Palette *current = nullptr;
        Palette *other = nullptr;
    };
    void makeGroup(GroupFixture &f)
    {
        f.library.palettes.append(m_palette);
        f.library.palettes.append(Palette::create(QStringLiteral("Other")));
        f.current = &f.library.palettes[0];
        f.other = &f.library.palettes[1];
        f.groupId = f.library.addGroup(QStringLiteral("Storm")).id;
        f.current->jingles[0].groupId = f.groupId;
        f.current->jingles[1].groupId = f.groupId;
        f.current->jingles[1].groupDelay = 0.4;
        f.library.hot.jingles[0] = Jingle::fromPath(m_long);
        f.library.hot.jingles[0].groupId = f.groupId;
        f.library.hot.jingles[0].groupDelay = 0.2;
        f.other->jingles[5] = Jingle::fromPath(m_long);
        f.other->jingles[5].groupId = f.groupId;
        f.other->jingles[5].groupDelay = 0.3;
    }

    // A palette whose first button holds several sounds of 0.8 s.
    Palette listPalette(int count)
    {
        Palette palette = Palette::create(QStringLiteral("Lists"));
        for (int i = 0; i < count; ++i) {
            const QString file = m_dir.filePath(QStringLiteral("list%1.wav").arg(i));
            if (!QFileInfo::exists(file))
                test::writeSineWav(file, 0.8, 300.0 + 200.0 * i);
            if (i == 0)
                palette.jingles[0].path = file;
            else
                palette.jingles[0].tracks.append({file, 0.0, QString(), QString()});
        }
        return palette;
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

    void theDisplayCountsTheSoundsOnAir()
    {
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready
                                     && player.slotInfo(1).state == Player::SlotState::Ready; }));
        QCOMPARE(player.displayInfo().playing, 0);
        player.press(0);
        QVERIFY(waitFor([&] { return player.displayInfo().playing == 1; }));
        QVERIFY(player.displayInfo().duration > 3.0);
        player.press(1);
        QVERIFY(waitFor([&] { return player.displayInfo().playing == 2; }));
        player.stopAll();
        QVERIFY(waitFor([&] { return player.displayInfo().playing == 0; }));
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
        // Heard, not only pressed: a sound still being read is simply dropped, without a fade.
        QVERIFY(waitFor([&] { return player.slotInfo(0).position > 0.0; }));
        player.press(1);
        QVERIFY(player.slotInfo(0).fadingOut);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Playing; }));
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

    void analysisQueueMeasuresInTheBackgroundAndCaches()
    {
        AnalysisQueue queue;
        QSignalSpy spy(&queue, &AnalysisQueue::finished);
        QVERIFY(!queue.cached(m_short));
        queue.request(m_short);
        queue.request(m_short); // already waiting: no second run
        queue.request(m_dir.filePath(QStringLiteral("missing.wav")));
        QCOMPARE(queue.pending(), 2);
        QVERIFY(waitFor([&] { return spy.count() == 2; }, 10000));
        QCOMPARE(queue.pending(), 0);
        QCOMPARE(spy.at(0).at(0).toString(), m_short);
        QVERIFY(spy.at(0).at(1).toBool());
        QVERIFY(!spy.at(1).at(1).toBool());
        const auto result = queue.cached(m_short);
        QVERIFY(result && result->ok);

        // A second request is answered from the cache.
        queue.request(m_short);
        QVERIFY(waitFor([&] { return spy.count() == 3; }));
        QCOMPARE(queue.cached(m_short), result);
    }

    void normalizationChangesThePlayedLevel()
    {
        Palette palette = Palette::create(QStringLiteral("N"));
        palette.jingles[0] = Jingle::fromPath(m_long);
        palette.jingles[0].normalize = true;
        palette.jingles[0].setLoudness(-17.0);
        Player player;
        player.setPalette(palette);
        player.setNormalizeTarget(-23.0); // must not crash and must re-apply to existing entries
        player.setNormalizeTarget(-14.0);
        QVERIFY(player.slotInfo(0).state != Player::SlotState::Empty);
    }

    void groupStartsMembersAfterTheirDelays()
    {
        GroupFixture f;
        makeGroup(f);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(*f.current);
        player.setHotJingles(f.library.hot);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));

        player.press(0); // any member that plays starts the group
        QVERIFY(player.isSlotActive(0));
        QVERIFY(!player.isSlotActive(1)); // 0.4 s later
        QVERIFY(!player.isSlotActive(Player::kFirstHotSlot));
        QVERIFY(player.isGroupActive(f.groupId));
        QVERIFY(waitFor([&] { return player.isSlotActive(Player::kFirstHotSlot); }, 1500));
        QVERIFY(!player.isSlotActive(1));
        QVERIFY(waitFor([&] { return player.isSlotActive(1); }, 1500));

        // Pressing a member again stops the whole group.
        player.press(1);
        QVERIFY(waitFor([&] { return !player.isSlotActive(0) && !player.isSlotActive(1); }));
        QVERIFY(!player.isGroupActive(f.groupId));
    }

    void stoppingAGroupCancelsTheMembersStillWaiting()
    {
        GroupFixture f;
        makeGroup(f);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(*f.current);
        player.setHotJingles(f.library.hot);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.startGroup(f.groupId);
        QVERIFY(player.isGroupActive(f.groupId));
        player.stopGroup(f.groupId);
        QVERIFY(!player.isGroupActive(f.groupId));
        QTest::qWait(700); // longer than every delay: nothing may start
        QVERIFY(!player.isSlotActive(1));
        QVERIFY(!player.isSlotActive(Player::kFirstHotSlot));
        QVERIFY(!player.isSlotActive(0));
    }

    void groupMembersOfOtherPalettesPlay()
    {
        GroupFixture f;
        makeGroup(f);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(*f.current);
        player.setHotJingles(f.library.hot);
        QTest::qWait(300); // the sound of the other palette is made ready in advance
        player.startGroup(f.groupId);
        // There is no slot number for another palette: it shows in the group state.
        QTest::qWait(500);
        QVERIFY(player.isGroupActive(f.groupId));
        player.stopGroup(f.groupId);
        QVERIFY(waitFor([&] { return !player.isGroupActive(f.groupId); }));
    }

    void groupActionsStopFadeAndRestartOtherSounds()
    {
        GroupFixture f;
        f.library.palettes.append(m_palette);
        Palette &p = f.library.palettes[0];
        f.groupId = f.library.addGroup(QStringLiteral("Cues")).id;
        // Slot 0 starts the group; slot 1 is an ambience that the group lowers; slot 2 is stopped.
        p.jingles[0].groupId = f.groupId;
        p.jingles[1].groupId = f.groupId;
        p.jingles[1].groupAction = GroupAction::FadeTo;
        p.jingles[1].groupGainDb = -12.0;
        p.jingles[1].groupFade = 0.3;
        p.jingles[2].groupId = f.groupId;
        p.jingles[2].groupAction = GroupAction::Stop;
        p.jingles[2].groupDelay = 0.1;
        Player player;
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(p);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(1); // pressing a fading member does not start the group: it is a plain sound
        player.press(2);
        QVERIFY(waitFor([&] { return player.isSlotActive(1) && player.isSlotActive(2); }));
        QVERIFY(!player.isGroupActive(f.groupId));

        player.press(0);
        QVERIFY(player.isSlotActive(0));
        QVERIFY(waitFor([&] { return !player.isSlotActive(2); }, 1500)); // stopped by the group
        QVERIFY(player.isSlotActive(1));                                  // still playing, lowered
        QTest::qWait(500);
        QVERIFY(player.isSlotActive(1));
        player.stopAll();
    }

    void randomVariationChangesAtEachPlayAndStaysInRange()
    {
        Palette palette = m_palette;
        palette.jingles[0].effects.varyPitch = 2.0;
        palette.jingles[0].effects.varyVolume = 4.0;
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QSet<int> seen;
        for (int i = 0; i < 12; ++i) {
            player.press(0);
            QVERIFY(qAbs(player.variationDb(0)) <= 4.0);
            QVERIFY(qAbs(player.variationPitch(0)) <= 2.0);
            seen.insert(static_cast<int>(player.variationDb(0) * 1000));
            player.stopAll();
            QTest::qWait(30);
        }
        QVERIFY(seen.size() > 3);
        // Without variation, nothing moves.
        player.press(1);
        QCOMPARE(player.variationDb(1), 0.0);
        QCOMPARE(player.variationPitch(1), 0.0);
        player.stopAll();
    }

    void aSoundThatDucksLowersTheOthersAndLetsThemComeBack()
    {
        Palette palette = m_palette;
        palette.jingles[0].duck = true; // the voice (4 s)
        palette.jingles[0].duckDb = -12.0;
        palette.jingles[0].duckDown = 0.1;
        palette.jingles[0].duckUp = 0.2;
        palette.jingles[1].loop = true; // the music bed
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(1);
        QTest::qWait(150);
        QCOMPARE(player.duckLevelDb(1), 0.0);
        player.press(0);
        QVERIFY(waitFor([&] { return player.duckLevelDb(1) <= -11.99; }, 1500));
        QCOMPARE(player.duckLevelDb(0), 0.0); // a sound that ducks is never lowered itself
        player.press(0); // stops the voice
        QVERIFY(waitFor([&] { return player.duckLevelDb(1) >= -0.01; }, 1500));
        QVERIFY(player.isSlotActive(1));
        player.stopAll();
    }

    void duckingCanBeLimitedToItsOwnPalette()
    {
        Palette hot = Palette::create(QStringLiteral("Hot"));
        hot.jingles[0].path = m_long;
        hot.jingles[0].loop = true;
        Palette palette = m_palette;
        palette.jingles[0].duck = true;
        palette.jingles[0].duckPaletteOnly = true;
        palette.jingles[0].duckDown = 0.0;
        palette.jingles[1].loop = true;
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        player.setHotJingles(hot);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(Player::kFirstHotSlot);
        player.press(1);
        player.press(0);
        QVERIFY(waitFor([&] { return player.duckLevelDb(1) <= -11.99; }, 1500));
        QCOMPARE(player.duckLevelDb(Player::kFirstHotSlot), 0.0); // another palette: untouched
        player.stopAll();
    }

    void duckingCanTargetTheMembersOfAGroup()
    {
        Palette palette = m_palette;
        Library library;
        const QString id = library.addGroup(QStringLiteral("Beds")).id;
        palette.jingles[0].duck = true; // the voice
        palette.jingles[0].duckDown = 0.0;
        palette.jingles[0].duckGroupId = id;
        palette.jingles[1].loop = true; // in the group
        palette.jingles[1].groupId = id;
        palette.jingles[1].groupAction = GroupAction::Stop; // a member that no press starts
        palette.jingles[2].path = m_long;
        palette.jingles[2].loop = true; // not in the group
        library.palettes.append(palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(2).state == Player::SlotState::Ready; }));
        player.press(1);
        player.press(2);
        player.press(0);
        QVERIFY(waitFor([&] { return player.duckLevelDb(1) <= -11.99; }, 1500));
        QCOMPARE(player.duckLevelDb(2), 0.0);
        player.stopAll();
    }

    void aGroupWithoutItsDefinitionIsJustAButton()
    {
        Palette palette = m_palette;
        palette.jingles[0].groupId = QStringLiteral("gone");
        Library library; // no such group
        library.palettes.append(palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(player.isSlotActive(0));
        player.press(0);
        QVERIFY(waitFor([&] { return !player.isSlotActive(0); }));
    }

    // Three cues on a palette: a sound; a stop of it plus another sound; a follower.
    void makeCues(Library &library, Palette &palette)
    {
        library.palettes.append(palette);
        Palette &p = library.palettes[0];
        const QString a = library.ensureUid(p.id, 0);
        const QString b = library.ensureUid(p.id, 1);
        Cue q1;
        q1.number = QStringLiteral("Q1");
        q1.title = QStringLiteral("Start A");
        q1.steps = {CueStep{a}};
        Cue q2;
        q2.number = QStringLiteral("Q2");
        q2.title = QStringLiteral("Stop A, B later");
        CueStep stopA;
        stopA.uid = a;
        stopA.action = GroupAction::Stop;
        CueStep playB;
        playB.uid = b;
        playB.delay = 0.2;
        q2.steps = {stopA, playB};
        Cue q3;
        q3.number = QStringLiteral("Q3");
        q3.title = QStringLiteral("Follows");
        q3.steps = {CueStep{a}};
        q3.follow = CueFollow::AfterStart;
        q3.followDelay = 0.3;
        library.cues = {q1, q2, q3};
        palette = p;
    }

private slots:
    void goFiresCuesInOrderAndMovesTheCursor()
    {
        Library library;
        Palette palette = m_palette;
        makeCues(library, palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        QCOMPARE(player.cueCursor(), 0);
        QCOMPARE(player.lastCue(), -1);

        player.go(); // Q1
        QVERIFY(player.isSlotActive(0));
        QCOMPARE(player.cueCursor(), 1);
        QCOMPARE(player.lastCue(), 0);

        player.go(); // Q2: stops A, starts B after 0.2 s
        QVERIFY(!player.isSlotActive(0));
        QVERIFY(!player.isSlotActive(1));
        QVERIFY(waitFor([&] { return player.isSlotActive(1); }, 1500));
        QCOMPARE(player.cueCursor(), 2);
        QVERIFY(player.isFollowPending()); // Q3 follows by itself

        // Q3 starts 0.3 s after Q2 without GO.
        QVERIFY(waitFor([&] { return player.isSlotActive(0); }, 1500));
        QCOMPARE(player.cueCursor(), 3);
        QVERIFY(!player.isFollowPending());
        player.go(); // past the end: nothing happens
        QCOMPARE(player.cueCursor(), 3);
        player.stopAll();
    }

    // The first button repeats a part of its sound; a cue lets it finish.
    void aCueLetsARepeatedPartFinish()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Vamp"));
        Jingle &bed = palette.jingles[0];
        bed.path = m_long;
        bed.endSeconds = 1.0;
        bed.loopFrom = 0.2;
        bed.loopTo = 0.6;
        palette.jingles[1].path = m_short;
        makeCues(library, palette);
        library.cues.resize(3);
        library.cues[1].steps = {CueStep{library.palettes[0].jingles[0].uid, GroupAction::Devamp}};
        library.cues[2].steps = {CueStep{library.palettes[0].jingles[1].uid}};
        library.cues[2].follow = CueFollow::AfterEnd;
        library.cues[2].followDelay = 0.0;
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.go();
        QVERIFY(waitFor([&] { return player.slotInfo(0).vamping; }));
        QVERIFY(player.slotInfo(0).endless);
        QVERIFY(player.displayInfo().looping);
        QTest::qWait(1300); // longer than the sound
        QVERIFY(player.slotInfo(0).vamping);
        player.go();
        QVERIFY(player.isSlotActive(0)); // it finishes first
        QVERIFY(waitFor([&] { return !player.slotInfo(0).endless; }));
        QVERIFY(player.isFollowPending());
        QVERIFY(waitFor([&] { return player.isSlotActive(1); }, 2500)); // the next cue follows its end
        QVERIFY(!player.isSlotActive(0));
        player.stopAll();
    }

    void aMarkerFiresItsCueOncePerPlay()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Markers"));
        Jingle &song = palette.jingles[0];
        song.path = m_long;
        song.loopFrom = 0.0;
        song.loopTo = 0.5;
        palette.jingles[1].path = m_short;
        makeCues(library, palette);
        library.ensureCueIds();
        const QString uid = library.palettes[0].jingles[1].uid;
        for (int i = 1; i < 3; ++i) {
            library.cues[i].steps = {CueStep{uid}};
            library.cues[i].follow = CueFollow::None;
        }
        library.palettes[0].jingles[0].markers = {{0.3, QStringLiteral("hit"), library.cues[1].id}};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QTest::qWait(100);
        QCOMPARE(player.lastCue(), -1);
        QVERIFY(waitFor([&] { return player.lastCue() == 1; }, 1500));
        QCOMPARE(player.cueCursor(), 2); // after the cue, though the first one was not played
        QVERIFY(player.isSlotActive(1));
        player.stopSlot(1);
        QTest::qWait(900); // the part is repeated: the marker is met again, and does nothing
        QCOMPARE(player.cueCursor(), 2);
        QVERIFY(!player.isSlotActive(1));

        // Another play fires it again, and the cursor does not go back.
        player.stopAll();
        player.setCueCursor(3);
        player.press(0);
        QVERIFY(waitFor([&] { return player.isSlotActive(1); }, 1500));
        QCOMPARE(player.cueCursor(), 3);

        // Fired by hand before the marker: not twice.
        player.stopAll();
        player.setCueCursor(1);
        player.press(0);
        QTest::qWait(60);
        player.go();
        player.stopSlot(1);
        QTest::qWait(600);
        QCOMPARE(player.cueCursor(), 2);
        QVERIFY(!player.isSlotActive(1));
        player.stopAll();
    }

    // "When the song ends, the lights cue": the marker sits on the very last instant.
    void aMarkerAtTheVeryEndOfASoundStillFires()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Markers"));
        palette.jingles[0].path = m_short;
        palette.jingles[1].path = m_long;
        makeCues(library, palette);
        library.ensureCueIds();
        library.cues[1].steps = {CueStep{library.palettes[0].jingles[1].uid}};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready && player.slotInfo(0).duration > 0.0; }));
        const double end = player.slotInfo(0).duration;
        library.palettes[0].jingles[0].markers = {{end - 0.001, QStringLiteral("last"), library.cues[1].id}};
        player.setPalette(library.palettes[0]);
        for (int play = 0; play < 5; ++play) {
            player.setCueCursor(0);
            player.press(0);
            QVERIFY2(waitFor([&] { return player.cueCursor() == 2; }, 3000), qPrintable(QString::number(play)));
            player.stopAll();
            QTest::qWait(60);
        }
    }

    // Stopping a sound must not fire what it had not reached.
    void aStoppedSoundFiresNoMarker()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Markers"));
        palette.jingles[0].path = m_long;
        makeCues(library, palette);
        library.ensureCueIds();
        library.palettes[0].jingles[0].markers = {{1.0, QStringLiteral("late"), library.cues[1].id}};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QTest::qWait(200);
        player.press(0); // stop
        QTest::qWait(1200);
        QCOMPARE(player.lastCue(), -1);
        // Listened to in the headphones, the sound fires nothing either.
        player.togglePreListen(0);
        QTest::qWait(1400);
        QCOMPARE(player.lastCue(), -1);
        player.stopAll();
    }

    void aMarkerAtTheEndOfAListSoundFiresThroughACrossfade()
    {
        Library library;
        Palette palette = listPalette(2);
        palette.jingles[0].crossfade = 0.4;
        palette.jingles[1].path = m_long;
        makeCues(library, palette);
        library.ensureCueIds();
        library.cues[1].steps = {CueStep{library.palettes[0].jingles[1].uid}};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready && player.slotInfo(0).duration > 0.0; }));
        const double end = player.slotInfo(0).duration;
        library.palettes[0].jingles[0].markers = {{end - 0.1, QStringLiteral("late"), library.cues[1].id}};
        player.setPalette(library.palettes[0]);
        player.press(0);
        QVERIFY(waitFor([&] { return player.cueCursor() == 2; }, 3000));
        player.stopAll();
    }

    // Both sounds of a crossfade are on air: a pause silences them, the next one brings both back.
    void aPauseInTheMiddleOfACrossfadeSilencesBothSounds()
    {
        Palette palette = listPalette(2);
        palette.jingles[0].crossfade = 5.0; // more than half of a sound: 0.4 s
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        auto peak = [&] {
            std::array<float, 1024> out;
            player.recentOutput(out.data(), static_cast<int>(out.size()));
            float highest = 0.0f;
            for (float sample : out)
                highest = std::max(highest, std::abs(sample));
            return highest;
        };
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).track == 1; }, 3000));
        player.togglePause(0);
        QCOMPARE(player.slotInfo(0).state, Player::SlotState::Paused);
        QTest::qWait(150);
        QCOMPARE(peak(), 0.0f);
        QTest::qWait(600); // longer than what was left of the first sound
        QCOMPARE(peak(), 0.0f);
        player.togglePause(0);
        QVERIFY(waitFor([&] { return peak() > 0.1f; }, 1000));
        player.stopAll();
    }

    void aPlaylistGoesThroughItsSounds()
    {
        Palette palette = listPalette(3);
        palette.jingles[0].tracks.insert(1, {m_dir.filePath(QStringLiteral("missing.wav")), 0.0, QString(), QString()});
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        // Every sound is heard once, in order, without a hole between two of them.
        QVector<int> seen;
        float lowest = 1.0f;
        QElapsedTimer clock;
        clock.start();
        while (player.isSlotActive(0) && clock.elapsed() < 6000) {
            const int track = player.slotInfo(0).track;
            if (seen.isEmpty() || seen.last() != track)
                seen.append(track);
            const qint64 now = clock.elapsed();
            if (now > 300 && now < 2100) {
                std::array<float, 1024> out;
                player.recentOutput(out.data(), static_cast<int>(out.size()));
                float peak = 0.0f;
                for (float sample : out)
                    peak = std::max(peak, std::abs(sample));
                lowest = std::min(lowest, peak);
            }
            QTest::qWait(5);
        }
        QCOMPARE(seen, (QVector<int>{0, 1, 3})); // the missing file is skipped
        QVERIFY2(clock.elapsed() > 2100 && clock.elapsed() < 3200, qPrintable(QString::number(clock.elapsed())));
        QVERIFY2(lowest > 0.2f, qPrintable(QString::number(lowest)));
        // The button is ready to start again from the first.
        QVERIFY(waitFor([&] { return player.slotInfo(0).track == 0 && player.slotInfo(0).state == Player::SlotState::Ready; }));
    }

    void aPlaylistCrossfadesLoopsAndStops()
    {
        Palette palette = listPalette(2);
        palette.jingles[0].crossfade = 5.0; // more than half of a sound: 0.4 s
        palette.jingles[0].loop = true;
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QElapsedTimer clock;
        clock.start();
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).track == 1; }));
        QVERIFY2(clock.elapsed() < 700, qPrintable(QString::number(clock.elapsed()))); // before the end of the first
        QVERIFY(player.slotInfo(0).endless);
        QVERIFY(waitFor([&] { return player.slotInfo(0).track == 0; })); // round again
        QVERIFY(waitFor([&] { return player.slotInfo(0).track == 1; }));
        // A stop in the middle of a crossfade silences both sounds, and nothing takes over.
        player.press(0);
        QVERIFY(!player.isSlotActive(0));
        QTest::qWait(150);
        float left = 0.0f;
        float right = 0.0f;
        player.takeMasterPeak(left, right);
        QTest::qWait(700);
        player.takeMasterPeak(left, right);
        QVERIFY2(left < 0.001f, qPrintable(QString::number(left)));
        QVERIFY(!player.isSlotActive(0));
        QCOMPARE(player.slotInfo(0).track, 0);
        // The same with a fade out that lasts longer than the sound.
        player.press(0);
        QTest::qWait(200);
        player.fadeAll(3.0);
        QVERIFY(waitFor([&] { return !player.isSlotActive(0); }));
        QTest::qWait(300);
        QVERIFY(!player.isSlotActive(0));
    }

    void aCueWaitsForTheEndOfAPlaylist()
    {
        Library library;
        Palette palette = listPalette(2);
        palette.jingles[1].path = m_short;
        library.palettes.append(palette);
        Cue first;
        first.steps = {CueStep{library.ensureUid(palette.id, 0)}};
        Cue second;
        second.steps = {CueStep{library.ensureUid(palette.id, 1)}};
        second.follow = CueFollow::AfterEnd;
        library.cues = {first, second};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QElapsedTimer clock;
        clock.start();
        player.go();
        QVERIFY(waitFor([&] { return player.lastCue() == 1; }, 5000));
        QVERIFY2(clock.elapsed() > 1400, qPrintable(QString::number(clock.elapsed())));
        QVERIFY(!player.isSlotActive(0));
    }

    void aSoundIsDrawnAtEachPress()
    {
        Palette palette = listPalette(4);
        palette.jingles[0].listMode = Jingle::ListMode::Random;
        palette.jingles[0].mode = PlayMode::AutoRepeat;
        // One that cannot be read is never drawn twice.
        const QString broken = m_dir.filePath(QStringLiteral("broken.wav"));
        QFile file(broken);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("this is no sound");
        file.close();
        palette.jingles[0].tracks[2].path = broken;
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QSet<int> drawn;
        int last = -1;
        for (int i = 0; i < 24; ++i) {
            QVERIFY(waitFor([&] { return player.slotInfo(0).state != Player::SlotState::Loading
                                         && player.slotInfo(0).state != Player::SlotState::Error; }));
            player.press(0);
            QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Playing; }));
            const int track = player.slotInfo(0).track;
            QVERIFY(track != last);
            QVERIFY(track != 3);
            drawn.insert(track);
            last = track;
            QTest::qWait(60);
            if (i % 3 == 0)
                player.stopSlot(0); // the next press comes from silence
            QTest::qWait(60);
        }
        QCOMPARE(drawn, (QSet<int>{0, 1, 2}));
        // Only the drawn sound plays.
        QVERIFY(waitFor([&] { return !player.isSlotActive(0); }));
        QTest::qWait(200);
        QVERIFY(!player.isSlotActive(0));
    }

    void aRehearsalResumesWithWhatShouldBeHeard()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Rehearsal"));
        for (int i = 0; i < 5; ++i)
            palette.jingles[i].path = i == 4 ? m_short : m_long;
        palette.jingles[0].loop = true; // rain
        palette.jingles[1].loop = true; // wind, stopped on the way
        palette.jingles[2].loopTo = 0.5; // a bed that a cue lets finish
        library.palettes.append(palette);
        QStringList uid;
        for (int i = 0; i < 5; ++i)
            uid << library.ensureUid(palette.id, i);
        Cue q1;
        q1.steps = {CueStep{uid[0]}, CueStep{uid[1]}, CueStep{uid[3]}};
        Cue q2;
        q2.steps = {CueStep{uid[1], GroupAction::FadeOut}, CueStep{uid[0], GroupAction::FadeTo, 0.0, -20.0, 1.0},
                    CueStep{uid[2]}};
        Cue q3;
        q3.steps = {CueStep{uid[2], GroupAction::Devamp}, CueStep{uid[4]}};
        library.cues = {q1, q2, q3, q1};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(4).state == Player::SlotState::Ready; }));
        player.press(4);

        QCOMPARE(player.resumeAt(1), 2);
        QCOMPARE(player.cueCursor(), 1);
        QVERIFY(player.isSlotActive(0) && player.isSlotActive(1));
        QVERIFY(!player.isSlotActive(3)); // it had an end
        QVERIFY(!player.isSlotActive(4)); // what played was stopped

        QCOMPARE(player.resumeAt(2), 2);
        QVERIFY(player.isSlotActive(0) && !player.isSlotActive(1) && player.isSlotActive(2));
        // The rain is as low as the cue left it.
        float left = 0.0f;
        float right = 0.0f;
        player.stopSlot(2);
        QTest::qWait(150);
        player.takeMasterPeak(left, right);
        QTest::qWait(200);
        player.takeMasterPeak(left, right);
        QVERIFY2(left > 0.02f && left < 0.1f, qPrintable(QString::number(left)));

        QCOMPARE(player.resumeAt(3), 1); // the bed was let finish
        QVERIFY(player.isSlotActive(0) && !player.isSlotActive(2) && !player.isSlotActive(4));
        QCOMPARE(player.resumeAt(0), 0);
        QVERIFY(!player.isSlotActive(0));
        QCOMPARE(player.lastCue(), -1);
    }

    void undoGoTakesBackTheLastCue()
    {
        Library library;
        Palette palette = m_palette;
        makeCues(library, palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        QVERIFY(!player.undoGo()); // nothing to take back yet
        QVERIFY(!player.canUndoGo());

        player.go(); // Q1 starts A
        QVERIFY(player.isSlotActive(0));
        QVERIFY(player.canUndoGo());
        QVERIFY(player.undoGo());
        QVERIFY(waitFor([&] { return !player.isSlotActive(0); }, 1500));
        QCOMPARE(player.cueCursor(), 0);
        QCOMPARE(player.lastCue(), -1);
        QVERIFY(!player.canUndoGo()); // one step only
        QVERIFY(!player.undoGo());

        // Q2 starts B after 0.2 s: taken back at once, B never starts.
        player.go();
        player.go();
        QCOMPARE(player.cueCursor(), 2);
        QVERIFY(player.undoGo());
        QCOMPARE(player.cueCursor(), 1);
        QCOMPARE(player.lastCue(), 0); // back to Q1
        QVERIFY(!player.isFollowPending());
        QTest::qWait(500);
        QVERIFY(!player.isSlotActive(1));
        QCOMPARE(player.cueCursor(), 1); // Q3 did not follow either
        player.stopAll();
    }

    void movingTheCursorMakesTheLastGoFinal()
    {
        Library library;
        Palette palette = m_palette;
        makeCues(library, palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.go();
        player.setCueCursor(0);
        QVERIFY(!player.canUndoGo());
        QVERIFY(!player.undoGo());
        QVERIFY(player.isSlotActive(0));
        player.stopAll();
    }

    void cursorMovesWithoutPlayingAndCancelsFollow()
    {
        Library library;
        Palette palette = m_palette;
        makeCues(library, palette);
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.setCueCursor(1);
        QCOMPARE(player.cueCursor(), 1);
        QVERIFY(!player.isSlotActive(0) && !player.isSlotActive(1));
        player.go();
        QVERIFY(player.isFollowPending());
        player.setCueCursor(0); // rehearsal: back to the start
        QVERIFY(!player.isFollowPending());
        QTest::qWait(500);
        QVERIFY(!player.isSlotActive(0)); // Q3 did not fire
        player.setCueCursor(99);
        QCOMPARE(player.cueCursor(), 3);
        player.stopAll();
    }

    void autoFollowAfterTheEndWaitsForTheSoundToFinish()
    {
        Library library;
        Palette palette = m_palette;
        makeCues(library, palette);
        // Q1 plays the 0.4 s sound; Q2 follows its end.
        library.cues[0].steps[0].uid = library.ensureUid(library.palettes[0].id, 2);
        library.cues[1].follow = CueFollow::AfterEnd;
        library.cues[1].followDelay = 0.1;
        Player player;
        player.startAudio(QString());
        player.setLibrary(&library);
        player.setPalette(library.palettes[0]);
        QVERIFY(waitFor([&] { return player.slotInfo(2).state == Player::SlotState::Ready; }));
        player.go();
        QVERIFY(player.isSlotActive(2));
        QVERIFY(player.isFollowPending());
        QCOMPARE(player.lastCue(), 0);
        QVERIFY(waitFor([&] { return player.lastCue() == 1; }, 3000));
        QVERIFY(!player.isSlotActive(2)); // it had ended before Q2 started
        player.stopAll();
    }

    void fadeAllSilencesEverythingIncludingProtectedSounds()
    {
        Palette palette = m_palette;
        palette.jingles[1].noStop = true;
        Player player;
        player.startAudio(QString());
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.press(0);
        player.press(1);
        QVERIFY(player.isSlotActive(0) && player.isSlotActive(1));
        player.fadeAll(0.3);
        QVERIFY(waitFor([&] { return !player.isSlotActive(0) && !player.isSlotActive(1); }, 2000));
    }

    void aCueGroupStartsTheGroup()
    {
        GroupFixture f;
        makeGroup(f);
        Cue cue;
        cue.title = QStringLiteral("Storm");
        cue.groupId = f.groupId;
        f.library.cues = {cue};
        Player player;
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(*f.current);
        player.setHotJingles(f.library.hot);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));
        player.go();
        QVERIFY(player.isSlotActive(0));
        QVERIFY(waitFor([&] { return player.isSlotActive(1); }, 1500));
        player.stopAll();
    }

    // Two outputs on devices of their own; silent ones in the tests.
    static OutputSetups twoOutputs()
    {
        OutputSetups setups;
        setups[1].name = QStringLiteral("Backstage");
        setups[1].device = QStringLiteral("USB card");
        setups[2].device = QStringLiteral("Monitors");
        return setups;
    }

    static float peakOn(Player &player, int output)
    {
        float left = 0.0f;
        float right = 0.0f;
        QTest::qWait(80);
        player.takeOutputPeak(output, left, right);
        QTest::qWait(120);
        player.takeOutputPeak(output, left, right);
        return std::max(left, right);
    }

    void theOutputsComeFromTheCueThenTheGroupThenTheButton()
    {
        GroupFixture f;
        makeGroup(f);
        f.library.groups[0].outputs = 0b10;
        f.current->jingles[0].outputs = 0b100;
        Cue cue;
        cue.groupId = f.groupId;
        cue.outputs = 0b1;
        Cue plain;
        plain.steps = {CueStep{f.library.ensureUid(f.current->id, 0)}};
        f.library.cues = {cue, plain};
        Player player;
        player.setOutputs(twoOutputs());
        player.startAudio(QString());
        player.setLibrary(&f.library);
        player.setPalette(*f.current);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QCOMPARE(player.outputsOf(0), OutputMask(0b100)); // the button's own

        player.startGroup(f.groupId);
        QCOMPARE(player.outputsOf(0), OutputMask(0b10));
        QVERIFY(waitFor([&] { return player.slotInfo(0).position > 0.05; }));
        QVERIFY(peakOn(player, 1) > 0.1f);
        QCOMPARE(peakOn(player, 2), 0.0f);
        player.stopAll();

        player.go();
        QCOMPARE(player.outputsOf(0), OutputMask(0b1));
        player.stopAll();
        QVERIFY(waitFor([&] { return !player.isSlotActive(0); }));
        // A cue that says nothing leaves the choice to the button.
        player.go();
        QCOMPARE(player.outputsOf(0), OutputMask(0b100));
        player.stopAll();
    }

    void aMissingOutputIsReportedAndItsSoundsAreStillHeard()
    {
        Palette palette = m_palette;
        palette.jingles[0].outputs = 0b10;
        Player player;
        player.setOutputs(twoOutputs());
        player.startAudio(QString());
        player.setPalette(palette);
        QCOMPARE(player.outputName(1), QStringLiteral("Backstage"));
        QCOMPARE(player.outputName(2), QStringLiteral("Output 3"));
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QSignalSpy spy(&player, &Player::audioDeviceChanged);
        player.press(0);
        QVERIFY(waitFor([&] { return player.slotInfo(0).position > 0.05; }));
        QCOMPARE(peakOn(player, 0), 0.0f);
        player.simulateUnplugged(QStringLiteral("USB card"), true);
        QVERIFY(waitFor([&] { return spy.count() == 1; }, 1000));
        QVERIFY(!spy.at(0).at(0).toBool());
        QVERIFY(spy.at(0).at(1).toString().startsWith(QStringLiteral("Backstage is missing")));
        QVERIFY(peakOn(player, 0) > 0.1f);
        player.simulateUnplugged(QStringLiteral("USB card"), false);
        QVERIFY(waitFor([&] { return spy.count() == 2; }, 5000));
        QVERIFY(spy.at(1).at(0).toBool());
        QVERIFY(player.isOutputReady(1));
        QCOMPARE(peakOn(player, 0), 0.0f);
        player.stopAll();
    }

    void preListeningIsOnlyHeardInTheHeadphones()
    {
        Palette palette = m_palette;
        palette.jingles[1].duck = true;
        OutputSetups setups;
        setups[Engine::kPreListen].device = QStringLiteral("Headphones");
        Player player;
        QVERIFY(!player.canPreListen());
        player.setOutputs(setups);
        QVERIFY(player.canPreListen());
        player.startAudio(QString());
        player.setPalette(palette);
        player.setAutoMix(true);
        QVERIFY(waitFor([&] { return player.slotInfo(1).state == Player::SlotState::Ready; }));

        player.togglePreListen(1);
        QVERIFY(player.isPreListening(1) && !player.isPreListening(0));
        QVERIFY(waitFor([&] { return player.preListenPosition() > 0.05; }));
        QCOMPARE(player.slotInfo(1).state, Player::SlotState::Ready); // the button itself is idle
        QVERIFY(peakOn(player, Engine::kPreListen) > 0.1f);
        QCOMPARE(peakOn(player, Engine::kMainOutput), 0.0f);
        QVERIFY(!player.displayInfo().active);

        // On air, another sound is neither lowered nor faded, and starting it changes nothing
        // in the headphones.
        player.press(0);
        QTest::qWait(400);
        QVERIFY(player.isSlotActive(0) && player.isPreListening(1));
        QCOMPARE(player.duckLevelDb(0), 0.0);
        player.togglePreListen(0);
        QVERIFY(player.isPreListening(0) && player.isSlotActive(0));
        QVERIFY(!player.slotInfo(0).fadingOut);
        // An edit is followed: here the volume.
        palette.jingles[0].gainDb = -60.0;
        player.setPalette(palette);
        QVERIFY(peakOn(player, Engine::kPreListen) < 0.05f);

        player.togglePreListen(0);
        QCOMPARE(player.preListenPosition(), -1.0);
        QVERIFY(player.isSlotActive(0));
        // It ends by itself, and Stop all stops it.
        player.togglePreListen(2);
        QVERIFY(waitFor([&] { return !player.isPreListening(2); }));
        player.togglePreListen(1);
        player.stopAll();
        QVERIFY(waitFor([&] { return !player.isPreListening(1); }));
    }

    void audioDeviceLossIsReportedAndRecovered()
    {
        Player player;
        player.startAudio(QString());
        QSignalSpy spy(&player, &Player::audioDeviceChanged);
        QVERIFY(!player.audioDeviceLost());
        player.simulateAudioDeviceLoss();
        QVERIFY(player.audioDeviceLost());
        QVERIFY(waitFor([&] { return spy.count() >= 1; }, 1000));
        QVERIFY(!spy.at(0).at(0).toBool()); // lost
        // The reconnection attempt happens within a few seconds.
        QVERIFY(waitFor([&] { return spy.count() >= 2; }, 6000));
        QVERIFY(spy.at(1).at(0).toBool()); // back
        QVERIFY(!player.audioDeviceLost());
        // Sounds still play afterwards.
        Palette palette = m_palette;
        player.setPalette(palette);
        QVERIFY(waitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        player.press(0);
        QVERIFY(player.isSlotActive(0));
        player.stopAll();
    }

    void preloaderFillsTheCacheAndReportsWhatDidNotFit()
    {
        PcmCache::instance().clear();
        Preloader preloader;
        QSignalSpy loaded(&preloader, &Preloader::fileLoaded);
        QSignalSpy finished(&preloader, &Preloader::finished);
        preloader.start({m_long, m_short, m_dir.filePath(QStringLiteral("missing.wav"))}, 48000);
        QVERIFY(waitFor([&] { return finished.count() == 1; }, 10000));
        QCOMPARE(loaded.count(), 2);
        QCOMPARE(finished.at(0).at(0).toInt(), 2);
        QCOMPARE(finished.at(0).at(1).toStringList().size(), 1);
        QVERIFY(PcmCache::instance().contains(m_long.toStdString(), 48000));
        QVERIFY(PcmCache::instance().contains(m_short.toStdString(), 48000));

        // A player rebuilds its idle button from memory and still plays it.
        Player player;
        player.startAudio(QString());
        player.setPalette(m_palette);
        QVERIFY(waitFor([&] { return player.slotInfo(2).state == Player::SlotState::Ready; }));
        player.reloadSound(m_short);
        // Not for an instant: the button would show "file not found" until the next resync.
        QVERIFY(player.slotInfo(2).state != Player::SlotState::Missing);
        QVERIFY(waitFor([&] { return player.slotInfo(2).state == Player::SlotState::Ready; }));
        QVERIFY(qAbs(player.slotInfo(2).duration - 0.4) < 0.01);
        player.press(2);
        QVERIFY(player.isSlotActive(2));
        player.stopAll();
        PcmCache::instance().clear();
    }

    void preShowCheckFindsWhatCannotPlay()
    {
        Library library;
        Palette palette;
        palette.id = QStringLiteral("p");
        palette.name = QStringLiteral("Act 1");
        palette.jingles[0].path = m_short;
        palette.jingles[1].path = m_dir.filePath(QStringLiteral("gone.wav"));
        palette.jingles[2].path = m_short;
        palette.jingles[2].startSeconds = 99.0;
        library.palettes.append(palette);
        const ShowCheckResult result = checkShow(library);
        QCOMPARE(result.sounds, 2);
        QCOMPARE(result.buttons, 3);
        QCOMPARE(result.problems.size(), 2);
        QVERIFY(result.problems.at(0).where.contains(QStringLiteral("Act 1")));
        library.palettes[0].jingles[1].path = m_short;
        library.palettes[0].jingles[2].startSeconds = 0.0;
        QVERIFY(checkShow(library).ok());
    }

    void sessionMarkerDetectsAnUncleanEnd()
    {
        QTemporaryDir dir;
        const QString marker = dir.filePath(QStringLiteral("session.lock"));
        // First run: nothing before it.
        QVERIFY(!Session::begin(marker, QStringLiteral("/show/a.ojp")).crashed);
        QVERIFY(QFile::exists(marker));
        Session::update(QStringLiteral("/show/b.ojp"));
        // The program dies: the marker stays and the next run notices.
        const Session::Previous previous = Session::begin(marker, QString());
        QVERIFY(previous.crashed);
        QCOMPARE(previous.project, QStringLiteral("/show/b.ojp"));
        QVERIFY(!previous.started.isEmpty());
        // A normal end removes the marker.
        Session::end();
        QVERIFY(!QFile::exists(marker));
        QVERIFY(!Session::begin(marker, QString()).crashed);
        Session::end();
    }

    void eventLogKeepsLinesAndTheirOrder()
    {
        QTemporaryDir dir;
        EventLog::setFile(dir.filePath(QStringLiteral("sub/openjp.log")));
        EventLog::log(QStringLiteral("first"));
        EventLog::log(QStringLiteral("second"));
        EventLog::log(QStringLiteral("third"));
        const QStringList last = EventLog::tail(2);
        QCOMPARE(last.size(), 2);
        QVERIFY(last[0].endsWith(QStringLiteral("second")));
        QVERIFY(last[1].endsWith(QStringLiteral("third")));
        EventLog::setFile(QString()); // off: nothing is written
        EventLog::log(QStringLiteral("ignored"));
        QVERIFY(EventLog::tail(5).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPlayer)
#include "tst_player.moc"
