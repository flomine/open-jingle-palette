// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MediaPlayer.h"

#if defined(OJP_HAVE_DBUS)
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusVariant>
#include <QStringList>
#elif defined(Q_OS_WIN)
#include <windows.h>
#endif

namespace ojp {

#if defined(OJP_HAVE_DBUS)
namespace {

constexpr int kTimeoutMs = 500; // a player that is stuck must not freeze the show

QString playbackStatus(const QString &service)
{
    QDBusMessage get = QDBusMessage::createMethodCall(service, QStringLiteral("/org/mpris/MediaPlayer2"),
                                                      QStringLiteral("org.freedesktop.DBus.Properties"),
                                                      QStringLiteral("Get"));
    get << QStringLiteral("org.mpris.MediaPlayer2.Player") << QStringLiteral("PlaybackStatus");
    const QDBusReply<QDBusVariant> reply = QDBusConnection::sessionBus().call(get, QDBus::Block, kTimeoutMs);
    return reply.isValid() ? reply.value().variant().toString() : QString();
}

void call(const QString &service, const QString &method)
{
    QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(
        service, QStringLiteral("/org/mpris/MediaPlayer2"), QStringLiteral("org.mpris.MediaPlayer2.Player"), method));
}

} // namespace

bool MediaPlayer::isSupported()
{
    return true;
}

bool MediaPlayer::playPause()
{
    m_refused = false;
    const QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return false;
    const QStringList players = bus.interface()->registeredServiceNames().value().filter(
        QStringLiteral("org.mpris.MediaPlayer2."));
    bool paused = false;
    bool answered = false;
    for (const QString &player : players) {
        const QString status = playbackStatus(player);
        answered = answered || !status.isEmpty();
        if (status == QLatin1String("Playing")) {
            call(player, QStringLiteral("Pause"));
            m_paused = player;
            paused = true;
        }
    }
    if (paused)
        return true;
    if (players.isEmpty())
        return false;
    if (!answered) {
        m_refused = true;
        return false;
    }
    call(players.contains(m_paused) ? m_paused : players.first(), QStringLiteral("Play"));
    return true;
}
#elif defined(Q_OS_WIN)
bool MediaPlayer::isSupported()
{
    return true;
}

bool MediaPlayer::playPause()
{
    keybd_event(VK_MEDIA_PLAY_PAUSE, 0, 0, 0);
    keybd_event(VK_MEDIA_PLAY_PAUSE, 0, KEYEVENTF_KEYUP, 0);
    return true;
}
#else
bool MediaPlayer::isSupported()
{
    return false;
}

bool MediaPlayer::playPause()
{
    return false;
}
#endif

} // namespace ojp
