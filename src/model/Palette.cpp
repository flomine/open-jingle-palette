// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Palette.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QUrl>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <cmath>

namespace ojp {

namespace {
constexpr int kFormatVersion = 2; // 2: palettes have a variable grid

// Outputs are stored by number, from 1: "outputs": [1, 3].
void insertOutputs(QJsonObject &object, OutputMask outputs)
{
    if (outputs == 0)
        return;
    QJsonArray list;
    for (int i = 0; i < kOutputCount; ++i) {
        if (outputs & (1u << i))
            list.append(i + 1);
    }
    object.insert(QStringLiteral("outputs"), list);
}

OutputMask readOutputs(const QJsonObject &object)
{
    OutputMask outputs = 0;
    for (const QJsonValue &value : object.value(QStringLiteral("outputs")).toArray()) {
        const int number = value.toInt();
        if (number >= 1 && number <= kOutputCount)
            outputs |= 1u << (number - 1);
    }
    return outputs;
}
}

QString groupActionName(GroupAction action)
{
    switch (action) {
    case GroupAction::Stop:
        return QStringLiteral("stop");
    case GroupAction::FadeTo:
        return QStringLiteral("fadeTo");
    case GroupAction::FadeOut:
        return QStringLiteral("fadeOut");
    case GroupAction::Restart:
        return QStringLiteral("restart");
    case GroupAction::Devamp:
        return QStringLiteral("devamp");
    case GroupAction::Play:
        break;
    }
    return QStringLiteral("play");
}

GroupAction groupActionFromName(const QString &name)
{
    if (name == QLatin1String("stop"))
        return GroupAction::Stop;
    if (name == QLatin1String("fadeTo"))
        return GroupAction::FadeTo;
    if (name == QLatin1String("fadeOut"))
        return GroupAction::FadeOut;
    if (name == QLatin1String("restart"))
        return GroupAction::Restart;
    if (name == QLatin1String("devamp"))
        return GroupAction::Devamp;
    return GroupAction::Play;
}

QString playModeName(PlayMode mode)
{
    switch (mode) {
    case PlayMode::Normal:
        return QStringLiteral("normal");
    case PlayMode::AutoRepeat:
        return QStringLiteral("repeat");
    case PlayMode::Touch:
        return QStringLiteral("touch");
    case PlayMode::Global:
        break;
    }
    return QStringLiteral("global");
}

PlayMode playModeFromName(const QString &name)
{
    if (name == QLatin1String("normal"))
        return PlayMode::Normal;
    if (name == QLatin1String("repeat"))
        return PlayMode::AutoRepeat;
    if (name == QLatin1String("touch"))
        return PlayMode::Touch;
    return PlayMode::Global;
}

double gainFromDb(double db)
{
    return std::pow(10.0, db / 20.0);
}

double dbFromGain(double gain)
{
    if (gain <= 0.0)
        return -96.0;
    return 20.0 * std::log10(gain);
}

QString Jingle::displayName() const
{
    if (path.isEmpty())
        return {};
    QString name;
    if (path.contains(QLatin1String("://"))) {
        const QUrl url(path);
        name = QFileInfo(url.path()).completeBaseName();
        if (name.isEmpty())
            name = url.host();
    } else {
        // Accept both separators: palettes may come from Windows.
        QString normalized = path;
        normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
        name = QFileInfo(normalized).completeBaseName();
    }
    name.replace(QLatin1Char('_'), QLatin1Char(' '));
    return name.trimmed();
}

QStringList Jingle::paths() const
{
    QStringList list;
    if (!path.isEmpty())
        list << path;
    for (const Track &track : tracks)
        list << track.path;
    return list;
}

Jingle Jingle::forTrack(int index) const
{
    Jingle one = *this;
    one.tracks.clear();
    if (index <= 0 || index > tracks.size())
        return one;
    const Track &track = tracks[index - 1];
    one.path = track.path;
    one.loudness = track.loudness;
    one.loudnessPath = track.loudnessPath;
    one.fingerprint = track.fingerprint;
    one.startSeconds = one.endSeconds = one.offsetSeconds = 0.0;
    one.loopFrom = one.loopTo = 0.0;
    one.loopCount = 0;
    one.markers.clear();
    return one;
}

void Jingle::forEachFile(const std::function<void(QString &, QString &)> &visit)
{
    if (!path.isEmpty())
        visit(path, fingerprint);
    for (Track &track : tracks)
        visit(track.path, track.fingerprint);
}

QStringList Jingle::pathsWithoutLoudness() const
{
    QStringList list;
    if (!path.isEmpty() && !hasLoudness())
        list << path;
    for (const Track &track : tracks) {
        if (track.loudnessPath != track.path)
            list << track.path;
    }
    return list;
}

void Jingle::setLoudnessOf(const QString &file, double lufs)
{
    if (path == file)
        setLoudness(lufs);
    for (Track &track : tracks) {
        if (track.path == file) {
            track.loudness = lufs;
            track.loudnessPath = file;
        }
    }
}

QJsonObject Jingle::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("path"), path);
    if (hasList()) {
        QJsonArray list;
        for (const Track &track : tracks) {
            QJsonObject t;
            t.insert(QStringLiteral("path"), track.path);
            if (track.loudnessPath == track.path)
                t.insert(QStringLiteral("loudness"), std::round(track.loudness * 10.0) / 10.0);
            if (!track.fingerprint.isEmpty())
                t.insert(QStringLiteral("fingerprint"), track.fingerprint);
            list.append(t);
        }
        object.insert(QStringLiteral("tracks"), list);
        if (listMode == ListMode::Random)
            object.insert(QStringLiteral("random"), true);
        if (crossfade > 0.0)
            object.insert(QStringLiteral("crossfade"), crossfade);
    }
    if (gainDb != 0.0)
        object.insert(QStringLiteral("gainDb"), gainDb);
    if (loop)
        object.insert(QStringLiteral("loop"), true);
    if (mode != PlayMode::Global)
        object.insert(QStringLiteral("mode"), playModeName(mode));
    if (noStop)
        object.insert(QStringLiteral("noStop"), true);
    if (startSeconds > 0.0)
        object.insert(QStringLiteral("start"), startSeconds);
    if (endSeconds > 0.0)
        object.insert(QStringLiteral("end"), endSeconds);
    if (offsetSeconds > 0.0)
        object.insert(QStringLiteral("offset"), offsetSeconds);
    if (loopTo > loopFrom) {
        QJsonObject part;
        part.insert(QStringLiteral("from"), loopFrom);
        part.insert(QStringLiteral("to"), loopTo);
        if (loopCount > 0)
            part.insert(QStringLiteral("count"), loopCount);
        object.insert(QStringLiteral("loopPart"), part);
    }
    if (!markers.isEmpty()) {
        QJsonArray list;
        for (const Marker &marker : markers) {
            QJsonObject m;
            m.insert(QStringLiteral("at"), marker.seconds);
            if (!marker.name.isEmpty())
                m.insert(QStringLiteral("name"), marker.name);
            if (!marker.cueId.isEmpty())
                m.insert(QStringLiteral("cue"), marker.cueId);
            list.append(m);
        }
        object.insert(QStringLiteral("markers"), list);
    }
    if (normalize)
        object.insert(QStringLiteral("normalize"), true);
    if (hasLoudness())
        object.insert(QStringLiteral("loudness"), std::round(loudness * 10.0) / 10.0);
    if (!uid.isEmpty())
        object.insert(QStringLiteral("uid"), uid);
    insertOutputs(object, outputs);
    if (!groupId.isEmpty()) {
        QJsonObject group;
        group.insert(QStringLiteral("id"), groupId);
        group.insert(QStringLiteral("action"), groupActionName(groupAction));
        if (groupDelay > 0.0)
            group.insert(QStringLiteral("delay"), groupDelay);
        if (groupGainDb != 0.0)
            group.insert(QStringLiteral("gainDb"), groupGainDb);
        if (groupFade > 0.0)
            group.insert(QStringLiteral("fade"), groupFade);
        object.insert(QStringLiteral("group"), group);
    }
    if (duck) {
        QJsonObject ducking;
        ducking.insert(QStringLiteral("db"), duckDb);
        ducking.insert(QStringLiteral("down"), duckDown);
        ducking.insert(QStringLiteral("up"), duckUp);
        if (!duckGroupId.isEmpty())
            ducking.insert(QStringLiteral("group"), duckGroupId);
        else if (duckPaletteOnly)
            ducking.insert(QStringLiteral("paletteOnly"), true);
        object.insert(QStringLiteral("duck"), ducking);
    }
    if (!label.isEmpty())
        object.insert(QStringLiteral("label"), label);
    if (!color.isEmpty())
        object.insert(QStringLiteral("color"), color);
    if (!fingerprint.isEmpty())
        object.insert(QStringLiteral("fingerprint"), fingerprint);
    if (effects.hasEq()) {
        QJsonArray eq;
        for (double gain : effects.eq)
            eq.append(gain);
        object.insert(QStringLiteral("eq"), eq);
    }
    if (effects.hasFilters()) {
        QJsonObject filters;
        if (effects.highPass > 0.0)
            filters.insert(QStringLiteral("highPass"), effects.highPass);
        if (effects.lowPass > 0.0)
            filters.insert(QStringLiteral("lowPass"), effects.lowPass);
        object.insert(QStringLiteral("filters"), filters);
    }
    if (effects.hasReverb()) {
        QJsonObject reverb;
        reverb.insert(QStringLiteral("mix"), effects.reverbMix);
        reverb.insert(QStringLiteral("room"), effects.reverbRoom);
        reverb.insert(QStringLiteral("damping"), effects.reverbDamping);
        object.insert(QStringLiteral("reverb"), reverb);
    }
    if (effects.hasDistortion())
        object.insert(QStringLiteral("distortion"), effects.distortion);
    if (effects.hasBitCrusher()) {
        QJsonObject crusher;
        crusher.insert(QStringLiteral("bits"), effects.crushBits);
        crusher.insert(QStringLiteral("rate"), effects.crushRate);
        object.insert(QStringLiteral("crusher"), crusher);
    }
    if (effects.hasCompressor()) {
        QJsonObject compressor;
        compressor.insert(QStringLiteral("threshold"), effects.compThreshold);
        compressor.insert(QStringLiteral("ratio"), effects.compRatio);
        compressor.insert(QStringLiteral("attack"), effects.compAttack);
        compressor.insert(QStringLiteral("release"), effects.compRelease);
        compressor.insert(QStringLiteral("makeup"), effects.compMakeup);
        object.insert(QStringLiteral("compressor"), compressor);
    }
    if (effects.hasLimiter())
        object.insert(QStringLiteral("limiter"), effects.limitCeiling);
    if (effects.hasEcho()) {
        QJsonObject echo;
        echo.insert(QStringLiteral("mix"), effects.echoMix);
        echo.insert(QStringLiteral("time"), effects.echoTime);
        echo.insert(QStringLiteral("repeats"), effects.echoRepeats);
        object.insert(QStringLiteral("echo"), echo);
    }
    if (effects.hasPan())
        object.insert(QStringLiteral("pan"), effects.pan);
    if (effects.hasReverse())
        object.insert(QStringLiteral("reverse"), true);
    if (effects.hasLoopFade())
        object.insert(QStringLiteral("loopFade"), effects.loopFade);
    if (effects.hasVariation()) {
        QJsonObject vary;
        vary.insert(QStringLiteral("pitch"), effects.varyPitch);
        vary.insert(QStringLiteral("volume"), effects.varyVolume);
        object.insert(QStringLiteral("vary"), vary);
    }
    if (effects.hasWidth())
        object.insert(QStringLiteral("width"), effects.width);
    if (effects.hasFades()) {
        QJsonObject fade;
        fade.insert(QStringLiteral("in"), effects.fadeIn);
        fade.insert(QStringLiteral("out"), effects.fadeOut);
        fade.insert(QStringLiteral("curve"), static_cast<int>(effects.fadeCurve));
        object.insert(QStringLiteral("fade"), fade);
    }
    if (effects.hasSpeedChange()) {
        QJsonObject speed;
        speed.insert(QStringLiteral("tempo"), effects.tempo);
        speed.insert(QStringLiteral("pitch"), effects.pitch);
        speed.insert(QStringLiteral("rate"), effects.rate);
        object.insert(QStringLiteral("speed"), speed);
    }
    return object;
}

