// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The buttons and the sounds behind them; the other parts of Player are in Player*.cpp.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <QFileInfo>
#include <QRandomGenerator>

#include <algorithm>

namespace ojp {

using namespace playing;

namespace {

constexpr int kSyncEveryTicks = 10;

} // namespace

Player::Player(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &Player::poll);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.start(kTickMs);
    m_clock.start();
}

Player::~Player()
{
    m_timer.stop();
    m_engine.stop();
    for (Entry &entry : m_entries) {
        dropVoice(entry.leaving);
        dropVoice(entry.next);
        dropVoice(entry.voice);
    }
    m_entries.clear();
}

QString Player::keyFor(const QString &paletteId, int slot) const
{
    if (paletteId == m_hot.id)
        return kHotPrefix + QString::number(slot);
    return kJinglePrefix + paletteId + QLatin1Char(':') + QString::number(slot);
}

QString Player::keyFor(int slot) const
{
    if (isHotSlot(slot))
        return kHotPrefix + QString::number(slot - kFirstHotSlot);
    return kJinglePrefix + m_palette.id + QLatin1Char(':') + QString::number(slot);
}

const Jingle &Player::jingleAt(int slot) const
{
    static const Jingle none;
    if (slot >= 0 && slot < m_palette.size())
        return m_palette.jingles[slot];
    if (isHotSlot(slot))
        return m_hot.jingles[slot - kFirstHotSlot];
    return none;
}

bool Player::isJingleKey(const QString &key) const
{
    return key.startsWith(kJinglePrefix) || key.startsWith(kHotPrefix) || key == kAnnounceJingleKey;
}

Player::Entry *Player::entryFor(const QString &key)
{
    auto it = m_entries.find(key);
    return it == m_entries.end() ? nullptr : &it.value();
}

const Player::Entry *Player::entryFor(const QString &key) const
{
    auto it = m_entries.constFind(key);
    return it == m_entries.constEnd() ? nullptr : &it.value();
}

void Player::applyJingle(Entry &entry, const Jingle &button)
{
    if (entry.jingle.loop != button.loop || entry.jingle.listMode != button.listMode) {
        dropVoice(entry.next); // another sound may come next
        entry.nextKnown = false;
    }
    entry.jingle = button;
    const Jingle jingle = button.forTrack(entry.track);
    entry.title = jingle.caption();
    if (button.hasList() && !button.label.trimmed().isEmpty())
        entry.title += QStringLiteral(" — ") + jingle.displayName();
    entry.noStop = jingle.noStop;
    entry.speed = jingle.effects.hasSpeedChange() ? jingle.effects.speed() : 1.0;
    if (!entry.voice)
        return;
    entry.baseDb = jingle.effectiveGainDb(m_normalizeTarget);
    entry.effects = jingle.effects;
    entry.duck = jingle.duck;
    entry.duckAmountDb = std::min(0.0, jingle.duckDb);
    entry.duckDownMs = static_cast<int>(jingle.duckDown * 1000.0);
    entry.duckUpMs = static_cast<int>(jingle.duckUp * 1000.0);
    entry.duckPaletteOnly = jingle.duckPaletteOnly;
    entry.duckGroupId = jingle.duckGroupId;
    entry.groupId = jingle.groupId;
    entry.outputs = jingle.outputs;
    applyOutputs(entry);
    applyLevel(entry);
    entry.voice->setLoop(jingle.loop && !button.isPlaylist());
    applyPositions(*entry.voice, jingle);
    QVector<Marker> markers;
    if (!jingle.effects.reverse) {
        for (const Marker &marker : jingle.markers) {
            if (!marker.cueId.isEmpty())
                markers.append(marker);
        }
    }
    if (markers != entry.markers) {
        // Edited while the sound plays: those behind are not fired.
        const double position = entry.voice->isActive() ? entry.voice->position() : 0.0;
        entry.markers = markers;
        entry.nextMarker = 0;
        while (entry.nextMarker < markers.size() && markers[entry.nextMarker].seconds < position)
            ++entry.nextMarker;
    }
    sendEffects(entry);
}

