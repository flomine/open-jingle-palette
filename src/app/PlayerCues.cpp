// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The cue list: GO and its undo, follow-ons, rehearsals, and the markers that fire cues.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <algorithm>
#include <utility>

namespace ojp {

using namespace playing;

// Markers before the place where the sound starts are not reached.
void Player::rewindMarkers(Entry &entry)
{
    const double first = entry.voice->start() + entry.voice->offset();
    entry.nextMarker = 0;
    while (entry.nextMarker < entry.markers.size() && entry.markers[entry.nextMarker].seconds < first)
        ++entry.nextMarker;
    entry.markersArmed = true;
    entry.startedMs = m_clock.elapsed();
}

Player::Member Player::memberForStep(const CueStep &step) const
{
    Member member;
    const Library::Location where = m_library ? m_library->locate(step.uid) : Library::Location();
    // The player's copies of the current palette and of the hot jingles are the most recent.
    Library::Location found = where;
    for (const Palette *palette : {&m_palette, &m_hot}) {
        for (int slot = 0; slot < palette->size(); ++slot) {
            if (palette->jingles[slot].uid == step.uid)
                found = {palette->id, slot};
        }
    }
    if (!found.valid())
        return member; // slot stays 0 with an empty jingle: the step does nothing
    member.paletteId = found.paletteId;
    member.slot = found.slot;
    if (const Jingle *jingle = findJingle(found.paletteId, found.slot))
        member.jingle = *jingle;
    member.jingle.groupId.clear();
    member.jingle.groupAction = step.action;
    member.jingle.groupDelay = step.delay;
    member.jingle.groupGainDb = step.gainDb;
    member.jingle.groupFade = step.fade;
    return member;
}

QVector<Player::Member> Player::membersOfCue(const Cue &cue) const
{
    QVector<Member> members;
    OutputMask outputs = cue.outputs;
    if (!cue.groupId.isEmpty()) {
        members = membersOf(cue.groupId);
        if (const Group *group = outputs == 0 ? m_library->findGroup(cue.groupId) : nullptr)
            outputs = group->outputs;
    } else {
        for (const CueStep &step : cue.steps) {
            const Member member = memberForStep(step);
            if (!member.jingle.isEmpty())
                members.append(member);
        }
    }
    for (Member &member : members)
        member.outputs = outputs;
    std::stable_sort(members.begin(), members.end(),
                     [](const Member &a, const Member &b) { return a.jingle.groupDelay < b.jingle.groupDelay; });
    return members;
}

int Player::resumeAt(int index)
{
    if (!m_library)
        return 0;
    index = std::clamp(index, 0, static_cast<int>(m_library->cues.size()));
    // Plays the show up to there without a sound, keeping what has no end.
    QStringList order;
    QHash<QString, Member> heard;
    for (int i = 0; i < index; ++i) {
        const QVector<Member> members = membersOfCue(m_library->cues[i]);
        if (m_autoMix) {
            QSet<QString> keep;
            for (const Member &member : members) {
                if (member.jingle.groupAction != GroupAction::Stop && member.jingle.groupAction != GroupAction::FadeOut)
                    keep.insert(keyFor(member.paletteId, member.slot));
            }
            for (const QString &key : QStringList(order)) {
                if (!keep.contains(key) && !heard.value(key).jingle.noStop) {
                    order.removeAll(key);
                    heard.remove(key);
                }
            }
        }
        for (const Member &member : members) {
            const QString key = keyFor(member.paletteId, member.slot);
            const bool sounding = heard.contains(key);
            switch (member.jingle.groupAction) {
            case GroupAction::Play:
            case GroupAction::Restart:
                order.removeAll(key);
                heard.remove(key);
                if (member.jingle.isEndless()) {
                    Member start = member;
                    if (member.jingle.groupAction == GroupAction::Restart)
                        start.jingle.groupGainDb = 0.0;
                    order.append(key);
                    heard.insert(key, start);
                }
                break;
            case GroupAction::FadeTo:
                if (sounding)
                    heard[key].jingle.groupGainDb = member.jingle.groupGainDb;
                break;
            case GroupAction::Stop:
            case GroupAction::FadeOut:
                if (sounding && member.jingle.noStop)
                    break; // a protected sound carries on, as in the show
                order.removeAll(key);
                heard.remove(key);
                break;
            case GroupAction::Devamp:
                if (sounding && member.jingle.hasLoopPart()) {
                    order.removeAll(key);
                    heard.remove(key);
                }
                break;
            }
        }
    }
    stopAll();
    setCueCursor(index);
    m_lastCue = index - 1;
    for (const QString &key : std::as_const(order)) {
        Member member = heard.value(key);
        member.jingle.groupAction = GroupAction::Play;
        member.jingle.groupDelay = 0.0;
        runStep(member);
    }
    emit cueChanged();
    return static_cast<int>(order.size());
}

void Player::setCueCursor(int index)
{
    const int count = m_library ? static_cast<int>(m_library->cues.size()) : 0;
    m_cueCursor = std::clamp(index, 0, count);
    m_followArmed = false; // moving the cursor by hand cancels a cue that waits to follow
    m_goUndoable = false;
    emit cueChanged();
}

void Player::fireCue(int index)
{
    const Cue &cue = m_library->cues[index];
    m_cueKeys.clear();
    m_cueFinishing.clear();
    m_cueGroup = cue.groupId;
    m_cueFiredMs = m_clock.elapsed();
    if (!cue.id.isEmpty())
        m_cueTimes.insert(cue.id, m_cueFiredMs);
    QVector<Member> members;
    if (!cue.groupId.isEmpty()) {
        startGroup(cue.groupId, cue.outputs);
        for (const Member &member : membersOf(cue.groupId)) {
            if (member.jingle.groupAction == GroupAction::Play)
                m_cueKeys.append(keyFor(member.paletteId, member.slot));
            else if (member.jingle.groupAction == GroupAction::Devamp)
                m_cueFinishing.append(keyFor(member.paletteId, member.slot));
        }
        return;
    }
    for (const CueStep &step : cue.steps) {
        Member member = memberForStep(step);
        member.outputs = cue.outputs;
        if (member.jingle.isEmpty())
            continue;
        members.append(member);
        if (step.action == GroupAction::Play || step.action == GroupAction::Restart)
            m_cueKeys.append(keyFor(member.paletteId, member.slot));
        else if (step.action == GroupAction::Devamp)
            m_cueFinishing.append(keyFor(member.paletteId, member.slot));
    }
    if (m_autoMix) {
        QSet<QString> keep(m_cueKeys.begin(), m_cueKeys.end());
        keep.unite(QSet<QString>(m_cueFinishing.begin(), m_cueFinishing.end()));
        fadeOutOthers(keep);
    }
    startMembers(members, QStringLiteral("cue"));
}

void Player::go()
{
    if (!m_library || m_cueCursor < 0 || m_cueCursor >= m_library->cues.size())
        return;
    const int index = m_cueCursor;
    m_followArmed = false;
    m_cueBeforeLast = m_lastCue;
    m_lastCue = index;
    m_cueCursor = index + 1;
    fireCue(index);
    m_goUndoable = true;
    armFollow();
    emit cueChanged();
}

void Player::pollMarkers()
{
    // Firing a cue may add or remove sounds: the table is walked first.
    QVector<QPair<QString, qint64>> reached;
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        Entry &entry = it.value();
        if (!isJingleKey(it.key()) || !entry.voice)
            continue;
        // A sound of a list that another one has taken over from, still fading under it.
        const bool left = !entry.leaving || !entry.leaving->isActive();
        while (!entry.leavingMarkers.isEmpty()
               && (left || entry.leavingMarkers.first().seconds <= entry.leaving->position()))
            reached.append({entry.leavingMarkers.takeFirst().cueId, entry.startedMs});
        if (!entry.markersArmed)
            continue;
        // A sound that got to its end by itself has passed all that was left, even a marker
        // on its very last instant, which no look at the position would have caught.
        const bool ended = !entry.voice->isActive() && !entry.voice->hasError();
        if (!ended && !entry.voice->isPlaying())
            continue;
        const double position = ended ? entry.voice->end() : entry.voice->position();
        while (entry.nextMarker < entry.markers.size()
               && (entry.markers[entry.nextMarker].seconds <= position + (ended ? 0.02 : 0.0)
                   || (ended && position <= 0.0)))
            reached.append({entry.markers[entry.nextMarker++].cueId, entry.startedMs});
        if (ended)
            entry.markersArmed = false;
    }
    for (const auto &[cueId, startedMs] : std::as_const(reached))
        fireMarkerCue(cueId, startedMs);
}

