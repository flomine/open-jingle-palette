// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>

// What the files of Player share.
namespace ojp::playing {

inline constexpr int kTickMs = 25;
// The names of the sounds the player holds.
inline const QString kJinglePrefix = QStringLiteral("jingle:");
inline const QString kHotPrefix = QStringLiteral("hot:");
inline const QString kSignalKey = QStringLiteral("announce:signal");
inline const QString kAnnounceJingleKey = QStringLiteral("announce:jingle");
inline const QString kStreamKey = QStringLiteral("stream");
inline const QString kPreListenKey = QStringLiteral("prelisten");

inline bool isLocalPath(const QString &path)
{
    return !path.contains(QLatin1String("://"));
}

} // namespace ojp::playing
