// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Relink.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include <algorithm>

namespace ojp {

namespace {

bool isLocal(const QString &path)
{
    return !path.isEmpty() && !path.contains(QLatin1String("://"));
}

// Size recorded in a fingerprint ("size-hash"), or -1.
qint64 fingerprintSize(const QString &fingerprint)
{
    bool ok = false;
    const qint64 size = fingerprint.section(QLatin1Char('-'), 0, 0).toLongLong(&ok);
    return ok ? size : -1;
}

struct FileEntry {
    QString path;
    qint64 size;
};

} // namespace

QString folderOf(const QString &path)
{
    const int cut = std::max(path.lastIndexOf(QLatin1Char('/')), path.lastIndexOf(QLatin1Char('\\')));
    return cut < 0 ? QString() : path.left(cut);
}

QString nameOf(const QString &path)
{
    const int cut = std::max(path.lastIndexOf(QLatin1Char('/')), path.lastIndexOf(QLatin1Char('\\')));
    return path.mid(cut + 1);
}

QVector<MissingSound> findMissingSounds(const Project &project)
{
    QVector<MissingSound> missing;
    QHash<QString, int> index;
    auto visitFile = [&](const QString &path, const QString &fingerprint, const QString &where) {
        if (!isLocal(path) || QFileInfo(path).isFile())
            return;
        auto it = index.find(path);
        if (it == index.end()) {
            index.insert(path, static_cast<int>(missing.size()));
            missing.append(MissingSound{path, fingerprint, {}});
            it = index.find(path);
        }
        MissingSound &entry = missing[it.value()];
        if (entry.fingerprint.isEmpty())
            entry.fingerprint = fingerprint;
        if (!entry.usedBy.contains(where))
            entry.usedBy.append(where);
    };
    auto visit = [&](const Jingle &jingle, const QString &where) {
        visitFile(jingle.path, jingle.fingerprint, where);
        for (const Jingle::Track &track : jingle.tracks)
            visitFile(track.path, track.fingerprint, where);
    };
    for (const Palette &palette : project.library.palettes) {
        for (int i = 0; i < palette.jingles.size(); ++i)
            visit(palette.jingles[i], QStringLiteral("%1, %2").arg(palette.name).arg(i + 1));
    }
    for (int i = 0; i < project.library.hot.jingles.size(); ++i)
        visit(project.library.hot.jingles[i], QStringLiteral("H%1").arg(i + 1));
    return missing;
}

QHash<QString, RelinkCandidate> searchFolder(const QVector<MissingSound> &missing, const QString &folder)
{
    // Index the files of the folder by name and keep their sizes.
    QHash<QString, QStringList> byName;
    QVector<FileEntry> files;
    QDirIterator it(folder, QDir::Files | QDir::Readable, QDirIterator::Subdirectories | QDirIterator::FollowSymlinks);
    while (it.hasNext()) {
        const QString path = it.next();
        byName[it.fileName().toLower()].append(path);
        files.append(FileEntry{path, it.fileInfo().size()});
    }

    QHash<QString, RelinkCandidate> result;
    for (const MissingSound &sound : missing) {
        RelinkCandidate candidate;
        QStringList names = byName.value(nameOf(sound.path).toLower());
        bool identical = false;
        if (names.size() > 1 && !sound.fingerprint.isEmpty()) {
            // Several files share the name: keep the ones with the same content.
            const qint64 size = fingerprintSize(sound.fingerprint);
            QStringList same;
            for (const QString &path : std::as_const(names)) {
                if (size >= 0 && QFileInfo(path).size() != size)
                    continue;
                if (Project::fingerprint(path) == sound.fingerprint)
                    same.append(path);
            }
            if (!same.isEmpty()) {
                names = same;
                identical = true; // identical copies: any of them will do
            }
        }
        if (names.size() == 1 || identical) {
            candidate.found = names.first();
        } else if (names.size() > 1) {
            candidate.alternatives = names;
        } else if (!sound.fingerprint.isEmpty()) {
            // Not found by name: the file may have been renamed.
            const qint64 size = fingerprintSize(sound.fingerprint);
            if (size >= 0) {
                for (const FileEntry &file : std::as_const(files)) {
                    if (file.size == size && Project::fingerprint(file.path) == sound.fingerprint) {
                        candidate.found = file.path;
                        candidate.byContent = true;
                        break;
                    }
                }
            }
        }
        result.insert(sound.path, candidate);
    }
    return result;
}

QString remapPath(const QString &path, const QString &oldFolder, const QString &newFolder)
{
    QString normalized = path;
    normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
    QString old = oldFolder;
    old.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (old.size() > 1 && old.endsWith(QLatin1Char('/')))
        old.chop(1);
    if (old.isEmpty() || !normalized.startsWith(old + QLatin1Char('/')))
        return QString();
    return QDir::cleanPath(QDir(newFolder).filePath(normalized.mid(old.size() + 1)));
}

int applyRelinks(Project &project, const QHash<QString, QString> &changes)
{
    int count = 0;
    project.forEachJingle([&](Jingle &jingle) {
        bool changed = false;
        jingle.forEachFile([&](QString &path, QString &fingerprint) {
            const auto it = changes.constFind(path);
            if (it == changes.constEnd() || it.value().isEmpty() || it.value() == path)
                return;
            path = it.value();
            // The file found may not be the one that was saved: keep the old fingerprint only if it matches.
            if (!fingerprint.isEmpty() && Project::fingerprint(path) != fingerprint)
                fingerprint.clear();
            changed = true;
        });
        count += changed ? 1 : 0;
    });
    return count;
}

} // namespace ojp
