// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Palette.h"

#include <QJsonObject>
#include <QString>

#include <functional>

namespace ojp {

// A show: its palettes and hot jingles, the folder its sounds live in, and
// the settings that belong to the show. It is stored in one `.ojp` file.
//
// In memory every path is absolute, so the rest of the program does not care
// about projects. In the file, the sounds inside the sound root folder are
// stored relative to it, and the sound root itself relative to the project
// file, so that the whole show can be moved to another computer as long as the
// sounds keep their place inside the project folder.
class Project {
public:
    static constexpr int kFormatVersion = 1;
    static QString fileExtension() { return QStringLiteral("ojp"); }

    Library library;
    // Absolute path of the folder holding the sounds; empty: sounds are stored
    // with their absolute path.
    QString soundRoot;
    // Palette shown when the project is opened.
    QString currentPalette;
    // Settings of the show (play modes, hot jingle rows...), free-form.
    QJsonObject settings;
    // Absolute path of the project file; empty until it has been saved.
    QString fileName;

    // Calls `visit` for every button of every palette and for the hot jingles.
    void forEachJingle(const std::function<void(Jingle &)> &visit);

    QByteArray toJson(const QString &projectFile) const;
    bool fromJson(const QByteArray &data, const QString &projectFile, QString *error = nullptr);
    bool load(const QString &file, QString *error = nullptr);
    // Writes the file, computing the fingerprints of the sounds that have none.
    bool save(const QString &file, QString *error = nullptr);

    // "size-hash" of a local file (the hash covers its first and last 64 KiB),
    // empty if the file cannot be read. Two copies of a file have the same
    // fingerprint whatever their names.
    static QString fingerprint(const QString &path);

    // The way a path is written in the file, and the way back.
    static QString storedPath(const QString &absolutePath, const QString &soundRoot);
    static QString resolvedPath(const QString &storedPath, const QString &soundRoot);
};

} // namespace ojp
