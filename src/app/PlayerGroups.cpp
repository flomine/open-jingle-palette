// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// Linked sounds: the steps of a group, their delays and fades, and ducking.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <algorithm>
#include <utility>

namespace ojp {

using namespace playing;

const Jingle *Player::findJingle(const QString &paletteId, int slot) const
{
    const Palette *palette = nullptr;
    if (paletteId == m_hot.id)
        palette = &m_hot;
    else if (paletteId == m_palette.id)
        palette = &m_palette;
    else if (m_library) {
        const int index = m_library->indexOfId(paletteId);
        if (index >= 0)
            palette = &m_library->palettes[index];
    }
    if (!palette || slot < 0 || slot >= palette->size())
        return nullptr;
    return &palette->jingles[slot];
}

QVector<Player::Member> Player::membersOf(const QString &groupId) const
{
    QVector<Member> found;
    auto scan = [&](const Palette &palette) {
        for (int slot = 0; slot < palette.size(); ++slot) {
            const Jingle &jingle = palette.jingles[slot];
            if (jingle.groupId == groupId && !jingle.isEmpty())
                found.append({palette.id, slot, jingle});
        }
    };
    scan(m_palette);
    scan(m_hot);
    if (m_library) {
        for (const Palette &palette : m_library->palettes) {
            if (palette.id != m_palette.id)
                scan(palette);
        }
    }
    return found;
}

void Player::removeRamps(const QString &key)
{
    m_ramps.erase(std::remove_if(m_ramps.begin(), m_ramps.end(), [&](const Ramp &r) { return r.key == key; }),
                  m_ramps.end());
}

bool Player::isGroupActive(const QString &id) const
{
    if (!m_pendingSteps.value(id).isEmpty())
        return true;
    for (const Member &member : membersOf(id)) {
        if (member.jingle.groupAction != GroupAction::Play)
            continue;
        const Entry *entry = entryFor(keyFor(member.paletteId, member.slot));
        if (entry && entry->voice && entry->voice->isActive())
            return true;
    }
    return false;
}

void Player::toggleGroup(const QString &id)
{
    if (isGroupActive(id))
        stopGroup(id);
    else
        startGroup(id);
}

void Player::startGroup(const QString &id, OutputMask outputs)
{
    log::detail(QStringLiteral("Group started: %1").arg(id));
    QVector<Member> members = membersOf(id);
    if (members.isEmpty())
        return;
    if (outputs == 0 && m_library) {
        if (const Group *group = m_library->findGroup(id))
            outputs = group->outputs;
    }
    for (Member &member : members)
        member.outputs = outputs;
    m_pendingSteps.remove(id);
    if (m_autoMix) {
        // Auto mix fades the sounds that are not part of the group.
        QSet<QString> keep;
        for (const Member &member : std::as_const(members)) {
            if (member.jingle.groupAction == GroupAction::Play || member.jingle.groupAction == GroupAction::Devamp)
                keep.insert(keyFor(member.paletteId, member.slot));
        }
        fadeOutOthers(keep);
    }
    startMembers(members, id);
}

void Player::startMembers(QVector<Member> members, const QString &pendingKey)
{
    std::stable_sort(members.begin(), members.end(),
                     [](const Member &a, const Member &b) { return a.jingle.groupDelay < b.jingle.groupDelay; });
    const qint64 now = m_clock.elapsed();
    QVector<PendingStep> later;
    for (const Member &member : std::as_const(members)) {
        if (member.jingle.groupDelay <= 0.0)
            runStep(member); // no waiting: as fast as a single button
        else
            later.append({now + static_cast<qint64>(member.jingle.groupDelay * 1000.0), member});
    }
    if (!later.isEmpty())
        m_pendingSteps.insert(pendingKey, later);
}

void Player::stopGroup(const QString &id)
{
    m_pendingSteps.remove(id);
    for (const Member &member : membersOf(id)) {
        if (member.jingle.groupAction != GroupAction::Play)
            continue;
        const QString key = keyFor(member.paletteId, member.slot);
        removeRamps(key);
        Entry *entry = entryFor(key);
        if (entry && entry->voice && !entry->noStop)
            stopVoices(*entry);
    }
}

void Player::runStep(const Member &member)
{
    // The data may have changed while the step was waiting.
    const Jingle *current = findJingle(member.paletteId, member.slot);
    if (!current || current->isEmpty()
        || (!member.jingle.groupId.isEmpty() && current->groupId != member.jingle.groupId))
        return;
    Jingle jingle = *current;
    // The role comes from the group or the cue that started the step.
    jingle.groupAction = member.jingle.groupAction;
    jingle.groupDelay = member.jingle.groupDelay;
    jingle.groupGainDb = member.jingle.groupGainDb;
    jingle.groupFade = member.jingle.groupFade;
    const QString key = keyFor(member.paletteId, member.slot);
    const int fadeMs = jingle.groupFade > 0.0 ? static_cast<int>(jingle.groupFade * 1000.0) : m_fadeMs;
    Entry *entry = nullptr;
    switch (jingle.groupAction) {
    case GroupAction::Play:
        entry = ensureEntry(key, jingle);
        if (!entry || !entry->voice || entry->missing || entry->voice->hasError()) {
            emit soundProblem(tr("“%1” cannot play: %2")
                                  .arg(jingle.caption(),
                                       !entry || entry->missing
                                           ? tr("the file was not found")
                                           : QString::fromStdString(entry->voice->errorMessage())));
            return;
        }
        removeRamps(key);
        entry->levelDb = jingle.groupGainDb;
        entry->outputsOverride = member.outputs;
        applyJingle(*entry, jingle);
        startKey(key, false, false);
        break;
    case GroupAction::Restart:
        entry = ensureEntry(key, jingle);
        if (!entry || !entry->voice)
            return;
        removeRamps(key);
        startKey(key, false, true);
        entry->outputsOverride = member.outputs;
        applyOutputs(*entry);
        break;
    case GroupAction::Stop:
        removeRamps(key);
        if (Entry *e = entryFor(key); e && e->voice && !e->noStop)
            stopVoices(*e);
        break;
    case GroupAction::FadeOut:
        removeRamps(key);
        if (Entry *e = entryFor(key); e && e->voice && !e->noStop && e->voice->isActive() && !e->voice->isFadingOut())
            fadeOutVoices(*e, fadeMs);
        break;
    case GroupAction::Devamp:
        if (Entry *e = entryFor(key); e && e->voice)
            e->voice->devamp();
        break;
    case GroupAction::FadeTo:
        if (Entry *e = entryFor(key); e && e->voice && e->voice->isActive()) {
            removeRamps(key);
            m_ramps.append({key, e->levelDb, jingle.groupGainDb, m_clock.elapsed(), std::max(1, fadeMs)});
        }
        break;
    }
}

double Player::duckLevelDb(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    return entry ? entry->duckLevelDb : 0.0;
}

void Player::pollDucking(qint64 now)
{
    const double seconds = std::max<qint64>(0, now - m_lastDuckMs) / 1000.0;
    m_lastDuckMs = now;
    auto paletteOf = [](const QString &key) { return key.left(key.lastIndexOf(QLatin1Char(':'))); };

    bool anyDucker = false;
    for (const Entry &entry : std::as_const(m_entries)) {
        if (entry.duck && entry.voice && entry.voice->isActive())
            anyDucker = true;
    }
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        Entry &entry = it.value();
        if (!entry.voice || entry.duck || it.key() == kSignalKey || it.key() == kPreListenKey)
            continue;
        if (!entry.voice->isActive()) {
            if (entry.duckLevelDb != 0.0) {
                entry.duckLevelDb = 0.0;
                applyLevel(entry);
            }
            entry.duckPeakDb = 0.0;
            entry.duckSeen = false;
            continue;
        }
        // The strongest sound that is speaking over this one.
        double target = 0.0;
        int downMs = 0;
        int upMs = 0;
        if (anyDucker) {
            for (auto other = m_entries.constBegin(); other != m_entries.constEnd(); ++other) {
                const Entry &ducker = other.value();
                if (!ducker.duck || !ducker.voice || other.key() == it.key() || other.key() == kPreListenKey || !ducker.voice->isActive()
                    || ducker.voice->isPaused() || ducker.voice->isFadingOut())
                    continue;
                if (!ducker.duckGroupId.isEmpty()) {
                    if (entry.groupId != ducker.duckGroupId)
                        continue;
                } else if (ducker.duckPaletteOnly && paletteOf(other.key()) != paletteOf(it.key()))
                    continue;
                if (ducker.duckAmountDb < target) {
                    target = ducker.duckAmountDb;
                    downMs = ducker.duckDownMs;
                    upMs = ducker.duckUpMs;
                }
            }
        }
        double level = entry.duckLevelDb;
        if (!entry.duckSeen) {
            // A sound that starts under a voice starts lowered.
            entry.duckSeen = true;
            level = target;
            entry.duckPeakDb = target;
            entry.duckBackMs = upMs;
        } else if (target < level) {
            const double rate = downMs > 0 ? -target / (downMs / 1000.0) : 1e9; // dB per second
            level = std::max(target, level - rate * seconds);
            entry.duckPeakDb = std::min(entry.duckPeakDb, target);
            entry.duckBackMs = upMs;
        } else if (target > level) {
            const double rate = entry.duckBackMs > 0 ? -entry.duckPeakDb / (entry.duckBackMs / 1000.0) : 1e9;
            level = std::min(target, level + rate * seconds);
            if (level >= 0.0)
                entry.duckPeakDb = 0.0;
        }
        if (level != entry.duckLevelDb) {
            entry.duckLevelDb = level;
            applyLevel(entry);
        }
    }
}