void Player::fireMarkerCue(const QString &cueId, qint64 soundStartedMs)
{
    const int index = m_library ? m_library->indexOfCue(cueId) : -1;
    if (index < 0)
        return;
    // The operator was faster: the cue was fired by hand since the sound started.
    if (const auto fired = m_cueTimes.constFind(cueId); fired != m_cueTimes.constEnd() && *fired >= soundStartedMs)
        return;
    log::detail(QStringLiteral("A marker fires the cue %1").arg(m_library->cues[index].label()));
    // The cursor goes after the cue, but never back.
    const int cursor = m_cueCursor;
    m_cueCursor = index;
    go();
    if (cursor > m_cueCursor) {
        m_cueCursor = cursor;
        m_followArmed = m_goUndoable = false;
        emit cueChanged();
    }
}

bool Player::undoGo()
{
    if (!canUndoGo())
        return false;
    m_followArmed = false;
    m_pendingSteps.remove(QStringLiteral("cue"));
    if (!m_cueGroup.isEmpty())
        m_pendingSteps.remove(m_cueGroup);
    for (const QString &key : std::as_const(m_cueKeys)) {
        removeRamps(key);
        Entry *entry = entryFor(key);
        if (entry && entry->voice && entry->voice->isActive() && !entry->voice->isFadingOut())
            fadeOutVoices(*entry, 120);
    }
    m_cueKeys.clear();
    m_cueGroup.clear();
    m_cueCursor = m_lastCue;
    m_lastCue = m_cueBeforeLast;
    m_goUndoable = false;
    emit cueChanged();
    return true;
}