Jingle Jingle::fromJson(const QJsonObject &object)
{
    Jingle jingle;
    jingle.path = object.value(QStringLiteral("path")).toString();
    for (const QJsonValue &value : object.value(QStringLiteral("tracks")).toArray()) {
        const QJsonObject t = value.toObject();
        Track track;
        track.path = t.value(QStringLiteral("path")).toString();
        if (track.path.isEmpty() || jingle.path.isEmpty())
            continue;
        if (t.contains(QStringLiteral("loudness"))) {
            track.loudness = std::clamp(t.value(QStringLiteral("loudness")).toDouble(), -100.0, 20.0);
            track.loudnessPath = track.path;
        }
        track.fingerprint = t.value(QStringLiteral("fingerprint")).toString();
        jingle.tracks.append(track);
    }
    if (jingle.hasList()) {
        if (object.value(QStringLiteral("random")).toBool(false))
            jingle.listMode = ListMode::Random;
        jingle.crossfade = std::clamp(object.value(QStringLiteral("crossfade")).toDouble(0.0), 0.0, kMaxCrossfade);
    }
    jingle.gainDb = object.value(QStringLiteral("gainDb")).toDouble(0.0);
    jingle.loop = object.value(QStringLiteral("loop")).toBool(false);
    jingle.mode = playModeFromName(object.value(QStringLiteral("mode")).toString());
    jingle.noStop = object.value(QStringLiteral("noStop")).toBool(false);
    jingle.startSeconds = std::max(0.0, object.value(QStringLiteral("start")).toDouble(0.0));
    jingle.endSeconds = std::max(0.0, object.value(QStringLiteral("end")).toDouble(0.0));
    jingle.offsetSeconds = std::max(0.0, object.value(QStringLiteral("offset")).toDouble(0.0));
    const QJsonObject part = object.value(QStringLiteral("loopPart")).toObject();
    const double partFrom = std::max(0.0, part.value(QStringLiteral("from")).toDouble(0.0));
    const double partTo = part.value(QStringLiteral("to")).toDouble(0.0);
    if (partTo > partFrom) {
        jingle.loopFrom = partFrom;
        jingle.loopTo = partTo;
        jingle.loopCount = std::clamp(part.value(QStringLiteral("count")).toInt(0), 0, kMaxLoopCount);
    }
    for (const QJsonValue &value : object.value(QStringLiteral("markers")).toArray()) {
        const QJsonObject m = value.toObject();
        jingle.markers.append({std::max(0.0, m.value(QStringLiteral("at")).toDouble(0.0)),
                               m.value(QStringLiteral("name")).toString(), m.value(QStringLiteral("cue")).toString()});
    }
    jingle.sortMarkers();
    jingle.normalize = object.value(QStringLiteral("normalize")).toBool(false);
    jingle.uid = object.value(QStringLiteral("uid")).toString();
    jingle.outputs = readOutputs(object);
    if (object.contains(QStringLiteral("group"))) {
        const QJsonObject group = object.value(QStringLiteral("group")).toObject();
        jingle.groupId = group.value(QStringLiteral("id")).toString();
        if (!jingle.groupId.isEmpty()) {
            jingle.groupAction = groupActionFromName(group.value(QStringLiteral("action")).toString());
            jingle.groupDelay = std::clamp(group.value(QStringLiteral("delay")).toDouble(0.0), 0.0, 600.0);
            jingle.groupGainDb = std::clamp(group.value(QStringLiteral("gainDb")).toDouble(0.0), -60.0, 24.0);
            jingle.groupFade = std::clamp(group.value(QStringLiteral("fade")).toDouble(0.0), 0.0, 60.0);
        }
    }
    if (object.contains(QStringLiteral("duck"))) {
        const QJsonObject ducking = object.value(QStringLiteral("duck")).toObject();
        jingle.duck = true;
        jingle.duckDb = std::clamp(ducking.value(QStringLiteral("db")).toDouble(-12.0), -60.0, 0.0);
        jingle.duckDown = std::clamp(ducking.value(QStringLiteral("down")).toDouble(0.3), 0.0, 30.0);
        jingle.duckUp = std::clamp(ducking.value(QStringLiteral("up")).toDouble(1.0), 0.0, 30.0);
        jingle.duckPaletteOnly = ducking.value(QStringLiteral("paletteOnly")).toBool(false);
        jingle.duckGroupId = ducking.value(QStringLiteral("group")).toString();
    }
    if (object.contains(QStringLiteral("loudness")))
        jingle.setLoudness(std::clamp(object.value(QStringLiteral("loudness")).toDouble(), -100.0, 20.0));
    jingle.label = object.value(QStringLiteral("label")).toString();
    jingle.color = object.value(QStringLiteral("color")).toString();
    jingle.fingerprint = object.value(QStringLiteral("fingerprint")).toString();
    const QJsonArray eq = object.value(QStringLiteral("eq")).toArray();
    for (int i = 0; i < Effects::kBands && i < eq.size(); ++i)
        jingle.effects.eq[i] = std::clamp(eq[i].toDouble(), -Effects::kMaxBandGain, Effects::kMaxBandGain);
    const QJsonObject filters = object.value(QStringLiteral("filters")).toObject();
    auto frequency = [&](const char *key, double low, double high) {
        const double hz = filters.value(QLatin1String(key)).toDouble(0.0);
        return hz > 0.0 ? std::clamp(hz, low, high) : 0.0;
    };
    jingle.effects.highPass = frequency("highPass", Effects::kMinHighPassHz, Effects::kMaxHighPassHz);
    jingle.effects.lowPass = frequency("lowPass", Effects::kMinLowPassHz, Effects::kMaxLowPassHz);
    jingle.effects.distortion = std::clamp(object.value(QStringLiteral("distortion")).toDouble(0.0), 0.0, 100.0);
    const QJsonObject crusher = object.value(QStringLiteral("crusher")).toObject();
    jingle.effects.crushBits = std::clamp(crusher.value(QStringLiteral("bits")).toDouble(Effects::kFullBits),
                                          Effects::kMinCrushBits, Effects::kFullBits);
    jingle.effects.crushRate = std::clamp(crusher.value(QStringLiteral("rate")).toDouble(Effects::kFullRate),
                                          Effects::kMinCrushRate, Effects::kFullRate);
    const QJsonObject compressor = object.value(QStringLiteral("compressor")).toObject();
    const double threshold = compressor.value(QStringLiteral("threshold")).toDouble(0.0);
    if (threshold < 0.0) {
        Effects &fx = jingle.effects;
        fx.compThreshold = std::clamp(threshold, Effects::kMinThresholdDb, -0.5);
        fx.compRatio = std::clamp(compressor.value(QStringLiteral("ratio")).toDouble(4.0), Effects::kMinRatio,
                                  Effects::kMaxRatio);
        fx.compAttack = std::clamp(compressor.value(QStringLiteral("attack")).toDouble(10.0), Effects::kMinAttackMs,
                                   Effects::kMaxAttackMs);
        fx.compRelease = std::clamp(compressor.value(QStringLiteral("release")).toDouble(150.0),
                                    Effects::kMinReleaseMs, Effects::kMaxReleaseMs);
        fx.compMakeup = std::clamp(compressor.value(QStringLiteral("makeup")).toDouble(0.0), 0.0,
                                   Effects::kMaxMakeupDb);
    }
    const double ceiling = object.value(QStringLiteral("limiter")).toDouble(0.0);
    if (ceiling < 0.0)
        jingle.effects.limitCeiling = std::clamp(ceiling, Effects::kMinCeilingDb, Effects::kMaxCeilingDb);
    const QJsonObject echo = object.value(QStringLiteral("echo")).toObject();
    jingle.effects.echoMix = std::clamp(echo.value(QStringLiteral("mix")).toDouble(0.0), 0.0, 100.0);
    jingle.effects.echoTime = std::clamp(echo.value(QStringLiteral("time")).toDouble(350.0), Effects::kMinEchoMs,
                                         Effects::kMaxEchoMs);
    jingle.effects.echoRepeats = std::clamp(echo.value(QStringLiteral("repeats")).toDouble(35.0), 0.0,
                                            Effects::kMaxEchoRepeats);
    const QJsonObject reverb = object.value(QStringLiteral("reverb")).toObject();
    jingle.effects.reverbMix = std::clamp(reverb.value(QStringLiteral("mix")).toDouble(0.0), 0.0, 100.0);
    jingle.effects.reverbRoom = std::clamp(reverb.value(QStringLiteral("room")).toDouble(50.0), 0.0, 100.0);
    jingle.effects.reverbDamping = std::clamp(reverb.value(QStringLiteral("damping")).toDouble(50.0), 0.0, 100.0);
    jingle.effects.pan = std::clamp(object.value(QStringLiteral("pan")).toDouble(0.0), -100.0, 100.0);
    jingle.effects.reverse = object.value(QStringLiteral("reverse")).toBool(false);
    jingle.effects.loopFade = std::clamp(object.value(QStringLiteral("loopFade")).toDouble(0.0), 0.0, Effects::kMaxLoopFade);
    const QJsonObject vary = object.value(QStringLiteral("vary")).toObject();
    jingle.effects.varyPitch = std::clamp(vary.value(QStringLiteral("pitch")).toDouble(0.0), 0.0, Effects::kMaxVaryPitch);
    jingle.effects.varyVolume = std::clamp(vary.value(QStringLiteral("volume")).toDouble(0.0), 0.0, Effects::kMaxVaryVolume);
    jingle.effects.width = std::clamp(object.value(QStringLiteral("width")).toDouble(Effects::kNormalWidth), 0.0, Effects::kMaxWidth);
    const QJsonObject fade = object.value(QStringLiteral("fade")).toObject();
    jingle.effects.fadeIn = std::clamp(fade.value(QStringLiteral("in")).toDouble(0.0), 0.0, Effects::kMaxFadeSeconds);
    jingle.effects.fadeOut = std::clamp(fade.value(QStringLiteral("out")).toDouble(0.0), 0.0, Effects::kMaxFadeSeconds);
    jingle.effects.fadeCurve = static_cast<FadeCurve>(
        std::clamp(fade.value(QStringLiteral("curve")).toInt(0), 0, static_cast<int>(FadeCurve::SCurve)));
    const QJsonObject speed = object.value(QStringLiteral("speed")).toObject();
    jingle.effects.tempo = std::clamp(speed.value(QStringLiteral("tempo")).toDouble(0.0), Effects::kMinSpeedPercent,
                                      Effects::kMaxSpeedPercent);
    jingle.effects.pitch = std::clamp(speed.value(QStringLiteral("pitch")).toDouble(0.0), -Effects::kMaxPitchSemitones,
                                      Effects::kMaxPitchSemitones);
    jingle.effects.rate = std::clamp(speed.value(QStringLiteral("rate")).toDouble(0.0), Effects::kMinSpeedPercent,
                                     Effects::kMaxSpeedPercent);
    return jingle;
}

