// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Project.h"

#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

namespace ojp {

// What it takes to gather every sound of a project in one folder.
struct CollectPlan {
    struct Item {
        QString source;
        QString target;
        qint64 size = 0;
        bool needsCopy = true; // false: already there (same place, or a copy with the same content)
    };
    QVector<Item> items;     // each sound file once, even when several buttons use it
    QStringList missing;     // sounds that cannot be found; they are left as they are
    qint64 bytesToCopy = 0;
    QString folder;          // where the sounds go

    int copyCount() const;
};

struct CollectResult {
    int copied = 0;
    bool cancelled = false;
    QStringList errors; // files that could not be copied
};

// Plans the copy of every local sound of the project into `folder`. Files
// keep their name; when two different files have the same name, the second
// gets " (2)" and so on. Nothing is written.
CollectPlan planCollect(const Project &project, const QString &folder);

// Copies the files of the plan, never overwriting anything. `progress` is
// called before each file with (done, total) and returns false to stop.
CollectResult runCollect(const CollectPlan &plan, const std::function<bool(int, int)> &progress = {});

// Points the buttons of the project to the copies and makes `plan.folder`
// the sound folder. Call it when runCollect finished without errors.
// Returns the number of buttons that changed.
int applyCollect(Project &project, const CollectPlan &plan);

} // namespace ojp
