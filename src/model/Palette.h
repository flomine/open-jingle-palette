// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "audio/Effects.h"

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

#include <cstdint>

namespace ojp {

// The outputs a sound is sent to, one bit each: bit 0 is the main output. 0 means that nothing
// was chosen; the sound then goes where its group or cue says, or to the main output.
using OutputMask = uint32_t;
constexpr int kOutputCount = 8;

// How a button reacts to presses.
enum class PlayMode {
    Global,     // follow the auto repeat / touch play buttons of the main window
    Normal,     // press to play, press again to stop
    AutoRepeat, // press again to restart from the beginning
    Touch,      // plays only while the button is held down
};

// What a button does when the group it belongs to is started.
enum class GroupAction {
    Play,    // starts, after its delay (the buttons that start a group)
    Stop,    // stops the sound
    FadeTo,  // fades the sound to a level, relative to its own volume
    FadeOut, // fades the sound out and stops it
    Restart, // starts the sound again from its beginning
    Devamp,  // lets the repeated part of the sound finish, then goes on with the rest
};

// A set of buttons started by one press. The members are the buttons that
// carry the id of the group (see Jingle::groupId); the group itself only
// has a name.
struct Group {
    QString id;
    QString name;
    OutputMask outputs = 0; // where its sounds go when it is started (0: where each button says)
};

// What a cue does to one button: the same actions as a member of a group.
struct CueStep {
    QString uid; // the button, see Jingle::uid
    GroupAction action = GroupAction::Play;
    double delay = 0.0;   // seconds after the cue starts
    double gainDb = 0.0;  // Play: added to the volume; FadeTo: the level to reach
    double fade = 0.0;    // FadeTo / FadeOut: duration in seconds (0: the auto mix fade)
    bool operator==(const CueStep &o) const
    {
        return uid == o.uid && action == o.action && delay == o.delay && gainDb == o.gainDb && fade == o.fade;
    }
};

// When a cue starts without the operator pressing GO.
enum class CueFollow {
    None,       // only on GO
    AfterStart, // some time after the previous cue was started
    AfterEnd,   // some time after everything the previous cue started has ended
};

// One line of the cue list of a show.
struct Cue {
    QString id;      // made when a marker first refers to the cue
    QString number;  // "12", "Q12", "3A": free text, shown in front of the title
    QString title;
    QString line;    // the words, or what happens on stage, that the cue waits for
    QString note;    // for the operator
    QString script;  // page or line of the script
    QString groupId; // starts this group (empty: runs `steps` instead)
    QVector<CueStep> steps;
    CueFollow follow = CueFollow::None;
    double followDelay = 0.0;
    OutputMask outputs = 0; // where the sounds it starts go (0: where the group or the button says)
    QString label() const { return number.isEmpty() ? title : number + QStringLiteral(" — ") + title; }
    bool operator==(const Cue &o) const
    {
        return id == o.id && number == o.number && title == o.title && line == o.line && note == o.note && script == o.script
               && groupId == o.groupId && steps == o.steps && follow == o.follow && followDelay == o.followDelay
               && outputs == o.outputs;
    }
    QJsonObject toJson() const;
    static Cue fromJson(const QJsonObject &object);
};

// A place in a sound. When playback reaches it, it fires a cue.
struct Marker {
    double seconds = 0.0; // position in the file
    QString name;
    QString cueId;        // see Cue::id; empty: the marker is only a landmark
    bool operator==(const Marker &o) const { return seconds == o.seconds && name == o.name && cueId == o.cueId; }
};

// One button of a palette.
struct Jingle {
    // Another sound of the same button (see tracks).
    struct Track {
        QString path;
        double loudness = 0.0; // as Jingle::loudness, for this file
        QString loudnessPath;
        QString fingerprint;
        bool operator==(const Track &o) const
        {
            return path == o.path && loudness == o.loudness && loudnessPath == o.loudnessPath;
        }
    };
    enum class ListMode {
        InOrder, // one press plays them one after the other
        Random,  // each press plays one of them, never twice the same in a row
    };