void Jingle::sortMarkers()
{
    std::stable_sort(markers.begin(), markers.end(),
                     [](const Marker &a, const Marker &b) { return a.seconds < b.seconds; });
}

double Jingle::effectiveGainDb(double targetLufs) const
{
    double db = gainDb;
    if (normalize && hasLoudness())
        db += targetLufs - loudness;
    return std::clamp(db, -60.0, 24.0);
}

bool Jingle::operator==(const Jingle &other) const
{
    return path == other.path && tracks == other.tracks && listMode == other.listMode
           && crossfade == other.crossfade && uid == other.uid && outputs == other.outputs && gainDb == other.gainDb && loop == other.loop && mode == other.mode
           && noStop == other.noStop && startSeconds == other.startSeconds
           && endSeconds == other.endSeconds && offsetSeconds == other.offsetSeconds
           && loopFrom == other.loopFrom && loopTo == other.loopTo && loopCount == other.loopCount
           && markers == other.markers && effects == other.effects
           && groupId == other.groupId && groupAction == other.groupAction && groupDelay == other.groupDelay
           && groupGainDb == other.groupGainDb && groupFade == other.groupFade
           && duck == other.duck && duckDb == other.duckDb && duckDown == other.duckDown
           && duckUp == other.duckUp && duckPaletteOnly == other.duckPaletteOnly
           && duckGroupId == other.duckGroupId
           && normalize == other.normalize && loudness == other.loudness && loudnessPath == other.loudnessPath
           && label == other.label && color == other.color;
}

