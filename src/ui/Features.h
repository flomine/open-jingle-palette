// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>
#include <QStringList>

namespace ojp::feature {

// The parts of the program that can be switched off in the settings. A radio host has no use for
// the cue list and a stage manager none for the time signal: each person sees what they work with.
// Switching a part off only hides it; what it holds stays in the project.
inline const QString kCues = QStringLiteral("cues");
inline const QString kGroups = QStringLiteral("groups");
inline const QString kStream = QStringLiteral("stream");
inline const QString kTime = QStringLiteral("time");
inline const QString kHot = QStringLiteral("hot");
inline const QString kEffects = QStringLiteral("effects");
inline const QString kMidi = QStringLiteral("midi");
inline const QString kShow = QStringLiteral("show");

inline QStringList all()
{
    return {kCues, kGroups, kStream, kTime, kHot, kEffects, kMidi, kShow};
}

} // namespace ojp::feature
