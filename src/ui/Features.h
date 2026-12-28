// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QCoreApplication>
#include <QList>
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
inline const QString kOutputs = QStringLiteral("outputs");
inline const QString kShow = QStringLiteral("show");
inline const QString kPlayer = QStringLiteral("player");

// What the Features tab says about each part. To add a part: give it an identifier above and a line
// here, then hide it where applyFeatures() lists what each part controls.
struct Info {
    QString id;
    const char *title; // untranslated; the Features tab translates it
    const char *hint;
};

inline const QList<Info> &list()
{
    static const QList<Info> parts = {
        {kCues, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Cue list"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The Cues tab, the GO button, its keys and the display of the next cue")},
        {kGroups, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Linked sounds"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The Groups tab and the Group menu of the buttons")},
        {kStream, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Stream"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Playing an internet radio stream")},
        {kTime, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Time announce"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The Time tab and the time signals")},
        {kHot, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Hot jingles"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The row of jingles available whatever the palette")},
        {kEffects, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Volume and effects"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The “Volume and effects” window of a button")},
        {kMidi, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "MIDI"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Control from a MIDI keyboard, pad or console")},
        {kOutputs, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Several outputs"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The Outputs tab, the Output menu of the buttons and pre-listening on headphones")},
        {kShow, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Show mode"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The button that locks every editing action during a performance")},
        {kPlayer, QT_TRANSLATE_NOOP("ojp::FeaturesPage", "Music player of the computer"),
         QT_TRANSLATE_NOOP("ojp::FeaturesPage", "The button that pauses and resumes the music of another program")},
    };
    return parts;
}

inline QStringList all()
{
    QStringList ids;
    for (const Info &part : list())
        ids << part.id;
    return ids;
}

} // namespace ojp::feature
