// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Player.h"

#include "audio/Voice.h"

#include <QFileInfo>

#include <algorithm>

namespace ojp {

namespace {

constexpr int kTickMs = 25;
const QString kJinglePrefix = QStringLiteral("jingle:");
const QString kHotPrefix = QStringLiteral("hot:");
const QString kSignalKey = QStringLiteral("announce:signal");
const QString kAnnounceJingleKey = QStringLiteral("announce:jingle");
const QString kStreamKey = QStringLiteral("stream");

bool isLocalPath(const QString &path)
{
    return !path.contains(QLatin1String("://"));
}

} // namespace

Player::Player(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &Player::poll);
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.start(kTickMs);
}

Player::~Player()
{
    m_timer.stop();
    m_engine.stop();
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it->voice)
            m_engine.removeVoice(it->voice);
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
    const float linear = static_cast<float>(m_masterVolume) / 100.0f;
    // A squared curve feels more natural than a linear one on a fader.
    m_engine.setMasterGain(linear * linear);
}

void Player::takeMasterPeak(float &left, float &right)
{
    m_engine.takePeak(left, right);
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

void Player::applyJingle(Entry &entry, const Jingle &jingle)
{
    entry.title = jingle.caption();
    entry.noStop = jingle.noStop;
    entry.speed = jingle.effects.hasSpeedChange() ? jingle.effects.speed() : 1.0;
    if (!entry.voice)
        return;
    entry.voice->setGain(static_cast<float>(gainFromDb(jingle.effectiveGainDb(m_normalizeTarget))));
    entry.voice->setLoop(jingle.loop);
    entry.voice->setStart(jingle.startSeconds);
    entry.voice->setEnd(jingle.endSeconds);
    entry.voice->setOffset(jingle.offsetSeconds);
    entry.voice->setEffects(jingle.effects);
}

Player::Entry *Player::ensureEntry(const QString &key, const Jingle &jingle)
{
    if (jingle.isEmpty())
        return nullptr;
    if (Entry *existing = entryFor(key)) {
        if (existing->source == jingle.path) {
            applyJingle(*existing, jingle);
            return existing;
        }
        // A different sound was assigned. Never cut a sound that is on air.
        if (existing->voice && existing->voice->isActive())
            return existing;
        releaseEntry(key);
    }

    Entry entry;
    entry.source = jingle.path;
    if (isLocalPath(jingle.path) && !QFileInfo(jingle.path).isFile()) {
        entry.missing = true;
    } else {
        entry.voice = std::make_shared<Voice>(jingle.path.toUtf8().toStdString(), Engine::kSampleRate);
        m_engine.addVoice(entry.voice);
    }
    applyJingle(entry, jingle);
    return &m_entries.insert(key, entry).value();
}

void Player::releaseEntry(const QString &key)
{
    auto it = m_entries.find(key);
    if (it == m_entries.end())
        return;
    if (it->voice) {
        it->voice->stop();
        m_engine.removeVoice(it->voice);
    }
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

    // Free the sounds of other palettes once they are silent, and those of
    // buttons that left the current palette (a row was deleted).
    const QString currentPrefix = kJinglePrefix + m_palette.id + QLatin1Char(':');
    QStringList unused;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        if (!it.key().startsWith(kJinglePrefix) || (it->voice && it->voice->isActive()))
            continue;
        if (!it.key().startsWith(currentPrefix) || it.key().mid(currentPrefix.size()).toInt() >= m_palette.size())
            unused.append(it.key());
    }
    for (const QString &key : unused)
        releaseEntry(key);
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
    const Voice &voice = *entry->voice;
    info.duration = voice.duration();
    info.position = voice.position();
    info.start = voice.start();
    info.end = voice.end();
    info.remaining = voice.remaining();
    const double speed = voice.isActive() ? voice.speed() : entry->speed;
    info.length = speed > 0.0 ? std::max(0.0, info.end - info.start) / speed : 0.0;
    info.fadingOut = voice.isFadingOut();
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

void Player::fadeOutOthers(const QString &keepKey)
{
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it.key() == keepKey || !isJingleKey(it.key()) || !it->voice || it->noStop)
            continue;
        if (it->voice->isActive() && !it->voice->isFadingOut())
            it->voice->fadeOutAndStop(m_fadeMs);
    }
}

void Player::startKey(const QString &key, bool fadeOthers)
{
    Entry *entry = entryFor(key);
    if (!entry || !entry->voice || entry->voice->hasError())
        return;
    if (fadeOthers)
        fadeOutOthers(key);
    if (entry->voice->isActive())
        entry->voice->restart();
    else
        entry->voice->play();
    noteStarted(key);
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
    const QString key = keyFor(slot);
    Entry *entry = ensureEntry(key, jingle);
    if (!entry || !entry->voice)
        return;
    Voice &voice = *entry->voice;
    const PlayMode mode = effectiveMode(jingle);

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
            voice.restart();
            noteStarted(key);
        } else {
            voice.stop();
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
            entry->voice->stop();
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
            entry->voice->stop();
    }
}

void Player::stopAll()
{
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it.key() != kStreamKey && it->voice)
            it->voice->stop();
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
        info.active = true;
        info.title = entry->title;
        info.remaining = voice.remaining();
        info.duration = voice.duration();
        info.looping = voice.loop();
        break;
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
                jingle->voice->stop();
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

void Player::poll()
{
    m_engine.collectGarbage();
    syncPalette();

    // A stream that stopped by itself (server gone) is released.
    if (Entry *stream = entryFor(kStreamKey); stream && stream->voice && stream->voice->takeEnded()) {
        m_streamError = tr("The stream has ended.");
        releaseEntry(kStreamKey);
    }

    // Keep the "recently started" list short.
    while (m_startOrder.size() > 64)
        m_startOrder.removeFirst();

    pollAnnounce();
    emit tick();
}

} // namespace ojp
