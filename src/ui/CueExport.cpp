// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "CueExport.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QTextDocument>

namespace ojp {

namespace {

struct CueText {
    Q_DECLARE_TR_FUNCTIONS(CueExport)
};

QString escaped(const QString &text)
{
    return text.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>"));
}

QString stepText(const Library &library, const CueStep &step)
{
    QString name = CueText::tr("(missing button)");
    const Library::Location where = library.locate(step.uid);
    if (where.valid()) {
        const Palette *palette = where.paletteId == library.hot.id ? &library.hot : nullptr;
        if (!palette) {
            const int index = library.indexOfId(where.paletteId);
            if (index >= 0)
                palette = &library.palettes[index];
        }
        if (palette)
            name = palette->jingles[where.slot].caption();
    }
    QString verb;
    switch (step.action) {
    case GroupAction::Play:
        verb = CueText::tr("Play");
        break;
    case GroupAction::Stop:
        verb = CueText::tr("Stop");
        break;
    case GroupAction::FadeTo:
        verb = CueText::tr("Fade to %1 dB").arg(QString::number(step.gainDb, 'f', 1));
        break;
    case GroupAction::FadeOut:
        verb = CueText::tr("Fade out");
        break;
    case GroupAction::Restart:
        verb = CueText::tr("Restart");
        break;
    case GroupAction::Devamp:
        verb = CueText::tr("Finish the repeated part of");
        break;
    }
    QString text = verb + QStringLiteral(" ") + name;
    if (step.delay > 0.0)
        text += CueText::tr(" (after %1 s)").arg(QString::number(step.delay, 'f', 1));
    return text;
}

} // namespace

QString cueListHtml(const Library &library, const QString &title)
{
    QString html = QStringLiteral(
        "<html><body style=\"font-family: sans-serif; font-size: 10pt;\"><h2>%1</h2>"
        "<table border=\"1\" cellspacing=\"0\" cellpadding=\"4\" width=\"100%\">"
        "<tr style=\"background-color: #dddddd;\"><th>%2</th><th>%3</th><th>%4</th><th>%5</th><th>%6</th><th>%7</th><th>%8</th></tr>")
                       .arg(escaped(title), CueText::tr("No."), CueText::tr("Cue"), CueText::tr("Script"),
                            CueText::tr("Cue line"), CueText::tr("What it does"), CueText::tr("Start"),
                            CueText::tr("Note"));
    for (const Cue &cue : library.cues) {
        QStringList actions;
        if (!cue.groupId.isEmpty()) {
            const Group *group = library.findGroup(cue.groupId);
            actions << CueText::tr("Group “%1”").arg(group ? group->name : QStringLiteral("?"));
        }
        for (const CueStep &step : cue.steps)
            actions << stepText(library, step);
        QString start = CueText::tr("GO");
        if (cue.follow == CueFollow::AfterStart)
            start = CueText::tr("%1 s after the previous cue starts").arg(QString::number(cue.followDelay, 'f', 1));
        else if (cue.follow == CueFollow::AfterEnd)
            start = CueText::tr("%1 s after the previous cue ends").arg(QString::number(cue.followDelay, 'f', 1));
        QStringList escapedActions;
        for (const QString &action : actions)
            escapedActions << escaped(action);
        html += QStringLiteral("<tr><td><b>%1</b></td><td>%2</td><td>%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>")
                    .arg(escaped(cue.number), escaped(cue.title), escaped(cue.script), escaped(cue.line),
                         escapedActions.join(QStringLiteral("<br>")), escaped(start), escaped(cue.note));
    }
    html += QStringLiteral("</table></body></html>");
    return html;
}

bool exportCueListPdf(const Library &library, const QString &title, const QString &fileName)
{
    QPdfWriter writer(fileName);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setPageMargins(QMarginsF(12, 12, 12, 12), QPageLayout::Millimeter);
    writer.setTitle(title);
    QTextDocument document;
    document.setHtml(cueListHtml(library, title));
    document.print(&writer);
    return QFileInfo(fileName).size() > 0;
}

} // namespace ojp