void Palette::setGrid(int newRows, int newColumns)
{
    newRows = std::clamp(newRows, kMinRows, kMaxRows);
    newColumns = std::clamp(newColumns, kMinColumns, kMaxColumns);
    QVector<Jingle> grid(newRows * newColumns);
    for (int row = 0; row < std::min(rows, newRows); ++row) {
        for (int column = 0; column < std::min(columns, newColumns); ++column)
            grid[row * newColumns + column] = jingles.value(row * columns + column);
    }
    jingles = grid;
    rows = newRows;
    columns = newColumns;
}

bool Palette::insertRow(int at)
{
    if (rows >= kMaxRows)
        return false;
    at = std::clamp(at, 0, rows);
    jingles.insert(at * columns, columns, Jingle());
    ++rows;
    return true;
}

bool Palette::removeRow(int row)
{
    if (rows <= kMinRows || row < 0 || row >= rows)
        return false;
    jingles.remove(row * columns, columns);
    --rows;
    return true;
}

QVector<int> Palette::assignedInRow(int row) const
{
    QVector<int> found;
    if (row < 0 || row >= rows)
        return found;
    for (int column = 0; column < columns; ++column) {
        if (!jingles[row * columns + column].isEmpty())
            found.append(row * columns + column);
    }
    return found;
}