void Player::applyPositions(Voice &voice, const Jingle &jingle) const
{
    voice.setStart(jingle.startSeconds);
    voice.setEnd(jingle.endSeconds);
    voice.setOffset(jingle.offsetSeconds);
    voice.setLoopPart(jingle.loopFrom, jingle.loopTo, jingle.loopCount);
}

Effects Player::effectsFor(const Entry &entry, bool first, bool followed) const
{
    Effects fx = entry.effects;
    fx.pitch = std::clamp(fx.pitch + entry.varyPitch, -Effects::kMaxPitchSemitones, Effects::kMaxPitchSemitones);
    if (entry.jingle.isPlaylist()) {
        // The fades of the button are those of the whole list.
        if (!first)
            fx.fadeIn = 0.0;
        if (followed)
            fx.fadeOut = 0.0;
    }
    return fx;
}

void Player::sendEffects(Entry &entry)
{
    Effects fx = effectsFor(entry, entry.crossIn < 0.0, entry.next && entry.jingle.isPlaylist());
    if (entry.crossIn > 0.0)
        fx.fadeIn = entry.crossIn;
    entry.voice->setEffects(fx);
}

void Player::applyLevel(Entry &entry)
{
    const double added = entry.varyDb + entry.levelDb + entry.duckLevelDb;
    if (entry.voice)
        entry.voice->setGain(static_cast<float>(gainFromDb(entry.baseDb + added)));
    if (entry.leaving)
        entry.leaving->setGain(static_cast<float>(gainFromDb(entry.leavingBaseDb + added)));
}

Player::Entry *Player::ensureEntry(const QString &key, const Jingle &jingle)
{
    if (jingle.isEmpty())
        return nullptr;
    if (Entry *existing = entryFor(key)) {
        if (existing->sources == jingle.paths()) {
            applyJingle(*existing, jingle);
            return existing;
        }
        // A different sound was assigned. Never cut a sound that is on air.
        if (existing->voice && existing->voice->isActive())
            return existing;
        releaseEntry(key);
    }

    Entry entry;
    entry.sources = jingle.paths();
    entry.jingle = jingle;
    entry.crossIn = -1.0;
    entry.track = std::max(0, jingle.hasList() ? chooseTrack(entry, false) : 0);
    for (int track = 0; track < jingle.trackCount(); ++track) {
        const QString path = jingle.trackPath(track);
        if (isLocalPath(path) && !QFileInfo(path).isFile()) {
            entry.missing = entry.missing || track == entry.track;
            log::warning(QStringLiteral("Sound file not found: %1").arg(path));
        }
    }
    if (!entry.missing)
        entry.voice = makeVoice(jingle.trackPath(entry.track), &entry.error);
    applyJingle(entry, jingle);
    return &m_entries.insert(key, entry).value();
}

void Player::releaseEntry(const QString &key)
{
    auto it = m_entries.find(key);
    if (it == m_entries.end())
        return;
    dropVoice(it->leaving);
    dropVoice(it->next);
    dropVoice(it->voice);
    m_entries.erase(it);
    m_startOrder.removeAll(key);
}

void Player::setPalette(const Palette &palette)
{
    m_palette = palette;
    syncPalette();
}

void Player::setHotJingles(const Palette &hot)
{
    m_hot = hot;
    syncPalette();
}

void Player::setLibrary(const Library *library)
{
    m_library = library;
    syncPalette();
}

void Player::reloadSound(const QString &path)
{
    QStringList stale;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        if (it->sources.contains(path) && isJingleKey(it.key()) && !(it->voice && it->voice->isActive()))
            stale.append(it.key());
    }
    for (const QString &key : stale)
        releaseEntry(key);
    if (!stale.isEmpty())
        syncPalette(); // makes them again at once, now from memory
}

void Player::setNormalizeTarget(double lufs)
{
    if (lufs == m_normalizeTarget)
        return;
    m_normalizeTarget = lufs;
    syncPalette();
}