void Player::pollGroups()
{
    const qint64 now = m_clock.elapsed();
    pollDucking(now);
    // Steps whose time has come. Running one may not touch the table being walked.
    QVector<Member> due;
    for (auto it = m_pendingSteps.begin(); it != m_pendingSteps.end();) {
        QVector<PendingStep> &steps = it.value();
        for (int i = 0; i < steps.size();) {
            if (steps[i].dueMs <= now) {
                due.append(steps[i].member);
                steps.removeAt(i);
            } else {
                ++i;
            }
        }
        if (steps.isEmpty())
            it = m_pendingSteps.erase(it);
        else
            ++it;
    }
    for (const Member &member : std::as_const(due))
        runStep(member);

    for (int i = 0; i < m_ramps.size();) {
        const Ramp ramp = m_ramps[i];
        Entry *entry = entryFor(ramp.key);
        if (!entry || !entry->voice || !entry->voice->isActive()) {
            m_ramps.removeAt(i);
            continue;
        }
        const double ratio = std::clamp(static_cast<double>(now - ramp.startMs) / ramp.lengthMs, 0.0, 1.0);
        entry->levelDb = ramp.fromDb + (ramp.toDb - ramp.fromDb) * ratio;
        applyLevel(*entry);
        if (ratio >= 1.0)
            m_ramps.removeAt(i);
        else
            ++i;
    }
}

} // namespace ojp
