// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MediaPlayer.h"

#if defined(OJP_HAVE_DBUS)
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusVariant>
#include <QList>
#include <QProcess>
#include <QStringList>
#elif defined(Q_OS_WIN)
#include <windows.h>
#endif

namespace ojp {

#if defined(OJP_HAVE_DBUS)
namespace {

constexpr int kTimeoutMs = 500; // a player that is stuck must not freeze the show
constexpr int kDetourTimeoutMs = 1000;

const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");

// Ubuntu lets a Firefox installed as a snap answer only some programs: not one that was
// started from the file manager. The same request made by a service of the user's session
// is accepted. Returns what busctl printed, or a null string when it failed.
QString detour(const QString &verb, const QString &service, const QString &member)
{
    const QString address = qEnvironmentVariable("DBUS_SESSION_BUS_ADDRESS");
    QProcess process;
    process.start(QStringLiteral("systemd-run"),
                  {QStringLiteral("--user"), QStringLiteral("--quiet"), QStringLiteral("--collect"),
                   QStringLiteral("--wait"), QStringLiteral("--pipe"), QStringLiteral("busctl"),
                   address.isEmpty() ? QStringLiteral("--user") : QStringLiteral("--address=") + address, verb,
                   service, kPath, kPlayer, member});
    if (!process.waitForFinished(kDetourTimeoutMs) || process.exitStatus() != QProcess::NormalExit
        || process.exitCode() != 0)
        return QString();
    return QStringLiteral("ok ") + QString::fromUtf8(process.readAllStandardOutput());
}

struct Player {
    QString service;
    QString status; // empty when it cannot be read
    bool indirect = false;
};

Player ask(const QString &service)
{
    QDBusMessage get = QDBusMessage::createMethodCall(service, kPath,
                                                      QStringLiteral("org.freedesktop.DBus.Properties"),
                                                      QStringLiteral("Get"));
    get << kPlayer << QStringLiteral("PlaybackStatus");
    const QDBusReply<QDBusVariant> reply = QDBusConnection::sessionBus().call(get, QDBus::Block, kTimeoutMs);
    if (reply.isValid())
        return {service, reply.value().variant().toString()};
    // busctl prints: s "Playing"
    const QString printed = detour(QStringLiteral("get-property"), service, QStringLiteral("PlaybackStatus"));
    return {service, printed.section(QLatin1Char('"'), 1, 1), true};
}

void call(const Player &player, const QString &method)
{
    if (player.indirect)
        detour(QStringLiteral("call"), player.service, method);
    else
        QDBusConnection::sessionBus().asyncCall(
            QDBusMessage::createMethodCall(player.service, kPath, kPlayer, method));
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
    const QStringList services = bus.interface()->registeredServiceNames().value().filter(
        QStringLiteral("org.mpris.MediaPlayer2."));
    if (services.isEmpty())
        return false;
    QList<Player> players;
    bool paused = false;
    for (const QString &service : services) {
        const Player player = ask(service);
        if (player.status.isEmpty())
            continue;
        players.append(player);
        if (player.status == QLatin1String("Playing")) {
            call(player, QStringLiteral("Pause"));
            m_paused = service;
            paused = true;
        }
    }
    if (paused)
        return true;
    if (players.isEmpty()) {
        m_refused = true;
        return false;
    }
    Player resumed = players.first();
    for (const Player &player : players) {
        if (player.service == m_paused)
            resumed = player;
    }
    call(resumed, QStringLiteral("Play"));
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
