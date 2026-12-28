// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "DataFolder.h"

#include "model/Project.h"

#include <QDir>
#include <QFileInfo>

namespace ojp {

namespace {

constexpr int kLevelsAbove = 2; // the zip of Windows unpacks into a folder of its own

QString &folderInUse()
{
    static QString folder;
    return folder;
}

// The folder that holds the data folder: the root of what travels with it.
QString travellingRoot()
{
    return DataFolder::isUsed() ? QFileInfo(DataFolder::path()).absolutePath() : QString();
}

template<typename Convert>
Library withPaths(Library library, Convert convert)
{
    const auto change = [&convert](QString &path, QString &) { path = convert(path); };
    for (Palette &palette : library.palettes) {
        for (Jingle &jingle : palette.jingles)
            jingle.forEachFile(change);
    }
    for (Jingle &jingle : library.hot.jingles)
        jingle.forEachFile(change);
    return library;
}

} // namespace

QString DataFolder::programFolder(const QString &applicationDir, const QString &appImage, const QString &appDir)
{
    // The variables of an AppImage are inherited by the programs it starts: they
    // only count if we run from its mounted folder.
    if (!appImage.isEmpty() && !appDir.isEmpty() && applicationDir.startsWith(appDir + QLatin1Char('/')))
        return QFileInfo(appImage).absolutePath();
    return applicationDir;
}

QString DataFolder::find(const QString &programFolder)
{
    QDir dir(programFolder);
    for (int level = 0; level <= kLevelsAbove; ++level) {
        const QFileInfo candidate(dir.filePath(folderName()));
        if (candidate.isDir())
            return candidate.absoluteFilePath();
        if (!dir.cdUp())
            break;
    }
    return QString();
}

void DataFolder::use(const QString &folder)
{
    folderInUse() = folder.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(folder).absoluteFilePath());
}

QString DataFolder::path()
{
    return folderInUse();
}

QString DataFolder::stored(const QString &absolutePath)
{
    return Project::storedPath(absolutePath, travellingRoot());
}

QString DataFolder::resolved(const QString &storedPath)
{
    return Project::resolvedPath(storedPath, travellingRoot());
}

Library DataFolder::stored(Library library)
{
    return withPaths(std::move(library), [](const QString &path) { return stored(path); });
}

Library DataFolder::resolved(Library library)
{
    return withPaths(std::move(library), [](const QString &path) { return resolved(path); });
}

} // namespace ojp
