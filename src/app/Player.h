// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "OutputSetup.h"
#include "audio/Engine.h"
#include "model/Palette.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QSet>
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
        bool endless = false; // it goes on until something stops it
        bool vamping = false; // a part of it is being repeated (see devamp)
        int track = 0;         // which sound of its list plays, or is ready
        bool followed = false; // another sound of its list comes after this one
        QString error;
    };

    struct DisplayInfo {
        bool active = false;  // something is being counted down
        QString title;
        double remaining = 0.0;
        double duration = 0.0;
        bool looping = false;
        bool followed = false; // another sound of the same button comes next
        int playing = 0;      // sounds on air (not fading out), the counted one included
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

    // --- Several outputs ---
    // Every output but the device and the volume of the main one (see startAudio and
    // setMasterVolume). Sounds keep playing on the main output.
    void setOutputs(const OutputSetups &setups);
    // The device used when the one of the main output is missing (empty: the default one).
    void setBackupDevice(const QString &name) { m_engine.setBackupDevice(name.toStdString()); }
    void setOutputVolume(int output, int percent);
    // An output that is not set up has no device; one that is not ready lost it.
    bool isOutputConfigured(int output) const { return m_engine.isOutputConfigured(output); }
    bool isOutputReady(int output) const { return m_engine.isOutputReady(output); }
    QString outputName(int output) const;
    void takeOutputPeak(int output, float &left, float &right) { m_engine.takePeak(output, left, right); }
    // The outputs a button is, or would be, heard on.
    OutputMask outputsOf(int slot) const;
    void simulateUnplugged(const QString &device, bool unplugged) { m_engine.simulateUnplugged(device.toStdString(), unplugged); }

    // The last `count` frames of the output, mixed to mono (see Engine::recentOutput).
    void recentOutput(float *out, int count) const { m_engine.recentOutput(out, count); }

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
    // A sound was loaded in memory: the silent buttons that use it are rebuilt to read it from there.
    void reloadSound(const QString &path);
    // The library gives the groups and the other palettes whose sounds can be
    // members of a group. It must outlive the player; the player never changes it.
    void setLibrary(const Library *library);

    // --- Groups (linked sounds) ---
    // Starts every member of a group, each after its own delay; a group that is
    // running (pending or playing members) is stopped instead by toggleGroup.
    // `outputs` replaces the outputs of the group (a cue that says where to play it).
    void startGroup(const QString &id, OutputMask outputs = 0);
    // Cancels the members still waiting and stops those that play.
    void stopGroup(const QString &id);
    void toggleGroup(const QString &id);
    bool isGroupActive(const QString &id) const;

    // Pretends that the audio device was unplugged (tests, diagnostics).
    void simulateAudioDeviceLoss() { m_engine.simulateDeviceLoss(); }
    bool audioDeviceLost() const { return m_engine.deviceLost(); }

    // --- Cue list (the cues are in the library) ---
    // The cue that GO fires next, 0..cues.size() (the end of the list).
    int cueCursor() const { return m_cueCursor; }
    void setCueCursor(int index); // without playing anything
    // The cue fired last, or -1.
    int lastCue() const { return m_lastCue; }
    // Rehearsal: stops everything, puts the cursor on a cue and starts what should be heard at
    // that point of the show: the sounds without end that the cues before it started, at the
    // level these cues left them. Returns how many were started.
    int resumeAt(int index);
    // Fires the cue under the cursor and moves the cursor on.
    void go();
    // Takes back the last GO: stops what that cue started (with a short fade), cancels
    // what it still had to start, and puts the cursor back on it. It cannot bring back
    // a sound that the cue stopped. False when there is nothing to take back.
    bool undoGo();
    bool canUndoGo() const { return m_goUndoable && m_lastCue >= 0; }
    // Brings every sound down to silence over `seconds` (also the protected ones).
    void fadeAll(double seconds);
    // A cue is waiting to start by itself (auto-follow).
    bool isFollowPending() const { return m_followArmed; }
    const Jingle &jingleAt(int slot) const;
    SlotInfo slotInfo(int slot) const;
    bool isSlotActive(int slot) const;
    // Whether anything is heard, or paused: any palette, the hot jingles, the announce, the stream.
    bool isAnythingOnAir() const;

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
    // Lets the repeated part of the sound finish, then plays the rest.
    void devamp(int slot);
    void stopAll();

    // --- Pre-listen ---
    // Plays the sound of a button on the pre-listen output only, whatever the button is doing on
    // air; again: stops it. It counts for nothing else: no auto mix, no ducking, no countdown.
    void togglePreListen(int slot);
    void stopPreListen();
    bool isPreListening(int slot) const;
    // Position in the sound, or -1 when nothing is pre-listened to.
    double preListenPosition() const;
    bool canPreListen() const { return m_engine.isOutputConfigured(Engine::kPreListen); }

    // How much ducking lowers the sound of a button right now, in dB (0 or negative).
    double duckLevelDb(int slot) const;
    // The random variation picked for the last play of a button: volume in dB, pitch in semitones.
    double variationDb(int slot) const;
    double variationPitch(int slot) const;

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
    // An audio output was lost, or came back (`ok`); `message` says which.
    void audioDeviceChanged(bool ok, const QString &message);
    // A sound started by a group or a cue cannot play; the others carry on.
    void soundProblem(const QString &message);
    void cueChanged();
    void announceStateChanged();

private:
    struct Entry {
        std::shared_ptr<Voice> voice;
        QStringList sources; // the sounds of the button, to see when they change
        // A button with several sounds: `voice` plays the sound `track`, `next` is ready to
        // take over and `leaving` is the one that fades out under it.
        Jingle jingle;
        int track = 0;
        std::shared_ptr<Voice> next;
        int nextTrack = 0;
        bool nextKnown = false; // `next` was looked for (there may be none)
        bool trackDue = false;  // it was played: another sound may have to be made ready
        QSet<int> badTracks;    // those that cannot be read
        std::shared_ptr<Voice> leaving;
        double leavingBaseDb = 0.0;
        double crossIn = -1.0; // the fade in of a sound that came after another; -1 for the first
        QString title;
        bool missing = false;
        QString error; // why there is no voice, if it is not the missing file
        bool noStop = false;
        double speed = 1.0;
        double baseDb = 0.0;  // the volume of the button, normalisation included
        Effects effects;      // as set on the button, before any random variation
        bool varyDue = true;  // the variation for the next play is not rolled yet
        double varyDb = 0.0;  // random variation of the volume for this play
        double varyPitch = 0.0; // random variation of the pitch for this play, in semitones
        double levelDb = 0.0; // set by a group on top of baseDb (see GroupAction)
        OutputMask outputs = 0;         // as set on the button
        OutputMask outputsOverride = 0; // set by the group or the cue that started the sound
        // Ducking: this sound lowers the others (duck) or is lowered by them (duckLevelDb).
        bool duck = false;
        double duckAmountDb = 0.0;
        int duckDownMs = 0;
        int duckUpMs = 0;
        bool duckPaletteOnly = false;
        QString duckGroupId; // lowers only the members of this group (empty: see duckPaletteOnly)
        QString groupId;     // the group this sound belongs to, for the ducking of a group
        double duckLevelDb = 0.0; // current reduction, 0 or negative
        double duckPeakDb = 0.0;  // the deepest reduction since the sound was last at full level
        int duckBackMs = 1000;    // time to come back, from the sound that lowered it most
        QVector<Marker> markers;  // those that fire a cue, in order of time
        int nextMarker = 0;       // each fires once per play, even in a part that is repeated
        bool markersArmed = false; // the sound was started and nobody has stopped it
        QVector<Marker> leavingMarkers; // those `leaving` has still to reach
        qint64 startedMs = 0;
        bool duckSeen = false;    // the reduction has been decided since the sound started
    };
    // A member of a group, found in the library or in the current palettes.
    struct Member {
        QString paletteId;
        int slot = 0; // index in its palette (hot jingles: 0..kHotSlots-1)
        Jingle jingle;
        OutputMask outputs = 0; // chosen by the group or the cue
    };
    struct PendingStep {
        qint64 dueMs = 0;
        Member member;
    };
    struct Ramp {
        QString key;
        double fromDb = 0.0;
        double toDb = 0.0;
        qint64 startMs = 0;
        qint64 lengthMs = 0;
    };

    // --- Player.cpp: the buttons and their sounds ---
    QString keyFor(int slot) const;
    QString keyFor(const QString &paletteId, int slot) const;
    Entry *entryFor(const QString &key);
    const Entry *entryFor(const QString &key) const;
    Entry *ensureEntry(const QString &key, const Jingle &jingle);
    void releaseEntry(const QString &key);
    void applyJingle(Entry &entry, const Jingle &jingle);
    void applyPositions(Voice &voice, const Jingle &jingle) const;
    // The effects of a button for one sound of its list, its random variation included.
    Effects effectsFor(const Entry &entry, bool first, bool followed) const;
    void sendEffects(Entry &entry);
    void applyLevel(Entry &entry);
    void syncPalette();
    void rollVariation(Entry &entry);
    void pollVariation();
    void startKey(const QString &key, bool fadeOthers, bool resetLevel = true);
    PlayMode effectiveMode(const Jingle &jingle) const;
    void fadeOutOthers(const QSet<QString> &keep);
    void noteStarted(const QString &key);
    bool isJingleKey(const QString &key) const;

    // --- PlayerTracks.cpp: buttons with several sounds ---
    std::shared_ptr<Voice> makeVoice(const QString &path, QString *error);
    void dropVoice(std::shared_ptr<Voice> &voice);
    void stopVoices(Entry &entry);
    void fadeOutVoices(Entry &entry, int milliseconds);
    int chooseTrack(const Entry &entry, bool afterCurrent) const;
    void prepareNext(Entry &entry);
    void setTrack(Entry &entry, int track, std::shared_ptr<Voice> voice);
    void readyTrack(Entry &entry);
    void restartEntry(Entry &entry);
    void playNext(Entry &entry, double crossfade);
    void pollTracks();

    // --- PlayerGroups.cpp: linked sounds and ducking ---
    const Jingle *findJingle(const QString &paletteId, int slot) const;
    QVector<Member> membersOf(const QString &groupId) const;
    void startMembers(QVector<Member> members, const QString &pendingKey);
    void runStep(const Member &member);
    void removeRamps(const QString &key);
    void pollGroups();
    void pollDucking(qint64 now);

    // --- PlayerCues.cpp: the cue list and the markers ---
    Member memberForStep(const CueStep &step) const;
    // What a cue does, whether it starts a group or runs its own actions.
    QVector<Member> membersOfCue(const Cue &cue) const;
    void fireCue(int index);
    void fireMarkerCue(const QString &cueId, qint64 soundStartedMs);
    void rewindMarkers(Entry &entry);
    void pollMarkers();
    void armFollow();
    void pollCues();

    // --- PlayerOutputs.cpp: the sound cards ---
    void applyOutputs(Entry &entry);
    void pollAudioDevice();
    void reportOutputs();

    // --- PlayerAnnounce.cpp: the time announce ---
    QDateTime now() const;
    QDateTime computeNextAnnounce(const QDateTime &from) const;
    void finishAnnounce();
    void pollAnnounce();

    Engine m_engine;
    QTimer m_timer;
    Palette m_palette;
    Palette m_hot;
    QHash<QString, Entry> m_entries;
    const Library *m_library = nullptr;
    QElapsedTimer m_clock; // time base of the group steps and ramps
    QHash<QString, QVector<PendingStep>> m_pendingSteps; // by group id
    QVector<Ramp> m_ramps;
    qint64 m_lastDuckMs = 0;
    qint64 m_nextDeviceCheckMs = 0;
    bool m_deviceReportedLost = false;
    OutputSetups m_outputs;
    std::array<bool, Engine::kBuses> m_outputReported{}; // the outputs said to be missing
    int m_cueCursor = 0;
    int m_syncTicks = 0;
    int m_lastCue = -1;
    int m_cueBeforeLast = -1; // the cue fired before the last one
    bool m_goUndoable = false;
    QString m_cueGroup;       // the group the last cue started, if any
    QStringList m_cueKeys;   // sounds the last cue started, to know when it has ended
    QStringList m_cueFinishing; // sounds it let finish: they count for its end, but it did not start them
    bool m_followArmed = false;
    bool m_followWaitEnd = false;
    bool m_followEndSeen = false;
    qint64 m_followDueMs = 0;
    qint64 m_cueFiredMs = 0;
    QHash<QString, qint64> m_cueTimes; // when each cue was last fired, by its id
    QStringList m_startOrder; // most recent last
    QString m_preListenKey;   // the button that is pre-listened to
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