    QString path;        // local file path or URL; empty means an unassigned button
    double gainDb = 0.0; // individual volume, in decibels
    bool loop = false;
    PlayMode mode = PlayMode::Global;
    // Once started, the jingle is not stopped by pressing its button again
    // nor faded out by auto mix; only Stop and Stop all end it.
    bool noStop = false;
    double startSeconds = 0.0; // playback starts (and loops back) here
    double endSeconds = 0.0;   // playback stops (or loops) here; 0 = end of file
    double offsetSeconds = 0.0; // the first playback starts this long after the start position
    // A part of the sound that is played `loopCount` times (0: until a cue or the operator lets
    // it finish) before the rest. It takes the place of `loop`. None when loopTo is 0.
    double loopFrom = 0.0;
    double loopTo = 0.0;
    int loopCount = 0;
    static constexpr int kMaxLoopCount = 999;
    bool hasLoopPart() const { return loopTo > loopFrom && !effects.reverse; }
    // The sound goes on until something stops it or lets it finish.
    bool isEndless() const { return hasLoopPart() ? loopCount == 0 : loop; }
    // The other sounds of a button that has several; `path` is the first one. The volume, the
    // effects and the outputs are for all of them; the positions, the repeated part and the
    // markers belong to the first. `loop` repeats the whole list, or the sound that was drawn.
    QVector<Track> tracks;
    ListMode listMode = ListMode::InOrder;
    double crossfade = 0.0; // seconds during which two sounds of the list overlap
    static constexpr double kMaxCrossfade = 30.0;
    bool hasList() const { return !tracks.isEmpty(); }
    bool isPlaylist() const { return hasList() && listMode == ListMode::InOrder; }
    int trackCount() const { return 1 + static_cast<int>(tracks.size()); }
    QString trackPath(int index) const { return index == 0 ? path : tracks.value(index - 1).path; }
    QStringList paths() const; // of every sound of the button, in order
    // The button as if this sound of the list were its only one.
    Jingle forTrack(int index) const;
    // Lets `visit` change the file of every sound of the button.
    void forEachFile(const std::function<void(QString &path, QString &fingerprint)> &visit);
    QVector<Marker> markers; // in order of time
    void sortMarkers();
    // Loudness normalisation: when on, the level of the sound is moved to the
    // target of the settings (see effectiveGainDb), on top of gainDb.
    bool normalize = false;
    // Measured integrated loudness of the file in LUFS (EBU R128). It only
    // counts for the file it was measured on (see hasLoudness).
    double loudness = 0.0;
    QString loudnessPath;
    Effects effects;
    OutputMask outputs = 0; // 0: the main output
    // Linked sounds: the group this button belongs to (empty: none) and its part
    // in it. Pressing a member that plays starts the whole group.
    QString groupId;
    GroupAction groupAction = GroupAction::Play;
    double groupDelay = 0.0;   // seconds between the start of the group and this action
    double groupGainDb = 0.0;  // Play: added to the button volume; FadeTo: the level to reach
    double groupFade = 0.0;    // FadeTo / FadeOut: duration in seconds (0: the auto mix fade)
    // Whether pressing the button starts its group.
    // Identity of the button for the cue list: made when a cue first refers to the
    // button, it follows the button when it moves, and a copy gets none.
    QString uid;
    // Becomes a new, independent button: no group, no identity.
    void forgetIdentity()
    {
        leaveGroup();
        uid.clear();
    }
    bool startsGroup() const { return !groupId.isEmpty() && groupAction == GroupAction::Play; }
    void leaveGroup()
    {
        groupId.clear();
        groupAction = GroupAction::Play;
        groupDelay = groupGainDb = groupFade = 0.0;
    }
    // Ducking: while this sound plays, the other sounds are lowered by duckDb and come
    // back afterwards (a voice over a music bed). Sounds that duck are never lowered.
    bool duck = false;
    double duckDb = -12.0;      // how far the other sounds go down (negative)
    double duckDown = 0.3;      // seconds to go down
    double duckUp = 1.0;        // seconds to come back
    bool duckPaletteOnly = false; // only lower the sounds of the same palette
    QString duckGroupId;        // only lower the members of this group (wins over duckPaletteOnly)
    QString label;  // custom caption; empty: derived from the file name
    QString color;  // custom button colour as "#rrggbb"; empty: default
    // Size and content fingerprint of the file (see Project::fingerprint), kept
    // in project files to find the file again when it was moved or renamed.
    QString fingerprint;

    static Jingle fromPath(const QString &path)
    {
        Jingle jingle;
        jingle.path = path;
        return jingle;
    }
    bool isEmpty() const { return path.isEmpty(); }
    bool hasLoudness() const { return !loudnessPath.isEmpty() && loudnessPath == path; }
    void setLoudness(double lufs)
    {
        loudness = lufs;
        loudnessPath = path;
    }
    // Files whose loudness is still to be measured.
    QStringList pathsWithoutLoudness() const;
    // Gives its loudness to every sound of the button that plays this file.
    void setLoudnessOf(const QString &file, double lufs);
    // The volume actually applied: gainDb, plus what brings the measured loudness
    // to `targetLufs` when normalisation is on and the loudness is known.
    double effectiveGainDb(double targetLufs) const;
    // Caption derived from the file name, like the original program did.
    QString displayName() const;
    // What the button shows: the custom label, or the name of the file.
    QString caption() const { return label.trimmed().isEmpty() ? displayName() : label.trimmed(); }

    // Takes the volume, effects and colour of another button, and keeps
    // everything else (sound, label, play mode, positions).
    void copySettingsFrom(const Jingle &other)
    {
        gainDb = other.gainDb;
        normalize = other.normalize;
        effects = other.effects;
        color = other.color;
    }

