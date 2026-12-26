// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QString>

namespace ojp {

// A folder named "openjp-data" next to the program, or up to two levels above it,
// receives the settings, the default palettes, the backups and the logs, instead
// of the folders of the computer. On a USB stick, the Windows portable version and
// the Linux AppImage then share them.
//
// The files of the stick are remembered relative to the folder that holds the data
// folder, so that the drive letter or the mount point does not matter.
class DataFolder {
public:
    static QString folderName() { return QStringLiteral("openjp-data"); }

    // Where the program is: the folder of the AppImage file when it runs from one,
    // the folder of the executable otherwise.
    static QString programFolder(const QString &applicationDir, const QString &appImage, const QString &appDir);
    // The data folder that serves a program in this folder; empty: there is none.
    static QString find(const QString &programFolder);

    // Chooses the data folder, at start-up; empty: the folders of the computer.
    static void use(const QString &folder);
    static QString path(); // empty: not in use
    static bool isUsed() { return !path().isEmpty(); }

    // A path as written in the data folder, and back. Unchanged when not in use.
    static QString stored(const QString &absolutePath);
    static QString resolved(const QString &storedPath);
    static Library stored(Library library);
    static Library resolved(Library library);
};

} // namespace ojp