namespace {

// Moves the jingles at `line` to free slots outside of it.
bool moveOut(QVector<Jingle> &jingles, const QVector<int> &line)
{
    QVector<int> assigned;
    for (int slot : line) {
        if (!jingles[slot].isEmpty())
            assigned.append(slot);
    }
    if (assigned.isEmpty())
        return true;
    // Free slots, starting after the last slot of the line and wrapping around.
    QVector<int> free;
    const int total = jingles.size();
    for (int step = 1; step <= total; ++step) {
        const int slot = (line.last() + step) % total;
        if (jingles[slot].isEmpty() && !line.contains(slot))
            free.append(slot);
    }
    if (free.size() < assigned.size())
        return false;
    for (int i = 0; i < assigned.size(); ++i) {
        jingles[free[i]] = jingles[assigned[i]];
        jingles[assigned[i]] = Jingle();
    }
    return true;
}

} // namespace

bool Palette::freeRow(int row)
{
    if (row < 0 || row >= rows)
        return false;
    QVector<int> line;
    for (int column = 0; column < columns; ++column)
        line.append(row * columns + column);
    return moveOut(jingles, line);
}

bool Palette::freeColumn(int column)
{
    if (column < 0 || column >= columns)
        return false;
    QVector<int> line;
    for (int row = 0; row < rows; ++row)
        line.append(row * columns + column);
    return moveOut(jingles, line);
}

