// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "EventLog.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QMutex>
#include <QMutexLocker>
#include <QTextStream>

namespace ojp {

namespace {

QMutex &mutex()
{
    static QMutex m;
    return m;
}
QString g_logFile;
QString g_markerFile;
constexpr qint64 kMaxLogBytes = 512 * 1024;

} // namespace

void EventLog::setFile(const QString &fileName)
{
    QMutexLocker lock(&mutex());
    g_logFile = fileName;
    if (!fileName.isEmpty())
        QDir().mkpath(QFileInfo(fileName).absolutePath());
}

QString EventLog::file()
{
    QMutexLocker lock(&mutex());
    return g_logFile;
}

void EventLog::log(const QString &message)
{
    QMutexLocker lock(&mutex());
    if (g_logFile.isEmpty())
        return;
    // Keep the end of a log that grew too large.
    if (QFileInfo(g_logFile).size() > kMaxLogBytes) {
        QFile old(g_logFile);
        if (old.open(QIODevice::ReadOnly)) {
            old.seek(old.size() / 2);
            old.readLine(); // finish the cut line
            const QByteArray rest = old.readAll();
            old.close();
            QFile fresh(g_logFile);
            if (fresh.open(QIODevice::WriteOnly | QIODevice::Truncate))
                fresh.write(rest);
        }
    }
    QFile out(g_logFile);
    if (!out.open(QIODevice::Append | QIODevice::Text))
        return;
    QTextStream stream(&out);
    stream << QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")) << "  " << message
           << '\n';
}

QStringList EventLog::tail(int count)
{
    QString name;
    {
        QMutexLocker lock(&mutex());
        name = g_logFile;
    }
    QFile in(name);
    if (name.isEmpty() || !in.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QStringList lines = QString::fromUtf8(in.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    while (lines.size() > count)
        lines.removeFirst();
    return lines;
}

Session::Previous Session::begin(const QString &markerFile, const QString &project)
{
    Previous previous;
    QFile old(markerFile);
    if (old.exists()) {
        previous.crashed = true;
        if (old.open(QIODevice::ReadOnly)) {
            const QJsonObject info = QJsonDocument::fromJson(old.readAll()).object();
            previous.started = info.value(QStringLiteral("started")).toString();
            previous.project = info.value(QStringLiteral("project")).toString();
        }
        old.close();
    }
    {
        QMutexLocker lock(&mutex());
        g_markerFile = markerFile;
    }
    QDir().mkpath(QFileInfo(markerFile).absolutePath());
    QJsonObject info;
    info.insert(QStringLiteral("started"), QDateTime::currentDateTime().toString(Qt::ISODate));
    info.insert(QStringLiteral("project"), project);
    QFile marker(markerFile);
    if (marker.open(QIODevice::WriteOnly | QIODevice::Truncate))
        marker.write(QJsonDocument(info).toJson());
    return previous;
}

void Session::update(const QString &project)
{
    QString name;
    {
        QMutexLocker lock(&mutex());
        name = g_markerFile;
    }
    if (name.isEmpty())
        return;
    QFile marker(name);
    QJsonObject info;
    if (marker.open(QIODevice::ReadOnly)) {
        info = QJsonDocument::fromJson(marker.readAll()).object();
        marker.close();
    }
    info.insert(QStringLiteral("project"), project);
    if (marker.open(QIODevice::WriteOnly | QIODevice::Truncate))
        marker.write(QJsonDocument(info).toJson());
}

void Session::end()
{
    QString name;
    {
        QMutexLocker lock(&mutex());
        name = g_markerFile;
        g_markerFile.clear();
    }
    if (!name.isEmpty())
        QFile::remove(name);
}

QStringList Session::keepCopies(const QStringList &sources, const QString &folder)
{
    QDir().mkpath(folder);
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QStringList kept;
    for (const QString &source : sources) {
        if (source.isEmpty() || !QFileInfo::exists(source))
            continue;
        const QString target = QDir(folder).filePath(
            QStringLiteral("after-crash-%1-%2").arg(stamp, QFileInfo(source).fileName()));
        if (QFile::copy(source, target))
            kept << QDir::toNativeSeparators(target);
    }
    return kept;
}

} // namespace ojp