void Player::armFollow()
{
    if (!m_library || m_cueCursor >= m_library->cues.size())
        return;
    const Cue &next = m_library->cues[m_cueCursor];
    if (next.follow == CueFollow::None)
        return;
    m_followArmed = true;
    m_followEndSeen = false;
    m_followWaitEnd = next.follow == CueFollow::AfterEnd;
    m_followDueMs = m_cueFiredMs + static_cast<qint64>(next.followDelay * 1000.0);
}

void Player::pollCues()
{
    if (!m_followArmed)
        return;
    const qint64 now = m_clock.elapsed();
    if (m_followWaitEnd) {
        // Wait until everything the previous cue started has ended.
        if (!m_pendingSteps.value(QStringLiteral("cue")).isEmpty() || now - m_cueFiredMs < 100)
            return;
        for (const QString &key : m_cueKeys + m_cueFinishing) {
            const Entry *entry = entryFor(key);
            if (entry && entry->voice && entry->voice->isActive())
                return;
        }
        if (!m_followEndSeen) {
            m_followEndSeen = true;
            m_followDueMs = now + static_cast<qint64>(m_library->cues[m_cueCursor].followDelay * 1000.0);
        }
    }
    if (now >= m_followDueMs) {
        m_followEndSeen = false;
        go();
    }
}

void Player::fadeAll(double seconds)
{
    m_pendingSteps.clear();
    m_ramps.clear();
    m_followArmed = false;
    const int ms = std::max(1, static_cast<int>(seconds * 1000.0));
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it.key() == kStreamKey || it.key() == kPreListenKey || !it->voice)
            continue;
        if (it->voice->isActive() && !it->voice->isFadingOut())
            fadeOutVoices(*it, ms);
    }
    emit cueChanged();
}

} // namespace ojp
