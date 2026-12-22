// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "Palette.h"

#include <QString>
#include <QVector>

namespace ojp {

// Reads the "palette.ini" file of Jingle Palette 4.x for Windows.
//
// Each palette is an INI section; each button has up to three keys:
//   Path_<n>  file path, absolute or relative to the program folder
//   Volm_<n>  volume from 0 to 100 (linear)
//   Loop_<n>  0, or 255 for looped buttons
//
// Windows paths are converted for the current system. Relative paths and
// paths that do not exist are looked up next to the INI file, ignoring
// letter case, so that a copied Jingle Palette folder works as-is.
struct LegacyImportResult {
    QVector<Palette> palettes;
    int jingleCount = 0;
    int missingCount = 0;
    QString error;
};

LegacyImportResult importLegacyPalettes(const QString &iniFileName);

// Exposed for tests: resolves a path found in a legacy palette.
QString resolveLegacyPath(const QString &rawPath, const QString &baseDir);

} // namespace ojp
