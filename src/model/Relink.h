// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Project.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

namespace ojp {

// A sound file used by the project that cannot be found on disk.
struct MissingSound {
    QString path;
    QString fingerprint; // recorded when the project was saved; may be empty
    QStringList usedBy;  // "Palette name, button 12", for the window that lists them
};

// What the search of a folder found for one missing sound.
struct RelinkCandidate {
    QString found;           // the new location, when there is exactly one good choice
    QStringList alternatives; // several files with the same name that could not be told apart
    bool byContent = false;  // found by size and fingerprint under another name
};

// The sounds of the project that cannot be found (local files only), each once.
QVector<MissingSound> findMissingSounds(const Project &project);

// Looks for the missing sounds in `folder` and its subfolders: first by file
// name, then, to tell apart files with the same name or to find a renamed
// file, by size and content fingerprint. The key of the result is the old path.
QHash<QString, RelinkCandidate> searchFolder(const QVector<MissingSound> &missing, const QString &folder);

// If `path` is inside `oldFolder`, the same file inside `newFolder`; otherwise
// an empty string. Both separators are understood in `path`, since a project
// can come from another operating system.
QString remapPath(const QString &path, const QString &oldFolder, const QString &newFolder);

// The folder and the name of a path written for any operating system.
QString folderOf(const QString &path);
QString nameOf(const QString &path);

// Replaces the paths of the buttons: `changes` maps an old path to the new one.
// Returns the number of buttons that changed.
int applyRelinks(Project &project, const QHash<QString, QString> &changes);

} // namespace ojp
