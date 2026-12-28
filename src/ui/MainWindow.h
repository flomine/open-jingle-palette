// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "app/MediaPlayer.h"
#include "app/AnalysisQueue.h"
#include "app/Backups.h"
#include "app/EventLog.h"
#include "app/Player.h"
#include "app/Preloader.h"
#include "model/History.h"
#include "model/MidiMap.h"
#include "model/Palette.h"
#include "audio/Spectrum.h"
#include "model/Project.h"
#include "ui/DisplayPanel.h"
#include "ui/JingleButton.h"
#include "ui/OutputMenu.h"
#include "ui/ShowModeButton.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QMainWindow>
#include <QMap>
#include <QSet>
#include <QTimer>
#include <QVector>

class QCheckBox;
class QComboBox;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QShortcut;
class QListWidget;
class QPushButton;
class QSlider;
class QSpinBox;
class QTabWidget;
class QTimeEdit;
class QVBoxLayout;

namespace ojp {

class MidiInput;
class Settings;
class CueScreen;
class OutputsPanel;
class VuMeter;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Settings &settings, QWidget *parent = nullptr);
    ~MainWindow() override;

    Player &player() { return m_player; }

    // On the very first start, asks which parts of the program to show. Does nothing when the
    // question was already answered or when the program already holds palettes.
    void askAboutFeatures();

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    enum class Mode { Normal, Assign, PickAnnounceJingle, PreListen };

    // Construction
    void buildUi();
    QWidget *buildPalettesTab();
    QWidget *buildProjectTab();
    QWidget *buildAnnounceTab();
    QWidget *buildStreamTab();
    QWidget *buildControlBar();
    void buildShortcuts();

    // Library and palettes
    void loadLibrary();
    // Projects: a show in one file. Without one, the default palettes are used.
    void loadDefaultWorkspace();
    // Shows the palettes of m_project: list, current palette, settings, title.
    void showProject();
    bool openProject(const QString &file);
    void openProjectDialog();
    void newProject();
    void saveProjectAs();
    void closeProject();
    void chooseSoundRoot(bool none);
    // Lists the sounds that cannot be found and helps to find them again.
    void relinkMissing();
    // Copies every sound of the project into a Sounds folder next to the project file.
    void collectSounds();
    void updateProjectWidgets();
    // Stops here, with a message, if a sound is playing.
    bool refuseIfAnyOnAir();
    QJsonObject projectSettings() const;
    void applyProjectSettings(const QJsonObject &settings);
    void scheduleSave();
    void saveLibrary();
    void refreshPaletteList();
    void selectPalette(int index);
    void stepPalette(int delta);
    Palette &currentPalette();
    // A button of the current palette, or a hot jingle (see Player::kFirstHotSlot).
    Jingle &jingleAt(int slot);
    JingleButton *buttonAt(int slot);
    int visibleHotSlots() const { return m_hotRows * 6; }
    void applyHotRows();
    void paletteChanged();
    void newPalette();
    void renamePalette();
    void duplicatePalette();
    void deletePalette();
    // Rows of the current palette. Nothing changes while one of its sounds is on air.
    void insertRow(int at);
    void deleteRow(int row);
    void insertColumn(int at);
    void deleteColumn(int column);
    bool gridChangeAllowed();
    void updateGridInfo();
    void importPalettes();
    void exportPalettes();

    // Buttons
    void onButtonPressed(int slot);
    void onButtonReleased(int slot);
    void preListen(int slot);
    // For the windows that edit a sound: plays it in the headphones when there are some, or else
    // on air like a press of the button.
    void auditionToggle(int slot);
    void showButtonMenu(int slot, const QPoint &globalPos);
    void addPlaybackActions(QMenu &menu, int slot, const Jingle &jingle, const Player::SlotInfo &info, bool active);
    void addColorMenu(QMenu &menu, int slot, const Jingle &jingle);
    void addCutHereActions(QMenu &menu, int slot, double here);
    void addGroupMenu(QMenu &menu, int slot, const Jingle &jingle);
    void addOutputMenu(QMenu &menu, int slot, const Jingle &jingle);
    void addPlayModeMenu(QMenu &menu, int slot, const Jingle &jingle);
    void addClipboardActions(QMenu &menu, int slot, const Jingle &jingle, bool active);
    void addGridMenus(QMenu &menu, int slot);
    void assignFile(int slot);
    void assignFiles(int slot, const QStringList &files);
    void editEffects(int slot);
    void editStart(int slot);
    void editEnd(int slot);
    void editOffset(int slot);
    void editWaveform(int slot);
    // After a crash: what to tell the user, and a copy of the files as they were.
    void reportPreviousCrash(const Session::Previous &previous);
    // Undo / redo: every change of the library is a step of the history.
    void recordHistory();
    void undo();
    void redo();
    void restoreState(const QByteArray &state);
    void updateUndoButtons();
    // Keeps a dated copy of the library now and then, and the last few dozen.
    void openBackups();
    void preShowCheck();
    // Loads the sounds of the library into memory, in the background.
    void startPreload();
    // Show mode: every editing action is locked, only playing remains.
    bool editingLocked() const { return m_showMode; }
    bool refuseIfLocked();
    void setShowMode(bool on);
    // Cue list
    QWidget *buildCuesTab();
    void refreshCues();
    void playPauseOtherPlayer();
    void cueGo();
    void cueUndo();
    void cueMove(int step);
    void resumeAtCue();
    // The cue list in large type over the whole screen (F11).
    void showCueScreen(bool on);
    void updateCueScreen();
    void addCue();
    void editCue();
    void deleteCue();
    void moveCue(int step);
    void exportCues();
    void exportCuesCsv();
    void importCuesCsv();
    // Linked sounds
    void setGroup(int slot, const QString &groupId);
    void newGroupFor(int slot);
    void editGroupRole(int slot);
    void editDucking(int slot);
    void editSoundList(int slot);
    QWidget *buildGroupsTab();
    void refreshGroupList();
    QString selectedGroup() const;
    void newGroup();
    void renameGroup();
    void deleteGroup();
    void editGroupOutputs();
    // Outputs
    void applyOutputs();
    OutputChoices outputChoices() const; // the main output and those that are set up
    void updateOutputsPanel();
    void toggleNormalize(int slot);
    // Switches normalisation on for every sound of the current palette, or off
    // if they all have it already.
    void normalizePalette();
    // Asks for the loudness of the sounds that are to be normalised and lack it.
    void requestLoudness();
    void analysisFinished(const QString &path, bool ok);
    // Shows a grid of `rows` x `columns` buttons for the current palette.
    void buildGrid(int rows, int columns);
    void toggleLoop(int slot);
    void editLabel(int slot);
    void setColor(int slot, const QString &color);
    void setPlayMode(int slot, PlayMode mode);
    void toggleNoStop(int slot);
    void clearSlot(int slot);
    // A button was dropped on another one (moved, swapping them, or copied).
    void dropButton(int from, int to, bool copy);
    void wireButton(JingleButton *button);
    // Copy and paste of a button with all its settings.
    void copySlot(int slot);
    void pasteSlot(int slot);
    void pasteSettings(int slot);
    // The button under the mouse pointer, or -1.
    int slotUnderCursor() const;
    void useForAnnounce(int slot);
    bool refuseIfOnAir(int slot);
    void setMode(Mode mode);

    // Time announce and stream
    void loadAnnounceSettings();
    void announceSettingsEdited();
    void updateAnnounceWidgets();
    void toggleStream(bool on);

    // Settings
    void applySettings();
    // Shows or hides the parts of the program that were switched off in the settings.
    void applyFeatures();
    bool featureOn(const QString &id) const;
    bool cuesAvailable() const; // the cue list is shown and holds cues
    QMap<QString, QString> featureNotes() const; // what the hidden parts still hold
    void openSettings();
    void applySidePanelPosition();
    void showAbout();

    // MIDI control
    void setupMidi();
    void openMidiSettings();
    void onMidiMessage(const MidiMessage &message);

    void onTick();

    void updateButtons(bool blink);

    JingleButton::View buttonView(int slot, bool blink, const QColor &modeColor);

    void updateDisplay(bool blink);

    void updateSpectrum(DisplayPanel::View &view);

    void updateStream(DisplayPanel::View &view);
    void showMessage(const QString &text, int timeoutMs = 6000);

    Settings &m_settings;
    QHBoxLayout *m_middle = nullptr; // the buttons and the side panel
    QString m_appliedScheme; // colour scheme currently in use
    Player m_player;
    Project m_project;
    AnalysisQueue m_analysis;
    Preloader m_preloader;
    QStringList m_preloadPaths;
    QSet<QString> m_analysisSkipped; // files that could not be measured (failed or silent)
    QPushButton *m_normalizeButton = nullptr;
    Library &m_library = m_project.library; // the palettes of the open project
    int m_current = -1;
    Mode m_mode = Mode::Normal;
    QTimer m_saveTimer;
    QString m_timeFormat;
    QString m_dateFormat;
    int m_warningSeconds = 3;
    QColor m_warningColor;

    // Widgets
    DisplayPanel *m_display = nullptr;
    QPushButton *m_midiButton = nullptr;
    VuMeter *m_vu = nullptr;
    OutputsPanel *m_outputsPanel = nullptr;
    QPushButton *m_groupOutputs = nullptr;
    Spectrum m_spectrum;                // bars of the display
    std::vector<float> m_spectrumLevels; // analysis of the last tick
    QVector<float> m_bandShown;          // with attack and release
    QVector<float> m_bandPeaks;
    QVector<JingleButton *> m_buttons;
    QGridLayout *m_grid = nullptr;
    int m_gridColumns = 0;
    QVector<JingleButton *> m_hotButtons;
    QWidget *m_hotPanel = nullptr;
    QVBoxLayout *m_buttonsColumn = nullptr;
    int m_hotRows = 1;
    QTabWidget *m_tabs = nullptr;
    QLabel *m_projectName = nullptr;
    QLabel *m_projectFile = nullptr;
    QLabel *m_soundRootLabel = nullptr;
    QPushButton *m_closeProject = nullptr;
    QPushButton *m_noSoundRoot = nullptr;
    QListWidget *m_recentProjects = nullptr;
    QLabel *m_gridInfo = nullptr;
    Jingle m_clipboard; // the copied button; empty when nothing was copied
    QPushButton *m_addRow = nullptr;
    QPushButton *m_removeRow = nullptr;
    QPushButton *m_addColumn = nullptr;
    QPushButton *m_removeColumn = nullptr;
    QListWidget *m_paletteList = nullptr;
    QListWidget *m_groupList = nullptr;
    QListWidget *m_cueList = nullptr;
    QLabel *m_cueCurrent = nullptr;
    QLabel *m_cueNext = nullptr;
    QPushButton *m_goButton = nullptr;
    CueScreen *m_cueScreen = nullptr;    // made when it is first shown
    Qt::WindowStates m_stateBefore;      // of the window, before the full screen
    ShowModeButton *m_showModeButton = nullptr;
    bool m_showMode = false;
    History m_history;
    bool m_restoring = false;
    QElapsedTimer m_historyClock;
    Backups m_backups;
    QPushButton *m_undoButton = nullptr;
    QPushButton *m_redoButton = nullptr;
    QShortcut *m_goShortcut = nullptr;
    QShortcut *m_undoShortcut = nullptr;
    QPushButton *m_undoGoButton = nullptr;
    QPushButton *m_autoMix = nullptr;
    QPushButton *m_autoRepeat = nullptr;
    QPushButton *m_touch = nullptr;
    QPushButton *m_assign = nullptr;
    QPushButton *m_preListen = nullptr;
    QPushButton *m_playerButton = nullptr;
    MediaPlayer m_mediaPlayer;
    QSlider *m_volume = nullptr;
    QLabel *m_volumeLabel = nullptr;

    QPushButton *m_announceArm = nullptr;
    QTimeEdit *m_announceTime = nullptr;
    QLabel *m_announceSignal = nullptr;
    QString m_announceSignalPath;
    QLabel *m_announceJingle = nullptr;
    Jingle m_announceJingleData;
    QPushButton *m_announcePick = nullptr;
    QSpinBox *m_announceDelay = nullptr;
    QCheckBox *m_announceEveryHour = nullptr;
    QCheckBox *m_announceFadeStream = nullptr;

    MidiInput *m_midi = nullptr;
    MidiMap m_midiMap;
    bool m_midiProgramChange = false;
    bool m_midiDialogOpen = false;

    QComboBox *m_streamUrl = nullptr;
    QPushButton *m_streamPlay = nullptr;
    QLabel *m_streamStatus = nullptr;
};

} // namespace ojp
