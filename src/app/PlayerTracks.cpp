// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// Buttons with several sounds: which one plays, which comes next, and the hand-over.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <QFileInfo>
#include <QRandomGenerator>

#include <algorithm>
#include <utility>

namespace ojp {

using namespace playing;

std::shared_ptr<Voice> Player::makeVoice(const QString &path, QString *error)
{
    auto voice = std::make_shared<Voice>(path.toUtf8().toStdString(), Engine::kSampleRate);
    if (m_engine.addVoice(voice))
        return voice;
    // Every place is taken: such a button would look ready and stay silent.
    log::warning(QStringLiteral("Too many sounds are loaded (%1): %2 cannot be played").arg(Engine::kMaxVoices).arg(path));
    if (error)
        *error = tr("Too many sounds are loaded at the same time.");
    return nullptr;
}

void Player::dropVoice(std::shared_ptr<Voice> &voice)
{
    if (!voice)
        return;
    voice->stop();
    m_engine.removeVoice(voice);
    voice.reset();
}

void Player::stopVoices(Entry &entry)
{
    entry.markersArmed = false; // a sound that is stopped fires nothing more
    entry.leavingMarkers.clear();
    if (entry.voice)
        entry.voice->stop();
    dropVoice(entry.leaving);
    if (entry.jingle.isPlaylist())
        dropVoice(entry.next); // it must not take over
}

void Player::fadeOutVoices(Entry &entry, int milliseconds)
{
    entry.markersArmed = false;
    entry.leavingMarkers.clear();
    if (entry.voice)
        entry.voice->fadeOutAndStop(milliseconds);
    if (entry.leaving)
        entry.leaving->fadeOutAndStop(milliseconds);
    if (entry.jingle.isPlaylist())
        dropVoice(entry.next);
}

// The sound to play first, or after the current one; -1 when the list ends there.
int Player::chooseTrack(const Entry &entry, bool afterCurrent) const
{
    const Jingle &jingle = entry.jingle;
    const int count = jingle.trackCount();
    auto usable = [&](int track) {
        const QString path = jingle.trackPath(track);
        return !entry.badTracks.contains(track) && (!isLocalPath(path) || QFileInfo(path).isFile());
    };
    if (jingle.listMode == Jingle::ListMode::Random) {
        QVector<int> choices;
        for (int track = 0; track < count; ++track) {
            if (usable(track) && !(afterCurrent && track == entry.track))
                choices.append(track);
        }
        return choices.isEmpty() ? -1 : choices[QRandomGenerator::global()->bounded(static_cast<int>(choices.size()))];
    }
    const int from = afterCurrent ? entry.track + 1 : 0;
    for (int track = from; track < count; ++track) {
        if (usable(track))
            return track;
    }
    if (afterCurrent && jingle.loop) {
        for (int track = 0; track <= entry.track; ++track) {
            if (usable(track))
                return track;
        }
    }
    return -1;
}

// Loads the sound that comes next while the current one plays, so that it starts at once.
void Player::prepareNext(Entry &entry)
{
    if (entry.next && entry.next->hasError()) {
        log::warning(QStringLiteral("Skipped, it cannot be read: %1").arg(entry.jingle.trackPath(entry.nextTrack)));
        entry.badTracks.insert(entry.nextTrack);
        dropVoice(entry.next);
        entry.nextKnown = false;
    }
    if (entry.nextKnown)
        return;
    entry.nextKnown = true;
    entry.nextTrack = chooseTrack(entry, true);
    if (entry.nextTrack >= 0)
        entry.next = makeVoice(entry.jingle.trackPath(entry.nextTrack), nullptr);
    if (entry.next) {
        // Its buffer is filled with these, so that nothing is read again when it starts.
        applyPositions(*entry.next, entry.jingle.forTrack(entry.nextTrack));
        entry.next->setEffects(effectsFor(entry, false, false));
    }
    sendEffects(entry); // the fade out depends on what follows
}

// Puts another sound of the list on the button. `voice` is null when it is not loaded yet.
void Player::setTrack(Entry &entry, int track, std::shared_ptr<Voice> voice)
{
    if (!voice)
        voice = makeVoice(entry.jingle.trackPath(track), &entry.error);
    if (!voice)
        return;
    // A sound that ended an instant ago, after the last look at its markers.
    if (entry.markersArmed && entry.voice && !entry.voice->hasError())
        entry.leavingMarkers += entry.markers.mid(entry.nextMarker);
    entry.markersArmed = false;
    dropVoice(entry.voice);
    entry.voice = std::move(voice);
    entry.track = track;
    entry.nextKnown = false;
    entry.crossIn = -1.0;
    const Jingle jingle = entry.jingle; // applyJingle writes it
    applyJingle(entry, jingle);
}

// After it was played, a button gets its first sound back, or another one drawn at random.
void Player::readyTrack(Entry &entry)
{
    entry.trackDue = false;
    if (!entry.jingle.hasList())
        return;
    const bool random = entry.jingle.listMode == Jingle::ListMode::Random;
    if (random && entry.next && !entry.next->hasError()) {
        const int track = entry.nextTrack;
        setTrack(entry, track, std::exchange(entry.next, nullptr));
        return;
    }
    const int track = chooseTrack(entry, random);
    dropVoice(entry.next);
    if (track >= 0 && track != entry.track) {
        setTrack(entry, track, nullptr);
    } else {
        entry.nextKnown = false;
        entry.crossIn = -1.0;
        sendEffects(entry);
    }
}

// Plays the button from its beginning, whatever it was doing.
void Player::restartEntry(Entry &entry)
{
    if (entry.trackDue) {
        stopVoices(entry);
        readyTrack(entry);
    }
    if (entry.voice->isActive())
        entry.voice->restart();
    else
        entry.voice->play();
    entry.trackDue = entry.jingle.hasList();
    rewindMarkers(entry);
}

void Player::playNext(Entry &entry, double crossfade)
{
    const bool again = entry.nextTrack <= entry.track; // the list starts again
    dropVoice(entry.leaving);
    entry.leaving = std::exchange(entry.voice, nullptr);
    entry.leavingBaseDb = entry.baseDb;
    if (crossfade > 0.0)
        entry.leaving->fadeOutAndStop(std::max(1, static_cast<int>(crossfade * 1000.0)));
    // Without a crossfade the sound plays its last milliseconds under the new one.
    // Its markers that are still ahead stay with it (only the first sound of a list has some).
    if (entry.markersArmed)
        entry.leavingMarkers = entry.markers.mid(entry.nextMarker);
    const int track = entry.nextTrack;
    setTrack(entry, track, std::exchange(entry.next, nullptr));
    entry.crossIn = std::max(0.0, crossfade);
    sendEffects(entry);
    entry.voice->play();
    const qint64 started = entry.startedMs;
    rewindMarkers(entry);
    entry.startedMs = started;
    if (again)
        entry.nextMarker = static_cast<int>(entry.markers.size()); // they fire once per play
}

void Player::pollTracks()
{
    for (Entry &entry : m_entries) {
        if (entry.leaving && !entry.leaving->isActive())
            dropVoice(entry.leaving);
        if (!entry.voice || !entry.jingle.hasList())
            continue;
        const bool playlist = entry.jingle.isPlaylist();
        if (entry.voice->isActive()) {
            if (entry.voice->isFadingOut())
                continue;
            prepareNext(entry);
            const double length = entry.voice->duration();
            if (!playlist || !entry.next || !entry.voice->isPlaying() || entry.voice->isEndless() || length <= 0.0)
                continue;
            const double speed = std::max(0.01, entry.voice->speed());
            // A crossfade never takes more than half of a sound.
            double crossfade = std::min(entry.jingle.crossfade, (entry.voice->end() - entry.voice->start()) / speed / 2.0);
            if (entry.next->duration() > 0.0)
                crossfade = std::min(crossfade, entry.next->duration() / speed / 2.0);
            const double left = entry.voice->remaining();
            if (left <= std::max(crossfade, kTickMs / 1000.0))
                playNext(entry, crossfade > 0.0 ? left : 0.0);
        } else if (playlist && entry.trackDue && entry.voice->takeEnded() && entry.next && !entry.next->hasError()) {
            playNext(entry, 0.0); // its length was not known, or the program was busy
        } else if (entry.voice->hasError() && !entry.badTracks.contains(entry.track)) {
            // Another sound of the list takes the place of one that cannot be read.
            entry.badTracks.insert(entry.track);
            entry.trackDue = false;
            if (const int track = chooseTrack(entry, false); track >= 0)
                setTrack(entry, track, nullptr);
        } else if (entry.trackDue) {
            readyTrack(entry);
        }
    }
}

} // namespace ojp
