// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "JingleButton.h"
#include "app/OutputSetup.h"

#include <QColor>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace ojp {

// Typed access to the user preferences.
class Settings {
public:
    Settings();

    // The first time a data folder (see DataFolder.h) is used, it receives the
    // settings and the default palettes of this computer, which are left as they are.
    static void fillDataFolder();

    // Where the palettes are stored.
    static QString libraryFile();
    // The event log and the marker of a running session.
    static QString logFile();
    static QString sessionFile();
    // Where the automatic backups of the library are kept.
    static QString backupFolder();
    // Built-in time signal, extracted to disk so that the decoder can read it.
    static QString builtinTimeSignal();

    QString outputDevice() const;
    void setOutputDevice(const QString &name);
    QString auxDevice() const; // empty: no auxiliary output
    void setAuxDevice(const QString &name);
    double auxLevel() const;
    void setAuxLevel(double db);
    // Every output; the first one holds the device and the volume of the main output.
    OutputSetups outputs() const;
    void setOutputs(const OutputSetups &outputs);
    void setOutputVolume(int output, int percent);
    QString backupDevice() const; // used when the main device is missing; empty: the default one
    void setBackupDevice(const QString &name);
    int masterVolume() const;
    void setMasterVolume(int percent);
    int fadeMilliseconds() const;
    double normalizeTarget() const; // LUFS
    void setNormalizeTarget(double lufs);
    void setFadeMilliseconds(int ms);

    int remainingWarning() const;
    void setRemainingWarning(int seconds);
    QColor warningColor() const;
    void setWarningColor(const QColor &color);
    QString timeFormat() const;
    void setTimeFormat(const QString &format);
    QString dateFormat() const;
    void setDateFormat(const QString &format);
    // The parts of the program that are shown (see Features.h); all of them by default.
    bool featureEnabled(const QString &id) const;
    void setFeatureEnabled(const QString &id, bool on);
    bool featuresAsked() const; // the question of the first start was answered
    void setFeaturesAsked(bool asked);
    bool showSpectrum() const; // bars of the sound spectrum in the display
    void setShowSpectrum(bool on);
    bool alwaysOnTop() const;
    void setAlwaysOnTop(bool on);
    JingleButton::Appearance buttonAppearance() const;
    void setButtonAppearance(const JingleButton::Appearance &appearance);
    int hotRows() const;
    void setHotRows(int rows);
    QString midiPort() const;
    void setMidiPort(const QString &port);
    QString midiBindings() const;
    void setMidiBindings(const QString &json);
    bool midiProgramChange() const;
    void setMidiProgramChange(bool on);
    bool checkUpdatesAtStartup() const;
    void setCheckUpdatesAtStartup(bool on);
    QString lastProject() const; // project opened at start-up; empty: the default palettes
    void setLastProject(const QString &file);
    QStringList recentProjects() const;
    void addRecentProject(const QString &file);
    void removeRecentProject(const QString &file);
    QString language() const; // empty: follow the system
    void setLanguage(const QString &code);
    QString colourScheme() const; // "dark" (default) or "light"
    bool detailedLog() const;     // write every press of a button in the log
    void setDetailedLog(bool on);
    static QString logFolder();
    bool sidePanelLeft() const;   // the panel of tabs is on the left instead of the right
    void setSidePanelLeft(bool left);
    void setColourScheme(const QString &name);

    QString currentPalette() const;
    void setCurrentPalette(const QString &id);
    bool autoMix() const;
    void setAutoMix(bool on);
    bool autoRepeat() const;
    void setAutoRepeat(bool on);
    bool touchPlay() const;
    void setTouchPlay(bool on);

    int announceMinute() const;
    int announceSecond() const;
    int announceDelay() const;
    QString announceSignal() const; // empty: built-in signal
    QString announceJingle() const;
    double announceJingleGain() const;
    bool announceEveryHour() const;
    bool announceFadeStream() const;
    void setAnnounce(int minute, int second, int delay, const QString &signal, const QString &jingle,
                     double jingleGainDb, bool everyHour, bool fadeStream);

    QStringList streamHistory() const;
    void addStreamUrl(const QString &url);

    QByteArray windowGeometry() const;
    void setWindowGeometry(const QByteArray &geometry);
    // Cue list: the key of GO, and how long "fade all" takes.
    QString cueGoKey() const;
    QString cueUndoKey() const; // "Backspace" by default
    void setCueUndoKey(const QString &key);
    void setCueGoKey(const QString &key);
    double fadeAllSeconds() const;
    void setFadeAllSeconds(double seconds);
    // Show mode survives a restart; the optional code that unlocks it is kept as a hash.
    bool showMode() const;
    void setShowMode(bool on);
    QString showCodeHash() const;
    void setShowCode(const QString &code); // empty: no code, a long press unlocks
    static QString hashCode(const QString &code);
    int cueCursor() const;
    void setCueCursor(int index);
    // Load every sound of the project into memory.
    bool preload() const;
    void setPreload(bool on);
    int preloadMegabytes() const;
    void setPreloadMegabytes(int mb);
    int sideTab() const;
    void setSideTab(int index);
    QString lastFolder() const;
    void setLastFolder(const QString &folder);

private:
    QString path(const QString &key) const;
    void setPath(const QString &key, const QString &path);
    void setRecentProjects(QStringList files);

    mutable QSettings m_settings;
};

} // namespace ojp
