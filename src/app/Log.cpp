// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Log.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMutex>
#include <QMutexLocker>
#include <QSysInfo>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>

extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/log.h>
}
#include <miniaudio.h>

namespace ojp::log {

namespace {

constexpr int kKeptRuns = 4; // openjp.log and the three runs before it

QMutex g_mutex;
QFile g_file;
QString g_folder;
QString g_path;
QString g_lastLine;      // for collapsing identical messages
int g_repeated = 0;
std::atomic<bool> g_detailed{false};
QtMessageHandler g_previousHandler = nullptr;

QString runFileName(int run)
{
    return run == 0 ? QStringLiteral("openjp.log") : QStringLiteral("openjp.%1.log").arg(run);
}

void rotate(const QString &folder)
{
    QDir dir(folder);
    dir.remove(runFileName(kKeptRuns - 1));
    for (int run = kKeptRuns - 2; run >= 0; --run) {
        if (dir.exists(runFileName(run)))
            dir.rename(runFileName(run), runFileName(run + 1));
    }
}

// Must be called with the mutex held.
void writeLocked(const char *level, const QString &text)
{
    if (!g_file.isOpen())
        return;
    const QString clean = anonymised(text.trimmed());
    if (clean.isEmpty())
        return;
    // The same message over and over (a stream that keeps failing) is written once.
    const QString key = QLatin1String(level) + clean;
    if (key == g_lastLine) {
        ++g_repeated;
        return;
    }
    auto line = [&](const QString &body) {
        const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
        g_file.write((stamp + QLatin1Char(' ') + body + QLatin1Char('\n')).toUtf8());
    };
    if (g_repeated > 0)
        line(QStringLiteral("[INFO ] (the previous message was repeated %1 more times)").arg(g_repeated));
    g_repeated = 0;
    g_lastLine = key;
    line(QLatin1Char('[') + QString::fromLatin1(level) + QLatin1String("] ") + clean);
    g_file.flush();
}

void qtHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    switch (type) {
    case QtDebugMsg:
    case QtInfoMsg:
        if (g_detailed)
            detail(QStringLiteral("Qt: ") + message);
        break;
    case QtWarningMsg:
        warning(QStringLiteral("Qt: ") + message);
        break;
    case QtCriticalMsg:
    case QtFatalMsg: {
        QMutexLocker lock(&g_mutex);
        writeLocked(type == QtFatalMsg ? "FATAL" : "ERROR", QStringLiteral("Qt: ") + message);
        break;
    }
    }
    if (g_previousHandler)
        g_previousHandler(type, context, message);
}

void ffmpegCallback(void *context, int level, const char *format, va_list args)
{
    if (level > AV_LOG_WARNING)
        return;
    char buffer[1024];
    int printPrefix = 1;
    av_log_format_line(context, level, format, args, buffer, sizeof(buffer), &printPrefix);
    const QString text = QStringLiteral("FFmpeg: ") + QString::fromUtf8(buffer);
    if (level <= AV_LOG_ERROR)
        warning(text);
    else
        detail(text);
}

} // namespace

QString anonymised(const QString &text)
{
    QString result = text;
    const QString home = QDir::homePath();
    if (home.size() > 1) {
        result.replace(home, QStringLiteral("~"));
        result.replace(QDir::toNativeSeparators(home), QStringLiteral("~"));
    }
    return result;
}

QString systemInfo()
{
    QStringList lines;
    lines << QStringLiteral("Open Jingle Palette %1").arg(QStringLiteral(OJP_VERSION));
    lines << QStringLiteral("System: %1 (%2, kernel %3)")
                 .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(), QSysInfo::kernelVersion());
    lines << QStringLiteral("Qt %1 (built with %2), FFmpeg %3, miniaudio %4")
                 .arg(QString::fromLatin1(qVersion()), QStringLiteral(QT_VERSION_STR),
                      QString::fromLatin1(LIBAVFORMAT_IDENT), QString::fromLatin1(MA_VERSION_STRING));
    lines << QStringLiteral("Locale: %1").arg(QLocale().name());
    return lines.join(QLatin1Char('\n'));
}

void start(const QString &folder)
{
    QMutexLocker lock(&g_mutex);
    if (folder.isEmpty() || g_file.isOpen())
        return;
    QDir().mkpath(folder);
    rotate(folder);
    g_folder = folder;
    g_path = QDir(folder).filePath(runFileName(0));
    g_file.setFileName(g_path);
    if (!g_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    lock.unlock();
    for (const QString &line : systemInfo().split(QLatin1Char('\n')))
        info(line);
    info(QStringLiteral("Log started"));
    g_previousHandler = qInstallMessageHandler(qtHandler);
    av_log_set_callback(ffmpegCallback);
}

void stop()
{
    qInstallMessageHandler(g_previousHandler);
    av_log_set_callback(av_log_default_callback);
    info(QStringLiteral("Closed normally"));
    QMutexLocker lock(&g_mutex);
    g_file.close();
}

void info(const QString &text)
{
    QMutexLocker lock(&g_mutex);
    writeLocked("INFO ", text);
}

void warning(const QString &text)
{
    QMutexLocker lock(&g_mutex);
    writeLocked("WARN ", text);
}

void detail(const QString &text)
{
    if (!g_detailed)
        return;
    QMutexLocker lock(&g_mutex);
    writeLocked("DEBUG", text);
}

void setDetailed(bool on)
{
    if (g_detailed.exchange(on) != on)
        info(on ? QStringLiteral("Detailed log on") : QStringLiteral("Detailed log off"));
}

bool detailed() { return g_detailed; }

QString folder()
{
    QMutexLocker lock(&g_mutex);
    return g_folder;
}

QString file()
{
    QMutexLocker lock(&g_mutex);
    return g_path;
}

QString diagnostic(int lines)
{
    QString text = anonymised(systemInfo()) + QLatin1String("\n\n--- last lines of the log ---\n");
    QFile source(file());
    if (source.open(QIODevice::ReadOnly)) {
        const QStringList all = QString::fromUtf8(source.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        text += all.mid(std::max(0, static_cast<int>(all.size()) - lines)).join(QLatin1Char('\n'));
    }
    return text;
}

} // namespace ojp::log