void Player::syncPalette()
{
    auto sync = [this](int slot) {
        const QString key = keyFor(slot);
        const Jingle &jingle = jingleAt(slot);
        if (jingle.isEmpty()) {
            const Entry *entry = entryFor(key);
            if (entry && !(entry->voice && entry->voice->isActive()))
                releaseEntry(key);
        } else {
            ensureEntry(key, jingle);
        }
    };
    for (int slot = 0; slot < m_palette.size(); ++slot)
        sync(slot);
    for (int i = 0; i < kHotSlots; ++i)
        sync(kFirstHotSlot + i);

    // The members of groups in other palettes are kept ready, so that a group
    // starts as fast as a single button.
    QSet<QString> groupKeys;
    if (m_library && !m_library->groups.isEmpty()) {
        for (const Palette &palette : m_library->palettes) {
            if (palette.id == m_palette.id)
                continue;
            for (int slot = 0; slot < palette.size(); ++slot) {
                const Jingle &jingle = palette.jingles[slot];
                if (jingle.groupId.isEmpty() || jingle.isEmpty())
                    continue;
                const QString key = keyFor(palette.id, slot);
                groupKeys.insert(key);
                ensureEntry(key, jingle);
            }
        }
    }

    // Free the sounds of other palettes once they are silent, and those of
    // buttons that left the current palette (a row was deleted).
    const QString currentPrefix = kJinglePrefix + m_palette.id + QLatin1Char(':');
    QStringList unused;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        if (!it.key().startsWith(kJinglePrefix) || (it->voice && it->voice->isActive()) || groupKeys.contains(it.key()))
            continue;
        if (!it.key().startsWith(currentPrefix) || it.key().mid(currentPrefix.size()).toInt() >= m_palette.size())
            unused.append(it.key());
    }
    for (const QString &key : unused)
        releaseEntry(key);

    // Edits are heard at once in the headphones too.
    if (Entry *entry = entryFor(kPreListenKey)) {
        const int at = m_preListenKey.lastIndexOf(QLatin1Char(':')) + 1;
        const QString prefix = m_preListenKey.left(at);
        const Palette &palette = prefix == kHotPrefix ? m_hot : m_palette;
        const int slot = QStringView(m_preListenKey).mid(at).toInt();
        if ((prefix == kHotPrefix || prefix == currentPrefix) && slot < palette.size()
            && palette.jingles[slot].paths() == entry->sources)
            applyJingle(*entry, palette.jingles[slot]);
    }
}

Player::SlotInfo Player::slotInfo(int slot) const
{
    SlotInfo info;
    if (jingleAt(slot).isEmpty())
        return info;
    const Entry *entry = entryFor(keyFor(slot));
    if (!entry || entry->missing) {
        info.state = SlotState::Missing;
        return info;
    }
    if (!entry->voice) {
        info.state = SlotState::Error;
        info.error = entry->error;
        return info;
    }
    const Voice &voice = *entry->voice;
    info.track = entry->track;
    info.followed = entry->next && entry->jingle.isPlaylist();
    info.duration = voice.duration();
    info.position = voice.position();
    info.start = voice.start();
    info.end = voice.end();
    info.remaining = voice.remaining();
    const double speed = voice.isActive() ? voice.speed() : entry->speed;
    double length = info.end - info.start;
    if (const Jingle jingle = jingleAt(slot).forTrack(entry->track); jingle.hasLoopPart() && jingle.loopCount > 1)
        length += (jingle.loopCount - 1) * (jingle.loopTo - jingle.loopFrom);
    info.length = speed > 0.0 ? std::max(0.0, length) / speed : 0.0;
    info.fadingOut = voice.isFadingOut();
    info.endless = voice.isEndless() || (entry->jingle.isPlaylist() && entry->jingle.loop);
    info.vamping = voice.isVamping();
    if (voice.hasError()) {
        info.state = SlotState::Error;
        info.error = QString::fromStdString(voice.errorMessage());
    } else if (voice.isPlaying()) {
        info.state = SlotState::Playing;
    } else if (voice.isPaused()) {
        info.state = SlotState::Paused;
    } else if (!voice.isLoaded()) {
        info.state = SlotState::Loading;
    } else {
        info.state = voice.isActive() ? SlotState::Playing : SlotState::Ready;
    }
    return info;
}