bool Palette::insertColumn(int at)
{
    if (columns >= kMaxColumns)
        return false;
    at = std::clamp(at, 0, columns);
    QVector<Jingle> grid;
    grid.reserve(rows * (columns + 1));
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column <= columns; ++column) {
            if (column < at)
                grid.append(jingles[row * columns + column]);
            else if (column == at)
                grid.append(Jingle());
            else
                grid.append(jingles[row * columns + column - 1]);
        }
    }
    jingles = grid;
    ++columns;
    return true;
}

bool Palette::removeColumn(int column)
{
    if (columns <= kMinColumns || column < 0 || column >= columns)
        return false;
    QVector<Jingle> grid;
    grid.reserve(rows * (columns - 1));
    for (int row = 0; row < rows; ++row) {
        for (int c = 0; c < columns; ++c) {
            if (c != column)
                grid.append(jingles[row * columns + c]);
        }
    }
    jingles = grid;
    --columns;
    return true;
}

QVector<int> Palette::assignedInColumn(int column) const
{
    QVector<int> found;
    if (column < 0 || column >= columns)
        return found;
    for (int row = 0; row < rows; ++row) {
        if (!jingles[row * columns + column].isEmpty())
            found.append(row * columns + column);
    }
    return found;
}

Palette Palette::create(const QString &name)
{
    Palette palette;
    palette.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    palette.name = name;
    return palette;
}

QJsonObject Palette::toJson() const
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), id);
    object.insert(QStringLiteral("name"), name);
    object.insert(QStringLiteral("rows"), rows);
    object.insert(QStringLiteral("columns"), columns);
    QJsonArray buttons;
    for (int i = 0; i < size(); ++i) {
        if (jingles[i].isEmpty())
            continue;
        QJsonObject button = jingles[i].toJson();
        button.insert(QStringLiteral("slot"), i);
        buttons.append(button);
    }
    object.insert(QStringLiteral("jingles"), buttons);
    return object;
}

Palette Palette::fromJson(const QJsonObject &object)
{
    Palette palette;
    palette.id = object.value(QStringLiteral("id")).toString();
    if (palette.id.isEmpty())
        palette.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    palette.name = object.value(QStringLiteral("name")).toString();
    // Files of version 1 have no grid: they are always 5 rows of 6 buttons.
    palette.setGrid(object.value(QStringLiteral("rows")).toInt(kDefaultRows),
                    object.value(QStringLiteral("columns")).toInt(kDefaultColumns));
    const QJsonArray buttons = object.value(QStringLiteral("jingles")).toArray();
    for (const QJsonValue &value : buttons) {
        const QJsonObject button = value.toObject();
        const int slot = button.value(QStringLiteral("slot")).toInt(-1);
        if (slot >= 0 && slot < palette.size())
            palette.jingles[slot] = Jingle::fromJson(button);
    }
    return palette;
}

QJsonObject Cue::toJson() const
{
    QJsonObject object;
    if (!id.isEmpty())
        object.insert(QStringLiteral("id"), id);
    object.insert(QStringLiteral("number"), number);
    object.insert(QStringLiteral("title"), title);
    if (!line.isEmpty())
        object.insert(QStringLiteral("line"), line);
    if (!note.isEmpty())
        object.insert(QStringLiteral("note"), note);
    if (!script.isEmpty())
        object.insert(QStringLiteral("script"), script);
    if (!groupId.isEmpty())
        object.insert(QStringLiteral("group"), groupId);
    if (!steps.isEmpty()) {
        QJsonArray list;
        for (const CueStep &step : steps) {
            QJsonObject s;
            s.insert(QStringLiteral("uid"), step.uid);
            s.insert(QStringLiteral("action"), groupActionName(step.action));
            if (step.delay > 0.0)
                s.insert(QStringLiteral("delay"), step.delay);
            if (step.gainDb != 0.0)
                s.insert(QStringLiteral("gainDb"), step.gainDb);
            if (step.fade > 0.0)
                s.insert(QStringLiteral("fade"), step.fade);
            list.append(s);
        }
        object.insert(QStringLiteral("steps"), list);
    }
    if (follow != CueFollow::None) {
        object.insert(QStringLiteral("follow"), follow == CueFollow::AfterEnd ? QStringLiteral("end")
                                                                               : QStringLiteral("start"));
        if (followDelay > 0.0)
            object.insert(QStringLiteral("followDelay"), followDelay);
    }
    insertOutputs(object, outputs);
    return object;
}

