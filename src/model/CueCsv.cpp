// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "model/CueCsv.h"

#include <QStringList>

#include <algorithm>

namespace ojp {

namespace {

constexpr QChar kSeparator = QLatin1Char(';');

QString quoted(const QString &value)
{
    if (!value.contains(kSeparator) && !value.contains(QLatin1Char('"')) && !value.contains(QLatin1Char('\n'))
        && !value.contains(QLatin1Char('\r')))
        return value;
    QString out = value;
    out.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + out + QLatin1Char('"');
}

QChar guessSeparator(const QString &text)
{
    // Count outside quotes on the first line.
    int counts[3] = {0, 0, 0};
    const QChar candidates[3] = {QLatin1Char(';'), QLatin1Char('\t'), QLatin1Char(',')};
    bool inQuotes = false;
    for (QChar c : text) {
        if (c == QLatin1Char('"'))
            inQuotes = !inQuotes;
        else if (!inQuotes && (c == QLatin1Char('\n') || c == QLatin1Char('\r')))
            break;
        else if (!inQuotes) {
            for (int i = 0; i < 3; ++i)
                counts[i] += c == candidates[i] ? 1 : 0;
        }
    }
    int best = 0;
    for (int i = 1; i < 3; ++i) {
        if (counts[i] > counts[best])
            best = i;
    }
    return candidates[best];
}

QVector<QStringList> parseRows(const QString &text, QChar separator)
{
    QVector<QStringList> rows;
    QStringList row;
    QString field;
    bool inQuotes = false;
    bool any = false; // something was read on this row
    auto endField = [&] {
        row << field;
        field.clear();
    };
    auto endRow = [&] {
        endField();
        if (any)
            rows << row;
        row.clear();
        any = false;
    };
    for (int i = 0; i < text.size(); ++i) {
        const QChar c = text[i];
        if (inQuotes) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < text.size() && text[i + 1] == QLatin1Char('"')) {
                    field += c;
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else if (c == QLatin1Char('"')) {
            inQuotes = true;
            any = true;
        } else if (c == separator) {
            endField();
            any = true;
        } else if (c == QLatin1Char('\n') || c == QLatin1Char('\r')) {
            if (c == QLatin1Char('\r') && i + 1 < text.size() && text[i + 1] == QLatin1Char('\n'))
                ++i;
            endRow();
        } else {
            field += c;
            any = true;
        }
    }
    if (any || !field.isEmpty())
        endRow();
    return rows;
}

bool isHeader(const QStringList &row)
{
    if (row.isEmpty())
        return false;
    const QString first = row[0].trimmed().toLower();
    return first == QLatin1String("number") || first == QLatin1String("no") || first == QLatin1String("no.")
           || first == QLatin1String("n°") || first == QLatin1String("numéro") || first == QLatin1String("numero")
           || first == QLatin1String("nummer") || first == QLatin1String("#");
}

} // namespace

QString cuesToCsv(const QVector<Cue> &cues)
{
    QString out = QStringLiteral("Number;Title;Script;Note;Starts;Wait;Cue line\r\n");
    for (const Cue &cue : cues) {
        const QString starts = cue.follow == CueFollow::AfterStart ? QStringLiteral("start")
                               : cue.follow == CueFollow::AfterEnd ? QStringLiteral("end")
                                                                    : QString();
        const QString wait = cue.follow == CueFollow::None ? QString() : QString::number(cue.followDelay, 'g', 6);
        out += quoted(cue.number) + kSeparator + quoted(cue.title) + kSeparator + quoted(cue.script) + kSeparator
               + quoted(cue.note) + kSeparator + starts + kSeparator + wait + kSeparator
               + quoted(cue.line) + QStringLiteral("\r\n");
    }
    return out;
}

bool cuesFromCsv(const QString &input, QVector<Cue> &cues)
{
    QString text = input;
    if (text.startsWith(QChar(0xFEFF))) // the mark that Excel puts first
        text.remove(0, 1);
    cues.clear();
    QVector<QStringList> rows = parseRows(text, guessSeparator(text));
    if (!rows.isEmpty() && isHeader(rows.first()))
        rows.removeFirst();
    for (const QStringList &row : std::as_const(rows)) {
        auto cell = [&row](int i) {
            QString value = i < row.size() ? row[i].trimmed() : QString();
            return value.replace(QStringLiteral("\r\n"), QStringLiteral("\n")).replace(QLatin1Char('\r'), QLatin1Char('\n'));
        };
        Cue cue;
        cue.number = cell(0);
        cue.title = cell(1);
        cue.script = cell(2);
        cue.note = cell(3);
        const QString starts = cell(4).toLower();
        if (starts == QLatin1String("start"))
            cue.follow = CueFollow::AfterStart;
        else if (starts == QLatin1String("end"))
            cue.follow = CueFollow::AfterEnd;
        QString wait = cell(5);
        wait.replace(QLatin1Char(','), QLatin1Char('.'));
        cue.followDelay = cue.follow == CueFollow::None ? 0.0 : std::max(0.0, wait.toDouble());
        cue.line = cell(6);
        if (cue.number.isEmpty() && cue.title.isEmpty() && cue.script.isEmpty() && cue.note.isEmpty()
            && cue.line.isEmpty())
            continue;
        cues.append(cue);
    }
    return !cues.isEmpty();
}

CueMergeResult mergeCues(QVector<Cue> &list, const QVector<Cue> &incoming)
{
    CueMergeResult result;
    for (const Cue &cue : incoming) {
        int found = -1;
        if (!cue.number.isEmpty()) {
            for (int i = 0; i < list.size(); ++i) {
                if (list[i].number == cue.number) {
                    found = i;
                    break;
                }
            }
        }
        if (found < 0) {
            list.append(cue);
            ++result.added;
            continue;
        }
        Cue &target = list[found];
        target.title = cue.title;
        target.script = cue.script;
        target.note = cue.note;
        if (!cue.line.isEmpty()) // spreadsheets made before 1.10 have no such column
            target.line = cue.line;
        target.follow = cue.follow;
        target.followDelay = cue.followDelay;
        ++result.updated;
    }
    return result;
}

} // namespace ojp
