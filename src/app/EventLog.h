// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace ojp {

// A plain text log of what happens during a session (start, project opened,
// sounds that could not play, audio device lost), easy to attach to a bug
// report. The file is cut to its last part when it gets large.
class EventLog {
public:
    // Chooses the file; empty turns the log off.
    static void setFile(const QString &fileName);
    static QString file();
    static void log(const QString &message);
    // The last `count` lines.
    static QStringList tail(int count);
};

// Detects that the previous session did not end properly. A marker file exists
// while the program runs and is removed when it closes normally.
class Session {
public:
    struct Previous {
        bool crashed = false;
        QString started;  // when the session that did not end began
        QString project;  // the project it had open
    };
    // Looks for the marker of an earlier session, then writes ours.
    static Previous begin(const QString &markerFile, const QString &project);
    // Called when a project is opened or closed, so that the marker says which.
    static void update(const QString &project);
    // Normal end of the session.
    static void end();
    // Copies the files that exist among `sources` into `folder` as "after-crash-<time>-<name>", so that
    // they are kept as the crash left them. Returns the paths of the copies.
    static QStringList keepCopies(const QStringList &sources, const QString &folder);
};

} // namespace ojp