Cue Cue::fromJson(const QJsonObject &object)
{
    Cue cue;
    cue.id = object.value(QStringLiteral("id")).toString();
    cue.number = object.value(QStringLiteral("number")).toString();
    cue.title = object.value(QStringLiteral("title")).toString();
    cue.line = object.value(QStringLiteral("line")).toString();
    cue.note = object.value(QStringLiteral("note")).toString();
    cue.script = object.value(QStringLiteral("script")).toString();
    cue.groupId = object.value(QStringLiteral("group")).toString();
    for (const QJsonValue &value : object.value(QStringLiteral("steps")).toArray()) {
        const QJsonObject s = value.toObject();
        CueStep step;
        step.uid = s.value(QStringLiteral("uid")).toString();
        if (step.uid.isEmpty())
            continue;
        step.action = groupActionFromName(s.value(QStringLiteral("action")).toString());
        step.delay = std::clamp(s.value(QStringLiteral("delay")).toDouble(0.0), 0.0, 3600.0);
        step.gainDb = std::clamp(s.value(QStringLiteral("gainDb")).toDouble(0.0), -60.0, 24.0);
        step.fade = std::clamp(s.value(QStringLiteral("fade")).toDouble(0.0), 0.0, 60.0);
        cue.steps.append(step);
    }
    const QString follow = object.value(QStringLiteral("follow")).toString();
    cue.follow = follow == QLatin1String("end")     ? CueFollow::AfterEnd
                 : follow == QLatin1String("start") ? CueFollow::AfterStart
                                                    : CueFollow::None;
    cue.outputs = readOutputs(object);
    if (cue.follow != CueFollow::None)
        cue.followDelay = std::clamp(object.value(QStringLiteral("followDelay")).toDouble(0.0), 0.0, 3600.0);
    return cue;
}

Library::Location Library::locate(const QString &uid) const
{
    if (uid.isEmpty())
        return {};
    for (const Palette &palette : palettes) {
        for (int slot = 0; slot < palette.size(); ++slot) {
            if (palette.jingles[slot].uid == uid)
                return {palette.id, slot};
        }
    }
    for (int slot = 0; slot < hot.size(); ++slot) {
        if (hot.jingles[slot].uid == uid)
            return {hot.id, slot};
    }
    return {};
}

QString Library::ensureUid(const QString &paletteId, int slot)
{
    Palette *palette = paletteId == hot.id ? &hot : nullptr;
    if (!palette) {
        const int index = indexOfId(paletteId);
        if (index >= 0)
            palette = &palettes[index];
    }
    if (!palette || slot < 0 || slot >= palette->size())
        return {};
    Jingle &jingle = palette->jingles[slot];
    if (jingle.uid.isEmpty())
        jingle.uid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    return jingle.uid;
}

OutputMask Library::usedOutputs() const
{
    OutputMask used = 0;
    auto collect = [&used](const Palette &palette) {
        for (const Jingle &jingle : palette.jingles)
            used |= jingle.outputs;
    };
    for (const Palette &palette : palettes)
        collect(palette);
    collect(hot);
    for (const Group &group : groups)
        used |= group.outputs;
    for (const Cue &cue : cues)
        used |= cue.outputs;
    return used;
}

namespace {
template<typename F>
void forEachJingle(Library &library, F &&function)
{
    for (Palette &palette : library.palettes) {
        for (Jingle &jingle : palette.jingles)
            function(jingle);
    }
    for (Jingle &jingle : library.hot.jingles)
        function(jingle);
}
} // namespace

void Library::pruneCues()
{
    for (Cue &cue : cues) {
        for (int i = cue.steps.size() - 1; i >= 0; --i) {
            if (!locate(cue.steps[i].uid).valid())
                cue.steps.removeAt(i);
        }
        if (!cue.groupId.isEmpty() && indexOfGroup(cue.groupId) < 0)
            cue.groupId.clear();
    }
    forEachJingle(*this, [&](Jingle &jingle) {
        for (Marker &marker : jingle.markers) {
            if (indexOfCue(marker.cueId) < 0)
                marker.cueId.clear();
        }
    });
}

void Library::ensureCueIds()
{
    for (Cue &cue : cues) {
        if (cue.id.isEmpty())
            cue.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
}

int Library::indexOfCue(const QString &id) const
{
    if (id.isEmpty())
        return -1;
    for (int i = 0; i < cues.size(); ++i) {
        if (cues[i].id == id)
            return i;
    }
    return -1;
}

int Library::indexOfGroup(const QString &id) const
{
    for (int i = 0; i < groups.size(); ++i) {
        if (groups[i].id == id)
            return i;
    }
    return -1;
}

const Group *Library::findGroup(const QString &id) const
{
    const int index = indexOfGroup(id);
    return index < 0 ? nullptr : &groups[index];
}

QString Library::uniqueGroupName(const QString &base) const
{
    auto taken = [this](const QString &name) {
        for (const Group &group : groups) {
            if (group.name.compare(name, Qt::CaseInsensitive) == 0)
                return true;
        }
        return false;
    };
    QString name = base.trimmed().isEmpty() ? QStringLiteral("Group") : base.trimmed();
    if (!taken(name))
        return name;
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)").arg(name).arg(n);
        if (!taken(candidate))
            return candidate;
    }
}