    QJsonObject toJson() const;
    static Jingle fromJson(const QJsonObject &object);
    bool operator==(const Jingle &other) const;
    bool operator!=(const Jingle &other) const { return !(*this == other); }
};

// A named page of jingles, laid out as a grid of rows and columns.
// Button numbers count row by row: button `i` is at row `i / columns`,
// column `i % columns`.
struct Palette {
    static constexpr int kMinRows = 1;
    static constexpr int kMaxRows = 12;
    static constexpr int kMinColumns = 3;
    static constexpr int kMaxColumns = 10;
    static constexpr int kDefaultRows = 5;
    static constexpr int kDefaultColumns = 6;
    static constexpr int kDefaultSize = kDefaultRows * kDefaultColumns;
    static constexpr int kMaxSize = kMaxRows * kMaxColumns;

    QString id;   // stable identifier, survives renaming
    QString name;
    int rows = kDefaultRows;
    int columns = kDefaultColumns;
    // Always rows * columns entries.
    QVector<Jingle> jingles = QVector<Jingle>(kDefaultSize);

    int size() const { return rows * columns; }
    // Changes the grid; every button keeps its row and column. Buttons
    // outside the new grid are dropped.
    void setGrid(int newRows, int newColumns);
    // Inserts an empty row so that it becomes row `at` (0..rows); the rows
    // from `at` on move down. False if the grid is already at its maximum.
    bool insertRow(int at);
    // Removes a row, whatever it holds; the following rows move up. False if
    // there is only one row left.
    bool removeRow(int row);
    // Numbers (from 0) of the buttons of a row that have a sound.
    QVector<int> assignedInRow(int row) const;
    // Moves the sounds of a row or column to free buttons elsewhere in the
    // palette (the nearest ones, going down then wrapping around), so that
    // the row or column can be deleted. Returns false, and changes nothing,
    // if there are not enough free buttons.
    bool freeRow(int row);
    bool freeColumn(int column);
    // The same for columns: the columns from `at` on move to the right, and
    // there are from kMinColumns to kMaxColumns of them.
    bool insertColumn(int at);
    bool removeColumn(int column);
    QVector<int> assignedInColumn(int column) const;

    static Palette create(const QString &name);
    QJsonObject toJson() const;
    static Palette fromJson(const QJsonObject &object);
};

// All palettes of the user, stored as a single JSON file.
class Library {
public:
    QVector<Palette> palettes;
    // The hot jingles are always 2 rows of 6 buttons; only the first rows
    // may be shown.
    static constexpr int kHotRows = 2;
    static constexpr int kHotColumns = 6;
    // Jingles shown on every palette.
    Palette hot = hotPalette();

    static Palette hotPalette()
    {
        Palette palette;
        palette.id = QStringLiteral("hot");
        palette.name = QStringLiteral("Hot jingles");
        palette.setGrid(kHotRows, kHotColumns);
        return palette;
    }

    // Groups of linked sounds, shared by all palettes and the hot jingles.
    QVector<Group> groups;
    int indexOfGroup(const QString &id) const;
    const Group *findGroup(const QString &id) const;
    QString uniqueGroupName(const QString &base) const;
    // Creates a group; its name is made unique.
    Group addGroup(const QString &name);
    // Deletes a group; its members stay on their buttons but leave it.
    void removeGroup(const QString &id);
    // Makes the buttons whose group does not exist leave it.
    void pruneGroups();
    int memberCount(const QString &groupId) const;

    // The cue list of the show.
    QVector<Cue> cues;
    // Where a button is, by its uid; the palette id of the hot jingles is "hot".
    struct Location {
        QString paletteId;
        int slot = -1;
        bool valid() const { return slot >= 0; }
    };
    Location locate(const QString &uid) const;
    // The uid of a button, made if it has none yet.
    QString ensureUid(const QString &paletteId, int slot);
    // Every output chosen by a button, a group or a cue.
    OutputMask usedOutputs() const;
    // Removes the steps of the cues that point at buttons that no longer exist, and makes the
    // markers forget the cues that no longer exist.
    void pruneCues();
    // Gives an id to the cues that have none, so that markers can refer to them.
    void ensureCueIds();
    int indexOfCue(const QString &id) const; // -1 when there is none

    int indexOfId(const QString &id) const;
    int indexOfName(const QString &name) const;
    // Returns `base`, or `base (2)`, `base (3)`... so that names stay unique.
    QString uniqueName(const QString &base) const;

    QByteArray toJson() const;
    bool fromJson(const QByteArray &data, QString *error = nullptr);
    bool load(const QString &fileName, QString *error = nullptr);
    bool save(const QString &fileName, QString *error = nullptr) const;
};

QString groupActionName(GroupAction action);
GroupAction groupActionFromName(const QString &name);
QString playModeName(PlayMode mode);
PlayMode playModeFromName(const QString &name);
double gainFromDb(double db);
double dbFromGain(double gain);

} // namespace ojp
