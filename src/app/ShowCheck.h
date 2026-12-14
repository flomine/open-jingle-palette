// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QString>
#include <QVector>

#include <atomic>
#include <functional>

namespace ojp {

// What a pre-show check found.
struct ShowCheckResult {
    struct Problem {
        QString where;   // "Act 1 — button 7 (Door)"
        QString message; // what is wrong
    };
    int sounds = 0;      // distinct local files examined
    int streams = 0;     // network sources, which cannot be checked in advance
    int buttons = 0;     // buttons with a sound
    QVector<Problem> problems;
    bool ok() const { return problems.isEmpty(); }
};

// Checks that every sound of the library exists and decodes, that start and end
// positions fit inside the sounds, and that groups and cues refer to buttons that
// exist. `progress(done, total)` is called as the files are read; `cancel` stops it.
ShowCheckResult checkShow(const Library &library, const std::function<void(int, int)> &progress = {},
                          const std::atomic<bool> *cancel = nullptr);

} // namespace ojp
