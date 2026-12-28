// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>

namespace ojp {

// Checks that an installed or packaged program has everything it needs: codecs,
// translations, resources, plugins, and that the main window opens. Used on every
// package before a release is published.
//
// It works in a temporary data folder and without a sound card, so that it never
// touches the settings of the computer. The report goes to the standard output,
// and to `reportFile` when given (a Windows program has no standard output).
// Returns the exit code: 0 when everything is there.
int runSelfTest(const QString &reportFile);

} // namespace ojp
