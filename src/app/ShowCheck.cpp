// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "ShowCheck.h"

#include "audio/Decoder.h"
#include "audio/Engine.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QHash>

#include <algorithm>
#include <vector>

namespace ojp {

namespace {

struct CheckText {
    Q_DECLARE_TR_FUNCTIONS(ShowCheck)
};

struct FileState {
    bool ok = false;
    double duration = 0.0;
    QString error;
};

QString where(const Palette &palette, int slot, bool hot, const Jingle &jingle)
{
    const QString name = hot ? CheckText::tr("Hot jingles") : palette.name;
    const QString place = hot ? QStringLiteral("H%1").arg(slot + 1) : QString::number(slot + 1);
    return CheckText::tr("%1 — button %2 (%3)").arg(name, place, jingle.caption());
}

FileState examine(const QString &path)
{
    FileState state;
    if (!QFileInfo(path).isFile()) {
        state.error = CheckText::tr("the file was not found");
        return state;
    }
    Decoder decoder;
    std::string error;
    if (!decoder.open(path.toUtf8().toStdString(), Engine::kSampleRate, &error)) {
        state.error = CheckText::tr("the file cannot be decoded (%1)").arg(QString::fromStdString(error));
        return state;
    }
    state.duration = decoder.duration();
    // Decode a little: an openable file can still be broken.
    std::vector<float> block(4096 * Decoder::kChannels);
    if (decoder.read(block.data(), 4096) < 0) {
        state.error = CheckText::tr("the sound is damaged");
        return state;
    }
    state.ok = true;
    return state;
}

} // namespace

ShowCheckResult checkShow(const Library &library, const std::function<void(int, int)> &progress,
                          const std::atomic<bool> *cancel)
{
    ShowCheckResult result;
    // The distinct local files, to read each once.
    QStringList files;
    auto collect = [&](const Palette &palette) {
        for (const Jingle &jingle : palette.jingles) {
            if (jingle.isEmpty())
                continue;
            ++result.buttons;
            for (const QString &path : jingle.paths()) {
                if (!Decoder::isUrl(path.toStdString()) && !files.contains(path))
                    files << path;
            }
        }
    };
    for (const Palette &palette : library.palettes)
        collect(palette);
    collect(library.hot);
    result.sounds = static_cast<int>(files.size());

    QHash<QString, FileState> states;
    int done = 0;
    for (const QString &file : std::as_const(files)) {
        if (cancel && cancel->load())
            return result;
        states.insert(file, examine(file));
        if (progress)
            progress(++done, static_cast<int>(files.size()));
    }

    auto check = [&](const Palette &palette, bool hot) {
        for (int slot = 0; slot < palette.size(); ++slot) {
            const Jingle &jingle = palette.jingles[slot];
            if (jingle.isEmpty())
                continue;
            for (const Jingle::Track &track : jingle.tracks) {
                if (const auto state = states.constFind(track.path); state != states.constEnd() && !state->ok)
                    result.problems.append({where(palette, slot, hot, jingle),
                                            QStringLiteral("%1: %2").arg(QFileInfo(track.path).fileName(), state->error)});
            }
            if (Decoder::isUrl(jingle.path.toStdString())) {
                ++result.streams;
                continue;
            }
            const FileState &state = states[jingle.path];
            if (!state.ok) {
                result.problems.append({where(palette, slot, hot, jingle), state.error});
                continue;
            }
            if (state.duration > 0.0 && jingle.startSeconds >= state.duration)
                result.problems.append({where(palette, slot, hot, jingle),
                                        CheckText::tr("the start position (%1 s) is beyond the end of the sound (%2 s)")
                                            .arg(jingle.startSeconds)
                                            .arg(state.duration, 0, 'f', 1)});
            else if (jingle.endSeconds > 0.0 && jingle.endSeconds <= jingle.startSeconds)
                result.problems.append({where(palette, slot, hot, jingle),
                                        CheckText::tr("the end position is before the start position")});
            if (!jingle.groupId.isEmpty() && !library.findGroup(jingle.groupId))
                result.problems.append({where(palette, slot, hot, jingle), CheckText::tr("its group does not exist")});
        }
    };
    for (const Palette &palette : library.palettes)
        check(palette, false);
    check(library.hot, true);

    // Groups and cues must have something to do.
    for (const Group &group : library.groups) {
        if (library.memberCount(group.id) == 0)
            result.problems.append({CheckText::tr("Group “%1”").arg(group.name), CheckText::tr("it has no button")});
    }
    for (const Cue &cue : library.cues) {
        const QString label = CheckText::tr("Cue %1").arg(cue.label());
        if (!cue.groupId.isEmpty() && !library.findGroup(cue.groupId))
            result.problems.append({label, CheckText::tr("its group does not exist")});
        if (cue.groupId.isEmpty() && cue.steps.isEmpty())
            result.problems.append({label, CheckText::tr("it does nothing")});
        for (const CueStep &step : cue.steps) {
            if (!library.locate(step.uid).valid())
                result.problems.append({label, CheckText::tr("an action refers to a button that no longer exists")});
        }
    }
    return result;
}

} // namespace ojp