bool Player::isAnythingOnAir() const
{
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it.key() != kPreListenKey && it->voice && it->voice->isActive())
            return true;
    }
    return streamState() == StreamState::Playing;
}

bool Player::isSlotActive(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    return entry && entry->voice && entry->voice->isActive();
}

void Player::setAutoRepeat(bool on)
{
    m_autoRepeat = on;
    if (on)
        m_touchPlay = false; // the two modes exclude each other
}

void Player::setTouchPlay(bool on)
{
    m_touchPlay = on;
    if (on)
        m_autoRepeat = false;
}

void Player::noteStarted(const QString &key)
{
    m_startOrder.removeAll(key);
    m_startOrder.append(key);
}

void Player::fadeOutOthers(const QSet<QString> &keep)
{
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (keep.contains(it.key()) || !isJingleKey(it.key()) || !it->voice || it->noStop)
            continue;
        if (it->voice->isActive() && !it->voice->isFadingOut())
            fadeOutVoices(*it, m_fadeMs);
    }
}

void Player::startKey(const QString &key, bool fadeOthers, bool resetLevel)
{
    Entry *entry = entryFor(key);
    if (!entry || !entry->voice || entry->voice->hasError())
        return;
    if (resetLevel) {
        // A group may have lowered this sound; a press of its own starts it normally.
        removeRamps(key);
        if (entry->levelDb != 0.0) {
            entry->levelDb = 0.0;
            applyLevel(*entry);
        }
        if (entry->outputsOverride) {
            entry->outputsOverride = 0;
            applyOutputs(*entry);
        }
    }
    if (fadeOthers)
        fadeOutOthers({key});
    // The variation is rolled while the sound is idle (see pollVariation), so that it is
    // already in the buffer when the button is pressed; here only if it came too late.
    if (entry->varyDue || entry->voice->isActive())
        rollVariation(*entry);
    restartEntry(*entry);
    entry->varyDue = true;
    noteStarted(key);
}

// Rolls the next random variation of every idle sound that has one. A change of pitch makes
// the sound read again, which takes a few milliseconds: that must not happen at the press.
void Player::pollVariation()
{
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        Entry &entry = it.value();
        if (!entry.varyDue || !entry.voice || entry.voice->isActive())
            continue;
        entry.varyDue = false;
        if (entry.effects.hasVariation())
            rollVariation(entry);
    }
}

void Player::rollVariation(Entry &entry)
{
    auto roll = [](double range) { return range > 0.0 ? (QRandomGenerator::global()->generateDouble() * 2.0 - 1.0) * range : 0.0; };
    entry.varyDb = roll(entry.effects.varyVolume);
    entry.varyPitch = roll(entry.effects.varyPitch);
    applyLevel(entry);
    sendEffects(entry);
}

PlayMode Player::effectiveMode(const Jingle &jingle) const
{
    if (jingle.mode != PlayMode::Global)
        return jingle.mode;
    if (m_touchPlay)
        return PlayMode::Touch;
    if (m_autoRepeat)
        return PlayMode::AutoRepeat;
    return PlayMode::Normal;
}

void Player::press(int slot)
{
    if (!isValidSlot(slot))
        return;
    const Jingle &jingle = jingleAt(slot);
    log::detail(QStringLiteral("Button %1 pressed: %2").arg(slot + 1).arg(jingle.path));
    const QString key = keyFor(slot);
    Entry *entry = ensureEntry(key, jingle);
    if (!entry || !entry->voice)
        return;
    Voice &voice = *entry->voice;
    const PlayMode mode = effectiveMode(jingle);

    // A button that plays a group starts, or stops, the whole group. Touch mode
    // keeps its own meaning (the button works alone).
    if (jingle.startsGroup() && mode != PlayMode::Touch && m_library && m_library->findGroup(jingle.groupId)) {
        toggleGroup(jingle.groupId);
        return;
    }

    if (mode == PlayMode::Touch) {
        if (!voice.isActive() || voice.isFadingOut())
            startKey(key, m_autoMix);
        return;
    }
    if (voice.isPaused()) {
        voice.resume();
        noteStarted(key);
        return;
    }
    if (voice.isActive() && !voice.isFadingOut()) {
        if (jingle.noStop)
            return;
        if (mode == PlayMode::AutoRepeat) {
            restartEntry(*entry);
            noteStarted(key);
        } else {
            stopVoices(*entry);
        }
        return;
    }
    startKey(key, m_autoMix);
}

