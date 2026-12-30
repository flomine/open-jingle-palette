// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Player.h"

#include "Log.h"

#include "audio/Voice.h"

#include <QFileInfo>
#include <QRandomGenerator>

#include <algorithm>
#include <utility>

namespace ojp {

namespace {

constexpr int kTickMs = 25;
constexpr int kSyncEveryTicks = 10;
const QString kJinglePrefix = QStringLiteral("jingle:");
const QString kHotPrefix = QStringLiteral("hot:");
const QString kSignalKey = QStringLiteral("announce:signal");
const QString kAnnounceJingleKey = QStringLiteral("announce:jingle");
const QString kStreamKey = QStringLiteral("stream");
const QString kPreListenKey = QStringLiteral("prelisten");

bool isLocalPath(const QString &path)
{
    return !path.contains(QLatin1String("://"));
}

// A squared curve feels more natural than a linear one on a fader.
float faderGain(int percent)
{
    const float linear = static_cast<float>(std::clamp(percent, 0, 100)) / 100.0f;
    return linear * linear;
}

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

bool Player::startAudio(const QString &deviceName, QString *message)
{
    QStringList problems;
    bool ok = m_engine.start(deviceName.toStdString());
    if (!ok) {
        problems << (m_engine.isSilentOutput() ? tr("No audio device could be opened; running without sound.")
                                               : tr("The selected audio device is not available; using the default "
                                                    "device."));
    }
    if (!m_auxDevice.isEmpty() && !m_engine.startAux(m_auxDevice.toStdString())) {
        ok = false;
        problems << tr("The auxiliary output device is not available.");
    }
    if (message)
        *message = problems.join(QLatin1Char(' '));
    log::info(QStringLiteral("Audio output: \"%1\"%2%3")
                  .arg(QString::fromStdString(m_engine.deviceName()),
                       m_engine.isSilentOutput() ? QStringLiteral(" (no sound: no device could be opened)") : QString(),
                       ok ? QString() : QStringLiteral(" - a problem was reported: ") + problems.join(QLatin1Char(' '))));
    if (!m_auxDevice.isEmpty())
        log::info(QStringLiteral("Auxiliary output: \"%1\"").arg(QString::fromStdString(m_engine.auxDeviceName())));
    return ok;
}

bool Player::startAux(const QString &deviceName, QString *message)
{
    m_auxDevice = deviceName;
    const bool ok = m_engine.startAux(deviceName.toStdString());
    if (message)
        *message = ok ? QString() : tr("The auxiliary output device is not available.");
    return ok;
}

QString Player::auxDeviceName() const
{
    return QString::fromStdString(m_engine.auxDeviceName());
}

void Player::setAuxLevel(double db)
{
    m_engine.setAuxGain(static_cast<float>(gainFromDb(db)));
}

QString Player::deviceName() const
{
    return QString::fromStdString(m_engine.deviceName());
}

bool Player::isSilentOutput() const
{
    return m_engine.isSilentOutput();
}

void Player::setMasterVolume(int percent)
{
    m_masterVolume = std::clamp(percent, 0, 100);
    m_engine.setMasterGain(faderGain(m_masterVolume));
}

void Player::setOutputs(const OutputSetups &setups)
{
    m_outputs = setups;
    Engine::OutputConfigs configs;
    for (int i = 0; i < Engine::kBuses; ++i) {
        const auto index = static_cast<size_t>(i);
        const OutputSetup &setup = setups[index];
        configs[index].device = i == Engine::kMainOutput ? std::string() : setup.device.toStdString();
        configs[index].firstChannel = std::max(0, setup.firstChannel);
        configs[index].fallback = setup.fallback;
        m_engine.setOutputLimiter(i, static_cast<float>(setup.ceilingDb));
        m_engine.setOutputDelay(i, setup.delayMs);
        if (i != Engine::kMainOutput)
            setOutputVolume(i, setup.volume);
    }
    m_engine.setOutputs(configs);
    m_outputReported.fill(false);
}

void Player::setOutputVolume(int output, int percent)
{
    if (output == Engine::kMainOutput)
        setMasterVolume(percent);
    else
        m_engine.setOutputGain(output, faderGain(percent));
}

QString Player::outputName(int output) const
{
    const QString name = m_outputs[static_cast<size_t>(output)].name.trimmed();
    if (!name.isEmpty())
        return name;
    if (output == Engine::kMainOutput)
        return tr("Main output");
    if (output == Engine::kPreListen)
        return tr("Pre-listen");
    return tr("Output %1").arg(output + 1);
}

OutputMask Player::outputsOf(int slot) const
{
    const Entry *entry = entryFor(keyFor(slot));
    if (entry && entry->outputsOverride && entry->voice && entry->voice->isActive())
        return entry->outputsOverride;
    const OutputMask chosen = jingleAt(slot).outputs;
    return chosen ? chosen : 1u << Engine::kMainOutput;
}

void Player::takeMasterPeak(float &left, float &right)
{
    m_engine.takePeak(left, right);
}

QString Player::keyFor(const QString &paletteId, int slot) const
{
    if (paletteId == m_hot.id)
        return kHotPrefix + QString::number(slot);
    return kJinglePrefix + paletteId + QLatin1Char(':') + QString::number(slot);
}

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

void Player::applyOutputs(Entry &entry)
{
    const OutputMask chosen = entry.outputsOverride ? entry.outputsOverride : entry.outputs;
    const OutputMask outputs = chosen ? chosen : 1u << Engine::kMainOutput;
    for (const auto &voice : {entry.voice, entry.leaving}) {
        if (voice)
            voice->setOutputs(outputs);
    }
}

// ---------------------------------------------------------------------------
// Buttons with several sounds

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

void Player::removeRamps(const QString &key)
{
    m_ramps.erase(std::remove_if(m_ramps.begin(), m_ramps.end(), [&](const Ramp &r) { return r.key == key; }),
                  m_ramps.end());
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
    if (entry->voice->isPlaying())
        entry->voice->pause();
    else if (entry->voice->isPaused())
        entry->voice->resume();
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

void Player::togglePreListen(int slot)
{
    const bool same = isPreListening(slot);
    stopPreListen();
    if (same || !isValidSlot(slot) || jingleAt(slot).isEmpty())
        return;
    Entry *entry = ensureEntry(kPreListenKey, jingleAt(slot));
    if (!entry->voice)
        return;
    m_preListenKey = keyFor(slot);
    entry->outputsOverride = 1u << Engine::kPreListen;
    applyOutputs(*entry);
    restartEntry(*entry);
}

void Player::stopPreListen()
{
    releaseEntry(kPreListenKey);
    m_preListenKey.clear();
}

bool Player::isPreListening(int slot) const
{
    const Entry *entry = entryFor(kPreListenKey);
    return entry && entry->voice && entry->voice->isActive() && keyFor(slot) == m_preListenKey;
}

double Player::preListenPosition() const
{
    const Entry *entry = entryFor(kPreListenKey);
    return entry && entry->voice && entry->voice->isActive() ? entry->voice->position() : -1.0;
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

// ---------------------------------------------------------------------------
// Time announce

QDateTime Player::now() const
{
    return m_clockOverride.isValid() ? m_clockOverride : QDateTime::currentDateTime();
}

QDateTime Player::computeNextAnnounce(const QDateTime &from) const
{
    const QTime time(from.time().hour(), m_announce.minute, m_announce.second);
    QDateTime candidate(from.date(), time);
    if (candidate <= from)
        candidate = candidate.addSecs(3600);
    return candidate;
}

void Player::setAnnounceSettings(const AnnounceSettings &settings)
{
    m_announce = settings;
    m_announce.minute = std::clamp(m_announce.minute, 0, 59);
    m_announce.second = std::clamp(m_announce.second, 0, 59);
    m_announce.jingleDelay = std::max(0, m_announce.jingleDelay);
    if (m_announceState == AnnounceState::Armed) {
        m_nextAnnounce = computeNextAnnounce(now());
        ensureEntry(kSignalKey, Jingle::fromPath(m_announce.signalPath));
        if (!m_announce.jingle.isEmpty())
            ensureEntry(kAnnounceJingleKey, m_announce.jingle);
        emit announceStateChanged();
    }
}

void Player::setAnnounceArmed(bool armed)
{
    if (armed) {
        if (m_announceState != AnnounceState::Off)
            return;
        m_nextAnnounce = computeNextAnnounce(now());
        // Load the sounds now so that they start on time.
        ensureEntry(kSignalKey, Jingle::fromPath(m_announce.signalPath));
        if (!m_announce.jingle.isEmpty())
            ensureEntry(kAnnounceJingleKey, m_announce.jingle);
        m_announceState = AnnounceState::Armed;
    } else {
        if (m_announceState == AnnounceState::Off)
            return;
        if (Entry *signal = entryFor(kSignalKey); signal && signal->voice)
            signal->voice->stop();
        if (m_announceState == AnnounceState::Signal) {
            if (Entry *jingle = entryFor(kAnnounceJingleKey); jingle && jingle->voice)
                stopVoices(*jingle);
        }
        m_announceState = AnnounceState::Off;
        m_nextAnnounce = QDateTime();
    }
    emit announceStateChanged();
}

void Player::finishAnnounce()
{
    if (m_announce.everyHour) {
        m_nextAnnounce = computeNextAnnounce(now().addSecs(1));
        m_announceState = AnnounceState::Armed;
    } else {
        m_announceState = AnnounceState::Off;
        m_nextAnnounce = QDateTime();
    }
    emit announceStateChanged();
}

void Player::pollAnnounce()
{
    if (m_announceState == AnnounceState::Off)
        return;
    const QDateTime t = now();

    if (m_announceState == AnnounceState::Armed) {
        if (t < m_nextAnnounce)
            return;
        if (m_nextAnnounce.secsTo(t) > 5) {
            // Too late (the computer was asleep?): wait for the next hour.
            m_nextAnnounce = computeNextAnnounce(t);
            emit announceStateChanged();
            return;
        }
        if (m_announce.fadeStream) {
            if (Entry *stream = entryFor(kStreamKey); stream && stream->voice && stream->voice->isActive())
                stream->voice->fadeOutAndStop(m_fadeMs);
        }
        Entry *signal = ensureEntry(kSignalKey, Jingle::fromPath(m_announce.signalPath));
        if (signal && signal->voice) {
            signal->voice->restart();
            noteStarted(kSignalKey);
        }
        if (!m_announce.jingle.isEmpty()) {
            ensureEntry(kAnnounceJingleKey, m_announce.jingle);
            m_jingleAt = m_nextAnnounce.addSecs(m_announce.jingleDelay);
        }
        m_announceState = AnnounceState::Signal;
        emit announceStateChanged();
        return;
    }

    if (m_announceState == AnnounceState::Signal) {
        if (!m_announce.jingle.isEmpty() && entryFor(kAnnounceJingleKey)) {
            if (t >= m_jingleAt) {
                startKey(kAnnounceJingleKey, m_autoMix);
                m_announceState = AnnounceState::Jingle;
                emit announceStateChanged();
            }
            return;
        }
        const Entry *signal = entryFor(kSignalKey);
        if (!signal || !signal->voice || !signal->voice->isActive())
            finishAnnounce();
        return;
    }

    if (m_announceState == AnnounceState::Jingle) {
        const Entry *jingle = entryFor(kAnnounceJingleKey);
        const Entry *signal = entryFor(kSignalKey);
        const bool jingleBusy = jingle && jingle->voice && jingle->voice->isActive();
        const bool signalBusy = signal && signal->voice && signal->voice->isActive();
        if (!jingleBusy && !signalBusy)
            finishAnnounce();
    }
}

// ---------------------------------------------------------------------------
// Stream

void Player::playStream(const QString &url)
{
    releaseEntry(kStreamKey);
    m_streamUrl = url.trimmed();
    m_streamError.clear();
    if (m_streamUrl.isEmpty())
        return;
    log::info(QStringLiteral("Playing the stream %1").arg(m_streamUrl));
    Entry *entry = ensureEntry(kStreamKey, Jingle::fromPath(m_streamUrl));
    if (entry && entry->voice) {
        entry->voice->play();
        noteStarted(kStreamKey);
    }
}

void Player::stopStream()
{
    releaseEntry(kStreamKey);
    m_streamError.clear();
}

Player::StreamState Player::streamState() const
{
    const Entry *entry = entryFor(kStreamKey);
    if (!entry || !entry->voice)
        return StreamState::Stopped;
    const Voice &voice = *entry->voice;
    if (voice.hasError())
        return StreamState::Error;
    if (voice.isPlaying())
        return StreamState::Playing;
    if (voice.isActive())
        return StreamState::Connecting;
    return StreamState::Stopped;
}

QString Player::streamError() const
{
    const Entry *entry = entryFor(kStreamKey);
    if (entry && entry->voice && entry->voice->hasError())
        return QString::fromStdString(entry->voice->errorMessage());
    return m_streamError;
}

// ---------------------------------------------------------------------------
// Groups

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

void Player::pollAudioDevice()
{
    const qint64 now = m_clock.elapsed();
    if (m_engine.deviceLost() && !m_deviceReportedLost) {
        m_deviceReportedLost = true;
        emit audioDeviceChanged(false, tr("The audio device was lost. Trying to reconnect…"));
    }
    const bool search = now >= m_nextDeviceCheckMs;
    if (search)
        m_nextDeviceCheckMs = now + 3000; // looking for a device and opening it is not free
    if (search && m_engine.needsReconnect()) {
        const QString before = deviceName();
        if (m_engine.tryReconnect()) {
            m_deviceReportedLost = false;
            emit audioDeviceChanged(true, tr("The audio device is back: playback continues on %1.").arg(deviceName()));
        } else if (m_deviceReportedLost && !m_engine.deviceLost() && !m_engine.isSilentOutput() && deviceName() != before) {
            emit audioDeviceChanged(false, tr("The audio device was lost: playback continues on %1 until it is back.")
                                               .arg(deviceName()));
        }
    }
    m_engine.maintainOutputs(search);
    reportOutputs();
}

// Says once that an output lost its device, and once that it is back.
void Player::reportOutputs()
{
    for (int i = 1; i < Engine::kBuses; ++i) {
        const auto index = static_cast<size_t>(i);
        const bool missing = m_engine.isOutputConfigured(i) && !m_engine.isOutputReady(i);
        if (missing == m_outputReported[index])
            continue;
        m_outputReported[index] = missing;
        if (!missing)
            emit audioDeviceChanged(true, tr("%1 is back.").arg(outputName(i)));
        else if (m_outputs[index].fallback && i != Engine::kPreListen)
            emit audioDeviceChanged(false, tr("%1 is missing: its sounds go to the main output.").arg(outputName(i)));
        else
            emit audioDeviceChanged(false, tr("%1 is missing: its sounds are not heard.").arg(outputName(i)));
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

// ---------------------------------------------------------------------------
// Cue list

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

// ---------------------------------------------------------------------------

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