Group Library::addGroup(const QString &name)
{
    Group group;
    group.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    group.name = uniqueGroupName(name);
    groups.append(group);
    return group;
}

void Library::removeGroup(const QString &id)
{
    const int index = indexOfGroup(id);
    if (index >= 0)
        groups.removeAt(index);
    forEachJingle(*this, [&](Jingle &jingle) {
        if (jingle.groupId == id)
            jingle.leaveGroup();
        if (jingle.duckGroupId == id)
            jingle.duckGroupId.clear();
    });
}

void Library::pruneGroups()
{
    forEachJingle(*this, [&](Jingle &jingle) {
        if (!jingle.groupId.isEmpty() && indexOfGroup(jingle.groupId) < 0)
            jingle.leaveGroup();
        if (!jingle.duckGroupId.isEmpty() && indexOfGroup(jingle.duckGroupId) < 0)
            jingle.duckGroupId.clear();
    });
}

int Library::memberCount(const QString &groupId) const
{
    int count = 0;
    forEachJingle(const_cast<Library &>(*this), [&](Jingle &jingle) {
        if (jingle.groupId == groupId)
            ++count;
    });
    return count;
}

int Library::indexOfId(const QString &id) const
{
    for (int i = 0; i < palettes.size(); ++i) {
        if (palettes[i].id == id)
            return i;
    }
    return -1;
}

int Library::indexOfName(const QString &name) const
{
    for (int i = 0; i < palettes.size(); ++i) {
        if (palettes[i].name.compare(name, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}

QString Library::uniqueName(const QString &base) const
{
    const QString trimmed = base.trimmed().isEmpty() ? QStringLiteral("Palette") : base.trimmed();
    if (indexOfName(trimmed) < 0)
        return trimmed;
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)").arg(trimmed).arg(n);
        if (indexOfName(candidate) < 0)
            return candidate;
    }
}

QByteArray Library::toJson() const
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("open-jingle-palette"));
    root.insert(QStringLiteral("version"), kFormatVersion);
    QJsonArray list;
    for (const Palette &palette : palettes)
        list.append(palette.toJson());
    root.insert(QStringLiteral("palettes"), list);
    root.insert(QStringLiteral("hot"), hot.toJson());
    if (!groups.isEmpty()) {
        QJsonArray groupList;
        for (const Group &group : groups) {
            QJsonObject object;
            object.insert(QStringLiteral("id"), group.id);
            object.insert(QStringLiteral("name"), group.name);
            insertOutputs(object, group.outputs);
            groupList.append(object);
        }
        root.insert(QStringLiteral("groups"), groupList);
    }
    if (!cues.isEmpty()) {
        QJsonArray cueList;
        for (const Cue &cue : cues)
            cueList.append(cue.toJson());
        root.insert(QStringLiteral("cues"), cueList);
    }
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool Library::fromJson(const QByteArray &data, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (document.isNull() || !document.isObject()) {
        if (error)
            *error = parseError.errorString();
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("version")).toInt() > kFormatVersion) {
        if (error)
            *error = QStringLiteral("This file was written by a newer version of the program.");
        return false;
    }
    palettes.clear();
    hot = hotPalette();
    if (root.contains(QStringLiteral("hot"))) {
        const Palette loaded = Palette::fromJson(root.value(QStringLiteral("hot")).toObject());
        hot.jingles = loaded.jingles;
        hot.rows = loaded.rows;
        hot.columns = loaded.columns;
        hot.setGrid(kHotRows, kHotColumns);
    }
    const QJsonArray list = root.value(QStringLiteral("palettes")).toArray();
    for (const QJsonValue &value : list) {
        Palette palette = Palette::fromJson(value.toObject());
        if (palette.name.isEmpty())
            palette.name = uniqueName(QStringLiteral("Palette"));
        else if (indexOfName(palette.name) >= 0)
            palette.name = uniqueName(palette.name);
        if (indexOfId(palette.id) >= 0)
            palette.id = Palette::create(palette.name).id;
        palettes.append(palette);
    }
    groups.clear();
    for (const QJsonValue &value : root.value(QStringLiteral("groups")).toArray()) {
        const QJsonObject object = value.toObject();
        Group group;
        group.id = object.value(QStringLiteral("id")).toString();
        group.name = object.value(QStringLiteral("name")).toString();
        group.outputs = readOutputs(object);
        if (group.id.isEmpty() || indexOfGroup(group.id) >= 0)
            continue;
        group.name = uniqueGroupName(group.name);
        groups.append(group);
    }
    pruneGroups();
    cues.clear();
    for (const QJsonValue &value : root.value(QStringLiteral("cues")).toArray())
        cues.append(Cue::fromJson(value.toObject()));
    pruneCues();
    return true;
}

bool Library::load(const QString &fileName, QString *error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return fromJson(file.readAll(), error);
}

bool Library::save(const QString &fileName, QString *error) const
{
    QDir().mkpath(QFileInfo(fileName).absolutePath());
    QSaveFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    file.write(toJson());
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace ojp