void Player::release(int slot)
{
    if (!isValidSlot(slot) || effectiveMode(jingleAt(slot)) != PlayMode::Touch)
        return;
    if (Entry *entry = entryFor(keyFor(slot))) {
        if (entry->voice)
            stopVoices(*entry);
    }
}

void Player::togglePause(int slot)
{
    Entry *entry = entryFor(keyFor(slot));
    if (!entry || !entry->voice)
        return;
    // During a crossfade, the sound that is leaving is on air too.
    if (entry->voice->isPlaying()) {
        entry->voice->pause();
        if (entry->leaving)
            entry->leaving->pause();
    } else if (entry->voice->isPaused()) {
        entry->voice->resume();
        if (entry->leaving)
            entry->leaving->resume();
    }
}

void Player::stopSlot(int slot)
{
    if (Entry *entry = entryFor(keyFor(slot))) {
        if (entry->voice)
            stopVoices(*entry);
    }
}

void Player::devamp(int slot)
{
    if (Entry *entry = entryFor(keyFor(slot))) {
        if (entry->voice)
            entry->voice->devamp();
    }
}

void Player::stopAll()
{
    log::detail(QStringLiteral("Stop all"));
    m_pendingSteps.clear();
    m_ramps.clear();
    m_followArmed = false;
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it.key() != kStreamKey && it->voice)
            stopVoices(*it);
    }
    if (m_announceState == AnnounceState::Signal || m_announceState == AnnounceState::Jingle)
        finishAnnounce();
}

Player::DisplayInfo Player::displayInfo() const
{
    DisplayInfo info;
    for (auto it = m_startOrder.crbegin(); it != m_startOrder.crend(); ++it) {
        const Entry *entry = entryFor(*it);
        if (!entry || !entry->voice)
            continue;
        const Voice &voice = *entry->voice;
        if (!(voice.isPlaying() || voice.isPaused()) || voice.isFadingOut())
            continue;
        ++info.playing;
        if (info.active)
            continue; // the last one started is the one counted down
        info.active = true;
        info.title = entry->title;
        info.remaining = voice.remaining();
        info.duration = voice.duration() + voice.repeatedSeconds();
        info.looping = voice.isEndless() || (entry->jingle.isPlaylist() && entry->jingle.loop);
        info.followed = entry->next && entry->jingle.isPlaylist();
    }
    return info;
}

double Player::variationDb(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    return entry ? entry->varyDb : 0.0;
}

double Player::variationPitch(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    return entry ? entry->varyPitch : 0.0;
}

void Player::poll()
{
    m_engine.collectGarbage();
    // The setters already keep the sounds in step with the palettes; this only frees what
    // went silent and picks up edits made in place, so a quarter of a second is enough.
    if (++m_syncTicks >= kSyncEveryTicks) {
        m_syncTicks = 0;
        syncPalette();
    }
    pollMarkers(); // before a list puts its next sound on a button
    pollTracks();
    pollVariation();
    pollGroups();
    pollCues();
    pollAudioDevice();

    // A stream that stopped by itself (server gone) is released.
    if (Entry *stream = entryFor(kStreamKey); stream && stream->voice && stream->voice->takeEnded()) {
        m_streamError = tr("The stream has ended.");
        log::warning(QStringLiteral("The stream ended: %1").arg(m_streamUrl));
        releaseEntry(kStreamKey);
    }

    if (const Entry *entry = entryFor(kPreListenKey); entry && !(entry->voice && entry->voice->isActive()))
        stopPreListen(); // it reached its end

    // Keep the "recently started" list short.
    while (m_startOrder.size() > 64)
        m_startOrder.removeFirst();

    pollAnnounce();
    emit tick();
}

} // namespace ojp
