// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QString>

namespace ojp {

// The cue list of a show as an HTML table, ready to print.
QString cueListHtml(const Library &library, const QString &title);

// Writes the cue list as a PDF for the stage manager (A4, landscape).
bool exportCueListPdf(const Library &library, const QString &title, const QString &fileName);

} // namespace ojp
