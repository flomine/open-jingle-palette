// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "audio/Engine.h"
#include "model/Palette.h"

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>

#include <memory>

namespace ojp {

class Voice;

// Playback logic of the application: what happens when a button is pressed,
// automatic mixing, time announce and stream playback. The GUI polls the
// state after each tick() signal.
class Player : public QObject {
    Q_OBJECT
public:
    enum class SlotState { Empty, Missing, Loading, Ready, Playing, Paused, Error };

    struct SlotInfo {
        SlotState state = SlotState::Empty;
        double position = 0.0;
        double duration = 0.0;
        double start = 0.0;
        double end = 0.0;       // end position, or the duration
        double remaining = 0.0; // real time left, speed changes included
        double length = 0.0;    // real playing time from the start position
        bool fadingOut = false;
        QString error;
    };

    struct DisplayInfo {
        bool active = false;  // something is being counted down
        QString title;
        double remaining = 0.0;
        double duration = 0.0;
        bool looping = false;
    };

    enum class StreamState { Stopped, Connecting, Playing, Error };
    enum class AnnounceState { Off, Armed, Signal, Jingle };

    explicit Player(QObject *parent = nullptr);
    ~Player() override;

    // --- Audio output ---
    bool startAudio(const QString &deviceName, QString *message = nullptr);
    QString deviceName() const;
    bool isSilentOutput() const;
    // Auxiliary output (copy of the mix, before the master volume).
    bool startAux(const QString &deviceName, QString *message = nullptr);
    QString auxDeviceName() const;
    void setAuxLevel(double db);
    void setMasterVolume(int percent);
    int masterVolume() const { return m_masterVolume; }
    void takeMasterPeak(float &left, float &right);

    // --- Palette ---
    // Slots 0..size-1 are the buttons of the current palette; slots from
    // kFirstHotSlot are the hot jingles, available whatever the palette.
    static constexpr int kHotSlots = 12;
    static constexpr int kFirstHotSlot = 1000; // above any palette size
    static_assert(kFirstHotSlot >= Palette::kMaxSize);
    static bool isHotSlot(int slot) { return slot >= kFirstHotSlot && slot < kFirstHotSlot + kHotSlots; }
    bool isValidSlot(int slot) const { return isHotSlot(slot) || (slot >= 0 && slot < m_palette.size()); }

    void setPalette(const Palette &palette);
    const Palette &palette() const { return m_palette; }
    void setHotJingles(const Palette &hot);
    const Jingle &jingleAt(int slot) const;
    SlotInfo slotInfo(int slot) const;
    bool isSlotActive(int slot) const;

    // --- Modes ---
    void setAutoMix(bool on) { m_autoMix = on; }
    bool autoMix() const { return m_autoMix; }
    void setAutoRepeat(bool on);
    bool autoRepeat() const { return m_autoRepeat; }
    void setTouchPlay(bool on);
    bool touchPlay() const { return m_touchPlay; }
    // Loudness that normalised buttons are brought to, in LUFS.
    void setNormalizeTarget(double lufs);
    void setFadeMilliseconds(int ms) { m_fadeMs = ms; }
    int fadeMilliseconds() const { return m_fadeMs; }

    // --- Buttons ---
    // Mouse/key press on a button: start, restart or stop depending on modes.
    void press(int slot);
    // Mouse/key release: stops the jingle in touch-play mode.
    void release(int slot);
    void togglePause(int slot);
    void stopSlot(int slot);
    void stopAll();

    DisplayInfo displayInfo() const;

    // --- Time announce ---
    struct AnnounceSettings {
        int minute = 59;
        int second = 55;
        int jingleDelay = 4;   // seconds between the signal and the jingle
        QString signalPath;    // time signal sound
        Jingle jingle;         // optional jingle played after the signal
        bool fadeStream = false;
        bool everyHour = false;
    };
    void setAnnounceSettings(const AnnounceSettings &settings);
    const AnnounceSettings &announceSettings() const { return m_announce; }
    void setAnnounceArmed(bool armed);
    AnnounceState announceState() const { return m_announceState; }
    QDateTime nextAnnounce() const { return m_nextAnnounce; }

    // --- Network stream ---
    void playStream(const QString &url);
    void stopStream();
    StreamState streamState() const;
    QString streamError() const;

    // Used by tests to drive time.
    void setClockOverride(const QDateTime &now) { m_clockOverride = now; }
    void poll();

signals:
    void tick();
    void announceStateChanged();

private:
    struct Entry {
        std::shared_ptr<Voice> voice;
        QString source;
        QString title;
        bool missing = false;
        bool noStop = false;
        double speed = 1.0;
    };

    QString keyFor(int slot) const;
    Entry *entryFor(const QString &key);
    const Entry *entryFor(const QString &key) const;
    Entry *ensureEntry(const QString &key, const Jingle &jingle);
    void releaseEntry(const QString &key);
    void applyJingle(Entry &entry, const Jingle &jingle);
    void syncPalette();
    void finishAnnounce();
    void startKey(const QString &key, bool fadeOthers);
    PlayMode effectiveMode(const Jingle &jingle) const;
    void fadeOutOthers(const QString &keepKey);
    void noteStarted(const QString &key);
    bool isJingleKey(const QString &key) const;
    QDateTime now() const;
    QDateTime computeNextAnnounce(const QDateTime &from) const;
    void pollAnnounce();

    Engine m_engine;
    QTimer m_timer;
    Palette m_palette;
    Palette m_hot;
    QHash<QString, Entry> m_entries;
    QStringList m_startOrder; // most recent last
    QString m_streamUrl;
    QString m_streamError;

    bool m_autoMix = false;
    bool m_autoRepeat = false;
    bool m_touchPlay = false;
    int m_fadeMs = 1500;
    double m_normalizeTarget = -23.0;
    int m_masterVolume = 100;
    QString m_auxDevice;

    AnnounceSettings m_announce;
    AnnounceState m_announceState = AnnounceState::Off;
    QDateTime m_nextAnnounce;
    QDateTime m_jingleAt;
    QDateTime m_clockOverride;
};

} // namespace ojp
