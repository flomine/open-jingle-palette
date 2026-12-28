// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Project.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

#include <algorithm>

namespace ojp {

namespace {

constexpr qint64 kFingerprintChunk = 64 * 1024;

bool isUrl(const QString &path)
{
    return path.contains(QLatin1String("://"));
}

} // namespace

void Project::forEachJingle(const std::function<void(Jingle &)> &visit)
{
    for (Palette &palette : library.palettes) {
        for (Jingle &jingle : palette.jingles)
            visit(jingle);
    }
    for (Jingle &jingle : library.hot.jingles)
        visit(jingle);
}

QString Project::fingerprint(const QString &path)
{
    QFile file(path);
    if (isUrl(path) || !file.open(QIODevice::ReadOnly))
        return QString();
    const qint64 size = file.size();
    QCryptographicHash hash(QCryptographicHash::Sha1);
    hash.addData(file.read(kFingerprintChunk));
    if (size > 2 * kFingerprintChunk) {
        file.seek(size - kFingerprintChunk);
        hash.addData(file.read(kFingerprintChunk));
    }
    return QStringLiteral("%1-%2").arg(size).arg(QString::fromLatin1(hash.result().toHex()));
}

QString Project::storedPath(const QString &absolutePath, const QString &soundRoot)
{
    if (soundRoot.isEmpty() || absolutePath.isEmpty() || isUrl(absolutePath) || QDir::isRelativePath(absolutePath))
        return absolutePath;
    const QString relative = QDir(soundRoot).relativeFilePath(absolutePath);
    // A sound outside the root keeps its absolute path.
    if (relative == QLatin1String("..") || relative.startsWith(QLatin1String("../")) || !QDir::isRelativePath(relative))
        return absolutePath;
    return relative;
}

QString Project::resolvedPath(const QString &storedPath, const QString &soundRoot)
{
    if (storedPath.isEmpty() || isUrl(storedPath) || !QDir::isRelativePath(storedPath) || soundRoot.isEmpty())
        return storedPath;
    return QDir::cleanPath(QDir(soundRoot).filePath(storedPath));
}

QByteArray Project::toJson(const QString &projectFile) const
{
    Library stored = library;
    auto convert = [this](Jingle &jingle) {
        jingle.forEachFile([this](QString &path, QString &) { path = storedPath(path, soundRoot); });
    };
    for (Palette &palette : stored.palettes) {
        for (Jingle &jingle : palette.jingles)
            convert(jingle);
    }
    for (Jingle &jingle : stored.hot.jingles)
        convert(jingle);

    // The palettes and hot jingles use the format of the library.
    QJsonObject root = QJsonDocument::fromJson(stored.toJson()).object();
    root.insert(QStringLiteral("format"), QStringLiteral("open-jingle-palette-project"));
    QJsonObject project;
    project.insert(QStringLiteral("version"), kFormatVersion);
    if (!soundRoot.isEmpty())
        project.insert(QStringLiteral("soundRoot"),
                       QDir(QFileInfo(projectFile).absolutePath()).relativeFilePath(soundRoot));
    if (!currentPalette.isEmpty())
        project.insert(QStringLiteral("currentPalette"), currentPalette);
    if (!settings.isEmpty())
        project.insert(QStringLiteral("settings"), settings);
    root.insert(QStringLiteral("project"), project);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool Project::fromJson(const QByteArray &data, const QString &projectFile, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (document.isNull() || !document.isObject()) {
        if (error)
            *error = parseError.errorString();
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("format")).toString() != QLatin1String("open-jingle-palette-project")) {
        if (error)
            *error = QStringLiteral("This is not an Open Jingle Palette project.");
        return false;
    }
    const QJsonObject project = root.value(QStringLiteral("project")).toObject();
    if (project.value(QStringLiteral("version")).toInt() > kFormatVersion) {
        if (error)
            *error = QStringLiteral("This project was written by a newer version of the program.");
        return false;
    }
    Library loaded;
    if (!loaded.fromJson(data, error))
        return false;

    library = loaded;
    fileName = projectFile.isEmpty() ? QString() : QFileInfo(projectFile).absoluteFilePath();
    const QString storedRoot = project.value(QStringLiteral("soundRoot")).toString();
    if (storedRoot.isEmpty())
        soundRoot.clear();
    else
        soundRoot = QDir::cleanPath(QDir(QFileInfo(projectFile).absolutePath()).absoluteFilePath(storedRoot));
    currentPalette = project.value(QStringLiteral("currentPalette")).toString();
    settings = project.value(QStringLiteral("settings")).toObject();
    forEachJingle([this](Jingle &jingle) {
        jingle.forEachFile([this](QString &path, QString &) { path = resolvedPath(path, soundRoot); });
    });
    return true;
}

bool Project::load(const QString &file, QString *error)
{
    QFile input(file);
    if (!input.open(QIODevice::ReadOnly)) {
        if (error)
            *error = input.errorString();
        return false;
    }
    return fromJson(input.readAll(), file, error);
}

bool Project::save(const QString &file, QString *error)
{
    forEachJingle([](Jingle &jingle) {
        jingle.forEachFile([](const QString &path, QString &print) {
            if (print.isEmpty())
                print = fingerprint(path);
        });
    });
    QDir().mkpath(QFileInfo(file).absolutePath());
    QSaveFile output(file);
    if (!output.open(QIODevice::WriteOnly)) {
        if (error)
            *error = output.errorString();
        return false;
    }
    output.write(toJson(file));
    if (!output.commit()) {
        if (error)
            *error = output.errorString();
        return false;
    }
    fileName = QFileInfo(file).absoluteFilePath();
    return true;
}

} // namespace ojp
