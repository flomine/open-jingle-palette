// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QString>
#include <QVector>

namespace ojp {

// The cue list as a table for a spreadsheet: Number;Title;Script;Note;Starts;Wait.
// "Starts" is empty (only on GO), "start" or "end" (after the previous cue starts or ends);
// "Wait" is the delay in seconds. What a cue does (its buttons) is not in the table.
QString cuesToCsv(const QVector<Cue> &cues);

// Reads such a table. The separator (; , or tab) is guessed from the first line, quotes may
// hold separators and line breaks, and the header line is optional. Returns false when the
// text holds no cue at all.
bool cuesFromCsv(const QString &text, QVector<Cue> &cues);

struct CueMergeResult {
    int added = 0;
    int updated = 0;
};

// Puts the cues of a table into the list: a cue whose number is already there gets the new
// text, follow mode and wait but keeps what it does; the others are added at the end.
CueMergeResult mergeCues(QVector<Cue> &list, const QVector<Cue> &incoming);

} // namespace ojp
