// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The play / pause button against fake music players, on a private D-Bus, so
// that the music of the computer is never touched.

#include "app/MediaPlayer.h"

#include <QAtomicInt>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QTest>
#include <QThread>

#include <memory>

using namespace ojp;

class FakePlayer : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)

public:
    explicit FakePlayer(QObject *parent) : QDBusAbstractAdaptor(parent) {}
    QString status() const { return playing.loadRelaxed() ? QStringLiteral("Playing") : QStringLiteral("Paused"); }
    QAtomicInt playing;

public slots:
    void Play() { playing.storeRelaxed(1); }
    void Pause() { playing.storeRelaxed(0); }
};

class TestMediaPlayer : public QObject {
    Q_OBJECT

private:
    // The players answer from their own thread, as other programs would.
    struct Program {
        QThread thread;
        QObject object;
        FakePlayer *player = nullptr;
        QString connection;

        explicit Program(const QString &name) : connection(name)
        {
            player = new FakePlayer(&object);
            QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, connection);
            bus.registerObject(QStringLiteral("/org/mpris/MediaPlayer2"), &object);
            object.moveToThread(&thread);
            thread.start();
            bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.") + name);
        }
        ~Program()
        {
            QDBusConnection::disconnectFromBus(connection);
            thread.quit();
            thread.wait();
        }
    };

private slots:
    void initTestCase()
    {
        if (qEnvironmentVariable("OJP_PRIVATE_BUS") != QLatin1String("1"))
            QSKIP("Needs a private D-Bus (run by ctest)");
    }

    void nothingToTalkTo()
    {
        MediaPlayer media;
        QVERIFY(!media.playPause());
    }

    void aPlayerThatDoesNotAnswerIsReported()
    {
        // A name on the bus with nothing behind it answers like a player that refuses.
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("mute"));
        QVERIFY(bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.ojpMute")));
        MediaPlayer media;
        QVERIFY(!media.playPause());
        QVERIFY(media.refused());
        QDBusConnection::disconnectFromBus(QStringLiteral("mute"));
    }

    void thePlayingPlayerIsPausedThenResumed()
    {
        Program music(QStringLiteral("ojpMusic"));
        Program browser(QStringLiteral("ojpBrowser"));
        music.player->playing.storeRelaxed(1);
        MediaPlayer media;
        QVERIFY(media.playPause());
        QTRY_COMPARE(music.player->playing.loadRelaxed(), 0);
        QVERIFY(media.playPause());
        QTRY_COMPARE(music.player->playing.loadRelaxed(), 1); // the same one
        QCOMPARE(browser.player->playing.loadRelaxed(), 0);
    }
};

QTEST_GUILESS_MAIN(TestMediaPlayer)
#include "tst_mediaplayer.moc"
