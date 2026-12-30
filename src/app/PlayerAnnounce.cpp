// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// The time announce and the network stream.

#include "Player.h"
#include "PlayerKeys.h"

#include "Log.h"

#include "audio/Voice.h"

#include <algorithm>

namespace ojp {

using namespace playing;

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

} // namespace ojp
