// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "AboutDialog.h"
#include "app/UpdateChecker.h"
#include "audio/PcmCache.h"
#include "CueScreen.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "JingleButton.h"
#include "MainWindowSupport.h"
#include "OutputsPanel.h"
#include "Settings.h"
#include "Theme.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyCombination>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimeEdit>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>

namespace ojp {

using namespace window_support;

MainWindow::MainWindow(Settings &settings, QWidget *parent)
    : QMainWindow(parent)
    , m_settings(settings)
    , m_backups(Settings::backupFolder())
{
    m_appliedScheme = theme::schemeName(theme::schemeFromName(m_settings.colourScheme()));
    setWindowTitle(tr("Open Jingle Palette"));
    setWindowIcon(QIcon(QStringLiteral(":/resources/openjp.svg")));

    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(400);
    m_player.setLibrary(&m_library);
    connect(&m_saveTimer, &QTimer::timeout, this, &MainWindow::saveLibrary);
    connect(&m_analysis, &AnalysisQueue::finished, this, &MainWindow::analysisFinished);
    connect(&m_player, &Player::cueChanged, this, &MainWindow::refreshCues);
    connect(&m_preloader, &Preloader::fileLoaded, &m_player, &Player::reloadSound);
    connect(&m_preloader, &Preloader::progress, this, [this](int done, int total) {
        showMessage(tr("Loading the sounds into memory… %1 / %2").arg(done).arg(total), 0);
    });
    connect(&m_preloader, &Preloader::finished, this, [this](int loaded, const QStringList &skipped) {
        for (const QString &line : skipped)
            EventLog::log(QStringLiteral("Not kept in memory: ") + line);
        showMessage(skipped.isEmpty() ? tr("%n sound(s) loaded in memory (%1 MB).", nullptr, loaded)
                                            .arg(PcmCache::instance().bytes() / (1024 * 1024))
                                      : tr("%1 sound(s) loaded in memory; %2 could not be (they play from the disk).")
                                            .arg(loaded)
                                            .arg(skipped.size()),
                    10000);
    });
    connect(&m_player, &Player::audioDeviceChanged, this, [this](bool ok, const QString &message) {
        EventLog::log(message);
        showMessage(message, ok ? 8000 : 0);
    });
    connect(&m_player, &Player::soundProblem, this, [this](const QString &message) {
        EventLog::log(message);
        showMessage(message, 10000);
    });
    connect(&m_analysis, &AnalysisQueue::pendingChanged, this, [this](int count) {
        if (count > 0)
            showMessage(tr("Measuring loudness… %n sound(s) left", nullptr, count), 0);
        else
            statusBar()->clearMessage();
    });

    buildUi();
    buildShortcuts();

    applyOutputs();
    QString message;
    if (!m_player.startAudio(m_settings.outputDevice(), &message) && !message.isEmpty())
        showMessage(message, 15000);
    m_player.setAuxLevel(m_settings.auxLevel());
    if (!m_player.startAux(m_settings.auxDevice(), &message))
        showMessage(message, 15000);
    m_player.setMasterVolume(m_settings.masterVolume());
    m_volume->setValue(m_settings.masterVolume());

    m_autoMix->setChecked(m_settings.autoMix());
    m_autoRepeat->setChecked(m_settings.autoRepeat());
    m_touch->setChecked(m_settings.touchPlay() && !m_settings.autoRepeat());

    applySettings();
    EventLog::setFile(Settings::logFile());
    const QString lastProject = m_settings.lastProject();
    const Session::Previous previous = Session::begin(Settings::sessionFile(), lastProject);
    EventLog::log(QStringLiteral("Session started, version %1").arg(QApplication::applicationVersion()));
    if (previous.crashed)
        EventLog::log(QStringLiteral("The previous session (started %1) did not end properly").arg(previous.started));
    loadLibrary();
    Session::update(m_project.fileName);
    EventLog::log(m_project.fileName.isEmpty() ? QStringLiteral("Default palettes loaded")
                                               : QStringLiteral("Project opened: %1").arg(m_project.fileName));
    loadAnnounceSettings();
    setupMidi();
    setShowMode(m_settings.showMode()); // a show stays locked after a restart
    if (previous.crashed) {
        m_player.setCueCursor(m_settings.cueCursor()); // the cue list is where it was
        reportPreviousCrash(previous);
    }
    connect(&m_player, &Player::cueChanged, this, [this] { m_settings.setCueCursor(m_player.cueCursor()); });

    if (m_settings.checkUpdatesAtStartup()) {
        auto *checker = new UpdateChecker(this);
        connect(checker, &UpdateChecker::finished, this,
                [this, checker](UpdateChecker::Result result, const QString &latest, const QUrl &page,
                                const QString &) {
                    checker->deleteLater();
                    if (result != UpdateChecker::Result::NewVersion)
                        return;
                    auto *link = new QLabel(tr("<a href=\"%1\">Version %2 is available</a>")
                                                .arg(page.toString(QUrl::FullyEncoded), latest.toHtmlEscaped()),
                                            this);
                    link->setOpenExternalLinks(true);
                    statusBar()->addPermanentWidget(link);
                });
        checker->check(QStringLiteral(OJP_VERSION));
    }

    connect(&m_player, &Player::tick, this, &MainWindow::onTick);
    connect(&m_player, &Player::announceStateChanged, this, &MainWindow::updateAnnounceWidgets);

    if (!restoreGeometry(m_settings.windowGeometry()))
        resize(1180, 720);
}

MainWindow::~MainWindow()
{
    if (m_saveTimer.isActive())
        saveLibrary();
    Session::end(); // a window that is destroyed was not killed by a crash
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(8, 8, 8, 4);
    root->setSpacing(8);

    // Top: display and level meter.
    auto *top = new QHBoxLayout;
    m_display = new DisplayPanel(central);
    m_display->setObjectName(QStringLiteral("display"));
    m_vu = new VuMeter(central);
    m_vu->setObjectName(QStringLiteral("meter"));
    m_vu->setFixedWidth(56);
    top->addWidget(m_display, 1);
    top->addWidget(m_vu);
    m_display->setFixedHeight(118);
    m_vu->setFixedHeight(118);
    root->addLayout(top);

    // Middle: the hot jingles, the 30 buttons and the side panel.
    auto *middle = new QHBoxLayout;
    m_middle = middle;
    auto *buttonsColumn = new QVBoxLayout;
    buttonsColumn->setSpacing(6);
    m_hotPanel = new QWidget(central);
    m_hotPanel->setObjectName(QStringLiteral("hotPanel"));
    auto *hotColumn = new QVBoxLayout(m_hotPanel);
    hotColumn->setContentsMargins(0, 0, 0, 0);
    hotColumn->setSpacing(6);
    auto *hotLayout = new QGridLayout;
    hotColumn->addLayout(hotLayout, 1);
    hotLayout->setSpacing(4);
    for (int i = 0; i < Player::kHotSlots; ++i) {
        auto *button = new JingleButton(Player::kFirstHotSlot + i, m_hotPanel);
        button->setNumberText(QStringLiteral("H%1").arg(i + 1));
        button->setMinimumHeight(40);
        wireButton(button);
        hotLayout->addWidget(button, i / kHotColumns, i % kHotColumns);
        m_hotButtons.append(button);
    }
    m_hotPanel->setToolTip(tr("Hot jingles: available whatever the palette"));
    auto *separator = new QFrame(m_hotPanel);
    separator->setFrameShape(QFrame::HLine);
    separator->setObjectName(QStringLiteral("hotseparator"));
    hotColumn->addWidget(separator);
    buttonsColumn->addWidget(m_hotPanel, 1);
    m_buttonsColumn = buttonsColumn;
    m_grid = new QGridLayout;
    m_grid->setSpacing(4);
    buildGrid(Palette::kDefaultRows, Palette::kDefaultColumns);
    buttonsColumn->addLayout(m_grid, 5);
    middle->addLayout(buttonsColumn, 1);

    m_tabs = new QTabWidget(central);
    m_tabs->setObjectName(QStringLiteral("sidePanel"));
    m_tabs->setFixedWidth(290);
    m_tabs->addTab(buildPalettesTab(), tr("Palettes"));
    m_tabs->addTab(buildAnnounceTab(), tr("Time"));
    m_tabs->addTab(buildStreamTab(), tr("Stream"));
    m_tabs->addTab(buildProjectTab(), tr("Project"));
    m_tabs->addTab(buildGroupsTab(), tr("Groups"));
    m_tabs->addTab(buildCuesTab(), tr("Cues"));
    m_outputsPanel = new OutputsPanel;
    connect(m_outputsPanel, &OutputsPanel::volumeChanged, this, [this](int output, int percent) {
        if (output == Engine::kMainOutput) {
            m_volume->setValue(percent); // the slider of the control bar does the rest
            return;
        }
        m_player.setOutputVolume(output, percent);
        m_settings.setOutputVolume(output, percent);
    });
    m_tabs->addTab(m_outputsPanel, tr("Outputs"));
    m_tabs->setCurrentIndex(std::clamp(m_settings.sideTab(), 0, m_tabs->count() - 1));
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) { m_settings.setSideTab(index); });
    middle->addWidget(m_tabs);
    applySidePanelPosition();
    root->addLayout(middle, 1);

    root->addWidget(buildControlBar());
    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(true);
}

QWidget *MainWindow::buildPalettesTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    m_paletteList = new QListWidget(page);
    m_paletteList->setFocusPolicy(Qt::NoFocus);
    connect(m_paletteList, &QListWidget::currentRowChanged, this, &MainWindow::selectPalette);
    connect(m_paletteList, &QListWidget::itemDoubleClicked, this, [this] { renamePalette(); });
    layout->addWidget(m_paletteList, 1);

    auto *navigation = new QHBoxLayout;
    auto *up = new QPushButton(QStringLiteral("▲"), page);
    auto *down = new QPushButton(QStringLiteral("▼"), page);
    up->setToolTip(tr("Previous palette (Page Up)"));
    down->setToolTip(tr("Next palette (Page Down)"));
    for (QPushButton *b : {up, down}) {
        b->setMinimumHeight(40);
        b->setFocusPolicy(Qt::NoFocus);
        navigation->addWidget(b);
    }
    connect(up, &QPushButton::clicked, this, [this] { stepPalette(-1); });
    connect(down, &QPushButton::clicked, this, [this] { stepPalette(1); });
    layout->addLayout(navigation);

    auto *actions = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, void (MainWindow::*slot)()) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, slot);
        actions->addWidget(button, row, column);
    };
    add(tr("New"), tr("Create an empty palette (E)"), 0, 0, &MainWindow::newPalette);
    add(tr("Rename"), tr("Rename the current palette"), 0, 1, &MainWindow::renamePalette);
    add(tr("Duplicate"), tr("Copy the current palette"), 1, 0, &MainWindow::duplicatePalette);
    add(tr("Delete"), tr("Delete the current palette"), 1, 1, &MainWindow::deletePalette);
    add(tr("Import…"), tr("Import palettes from Jingle Palette (palette.ini) or from a backup"), 2, 0,
        &MainWindow::importPalettes);
    add(tr("Export…"), tr("Save all palettes to a backup file"), 2, 1, &MainWindow::exportPalettes);
    layout->addLayout(actions);

    auto *history = new QHBoxLayout;
    m_undoButton = new QPushButton(tr("↶ Undo"), page);
    m_undoButton->setToolTip(tr("Undo the last change (Ctrl+Z)"));
    m_redoButton = new QPushButton(tr("↷ Redo"), page);
    m_redoButton->setToolTip(tr("Redo the change that was undone (Ctrl+Shift+Z)"));
    auto *backups = new QPushButton(tr("Backups…"), page);
    backups->setToolTip(tr("Open the folder of automatic backups; a backup can be brought back with Import"));
    backups->setFocusPolicy(Qt::NoFocus);
    for (QPushButton *b : {m_undoButton, m_redoButton}) {
        b->setFocusPolicy(Qt::NoFocus);
        history->addWidget(b);
    }
    connect(m_undoButton, &QPushButton::clicked, this, &MainWindow::undo);
    connect(m_redoButton, &QPushButton::clicked, this, &MainWindow::redo);
    connect(backups, &QPushButton::clicked, this, &MainWindow::openBackups);
    layout->addLayout(history);
    // On its own line: the three names do not fit side by side in every language.
    layout->addWidget(backups);
    updateUndoButtons();

    m_normalizeButton = new QPushButton(tr("Normalise the palette"), page);
    m_normalizeButton->setToolTip(
        tr("Bring every sound of the palette to the same loudness (EBU R128). Click again to switch it off."));
    m_normalizeButton->setFocusPolicy(Qt::NoFocus);
    connect(m_normalizeButton, &QPushButton::clicked, this, &MainWindow::normalizePalette);
    layout->addWidget(m_normalizeButton);

    auto *grid = new QGroupBox(tr("Grid"), page);
    auto *gridLayout = new QGridLayout(grid);
    m_gridInfo = new QLabel(grid);
    gridLayout->addWidget(m_gridInfo, 0, 0, 1, 2);
    m_addRow = new QPushButton(tr("+ row"), grid);
    m_addRow->setToolTip(tr("Add a row at the bottom of the palette"));
    m_removeRow = new QPushButton(tr("− row"), grid);
    m_removeRow->setToolTip(tr("Delete the last row of the palette (it must be empty)"));
    m_addColumn = new QPushButton(tr("+ column"), grid);
    m_addColumn->setToolTip(tr("Add a column on the right of the palette"));
    m_removeColumn = new QPushButton(tr("− column"), grid);
    m_removeColumn->setToolTip(tr("Delete the last column of the palette (it must be empty)"));
    int index = 0;
    for (QPushButton *b : {m_addRow, m_removeRow, m_addColumn, m_removeColumn}) {
        b->setFocusPolicy(Qt::NoFocus);
        gridLayout->addWidget(b, 1 + index / 2, index % 2);
        ++index;
    }
    connect(m_addRow, &QPushButton::clicked, this, [this] { insertRow(currentPalette().rows); });
    connect(m_removeRow, &QPushButton::clicked, this, [this] { deleteRow(currentPalette().rows - 1); });
    connect(m_addColumn, &QPushButton::clicked, this, [this] { insertColumn(currentPalette().columns); });
    connect(m_removeColumn, &QPushButton::clicked, this, [this] { deleteColumn(currentPalette().columns - 1); });
    layout->addWidget(grid);
    return page;
}

QWidget *MainWindow::buildControlBar()
{
    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("controlBar"));
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    m_autoMix = makeToggle(tr("Auto mix"), QStringLiteral("automix"),
                           tr("Fade out the playing jingles when another one starts (M)"), bar);
    m_autoRepeat = makeToggle(tr("Auto repeat"), QStringLiteral("autorepeat"),
                              tr("Pressing a playing button restarts it instead of stopping it (R)"), bar);
    m_touch = makeToggle(tr("Touch play"), QStringLiteral("touch"),
                         tr("Jingles play only while the button is held down (H)"), bar);
    m_assign = makeToggle(tr("Assign"), QStringLiteral("assign"),
                          tr("Click a button to choose its audio file (A)"), bar);
    m_preListen = makeToggle(tr("Pre-listen"), QStringLiteral("prelisten"),
                             tr("The buttons play in the headphones only, not on air (P)"), bar);
    connect(m_preListen, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            setMode(Mode::PreListen);
        else if (m_mode == Mode::PreListen)
            setMode(Mode::Normal);
    });
    connect(m_autoMix, &QPushButton::toggled, this, [this](bool on) {
        m_player.setAutoMix(on);
        m_settings.setAutoMix(on);
    });
    connect(m_autoRepeat, &QPushButton::toggled, this, [this](bool on) {
        m_player.setAutoRepeat(on);
        m_settings.setAutoRepeat(on);
        if (on)
            m_touch->setChecked(false);
    });
    connect(m_touch, &QPushButton::toggled, this, [this](bool on) {
        m_player.setTouchPlay(on);
        m_settings.setTouchPlay(on);
        if (on)
            m_autoRepeat->setChecked(false);
    });
    connect(m_assign, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            setMode(Mode::Assign);
        else if (m_mode == Mode::Assign)
            setMode(Mode::Normal);
    });
    for (QPushButton *b : {m_autoMix, m_autoRepeat, m_touch, m_assign, m_preListen})
        layout->addWidget(b);

    m_playerButton = new QPushButton(tr("Music ⏯"), bar);
    m_playerButton->setObjectName(QStringLiteral("otherPlayer"));
    m_playerButton->setFocusPolicy(Qt::NoFocus);
    m_playerButton->setToolTip(tr("Pause or resume the music of another program (Spotify, VLC, a web browser…)"));
    connect(m_playerButton, &QPushButton::clicked, this, &MainWindow::playPauseOtherPlayer);
    layout->addWidget(m_playerButton);

    layout->addSpacing(8);
    layout->addWidget(new QLabel(tr("Volume"), bar));
    m_volume = new QSlider(Qt::Horizontal, bar);
    m_volume->setObjectName(QStringLiteral("volume"));
    m_volume->setRange(0, 100);
    m_volume->setFocusPolicy(Qt::NoFocus);
    m_volume->setMinimumWidth(80);
    m_volumeLabel = new QLabel(bar);
    m_volumeLabel->setMinimumWidth(40);
    connect(m_volume, &QSlider::valueChanged, this, [this](int value) {
        m_player.setMasterVolume(value);
        m_settings.setMasterVolume(value);
        m_volumeLabel->setText(QStringLiteral("%1 %").arg(value));
        m_outputsPanel->setVolume(Engine::kMainOutput, value);
    });
    layout->addWidget(m_volume, 1);
    layout->addWidget(m_volumeLabel);
    layout->addSpacing(8);

    auto *stop = new QPushButton(tr("Stop all"), bar);
    stop->setObjectName(QStringLiteral("stopall"));
    stop->setToolTip(tr("Stop every jingle at once (Esc)"));
    stop->setFocusPolicy(Qt::NoFocus);
    stop->setMinimumHeight(38);
    connect(stop, &QPushButton::clicked, this, [this] {
        m_player.stopAll();
        setMode(Mode::Normal);
    });
#ifdef OJP_HAVE_MIDI
    auto *midi = new QPushButton(tr("MIDI"), bar);
    m_midiButton = midi;
    midi->setObjectName(QStringLiteral("midi"));
    midi->setFocusPolicy(Qt::NoFocus);
    midi->setToolTip(tr("Control the jingles from a MIDI keyboard, pad or console"));
    connect(midi, &QPushButton::clicked, this, &MainWindow::openMidiSettings);
#endif
    auto *settings = new QPushButton(tr("Settings"), bar);
    settings->setObjectName(QStringLiteral("settings"));
    settings->setFocusPolicy(Qt::NoFocus);
    connect(settings, &QPushButton::clicked, this, &MainWindow::openSettings);
    auto *about = new QPushButton(tr("About"), bar);
    about->setObjectName(QStringLiteral("about"));
    about->setFocusPolicy(Qt::NoFocus);
    connect(about, &QPushButton::clicked, this, &MainWindow::showAbout);
    m_showModeButton = new ShowModeButton(m_settings, bar);
    connect(m_showModeButton, &ShowModeButton::lockRequested, this, [this] { setShowMode(true); });
    connect(m_showModeButton, &ShowModeButton::unlockRequested, this, [this] { setShowMode(false); });
    connect(m_showModeButton, &ShowModeButton::message, this, &MainWindow::showMessage);
    layout->addWidget(m_showModeButton);
    layout->addWidget(stop);
#ifdef OJP_HAVE_MIDI
    layout->addWidget(midi);
#endif
    layout->addWidget(settings);
    layout->addWidget(about);
    return bar;
}

void MainWindow::buildShortcuts()
{
    auto shortcut = [this](QKeyCombination key, auto &&function) {
        auto *s = new QShortcut(QKeySequence(key), this);
        s->setContext(Qt::WindowShortcut);
        connect(s, &QShortcut::activated, this, function);
    };
    shortcut(Qt::CTRL | Qt::Key_C, [this] { copySlot(slotUnderCursor()); });
    shortcut(Qt::CTRL | Qt::Key_V, [this] { pasteSlot(slotUnderCursor()); });
    shortcut(Qt::CTRL | Qt::Key_Z, [this] { undo(); });
    shortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_Z, [this] { redo(); });
    shortcut(Qt::CTRL | Qt::Key_Y, [this] { redo(); });
    shortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_V, [this] { pasteSettings(slotUnderCursor()); });
    shortcut(Qt::Key_Escape, [this] {
        m_player.stopAll();
        setMode(Mode::Normal);
    });
    m_goShortcut = new QShortcut(QKeySequence(m_settings.cueGoKey()), this);
    m_goShortcut->setContext(Qt::WindowShortcut);
    m_goShortcut->setEnabled(cuesAvailable());
    connect(m_goShortcut, &QShortcut::activated, this, &MainWindow::cueGo);
    m_undoShortcut = new QShortcut(QKeySequence(m_settings.cueUndoKey()), this);
    m_undoShortcut->setContext(Qt::WindowShortcut);
    m_undoShortcut->setEnabled(cuesAvailable());
    connect(m_undoShortcut, &QShortcut::activated, this, &MainWindow::cueUndo);
    shortcut(Qt::Key_F11, [this] { showCueScreen(!(m_cueScreen && m_cueScreen->isVisible())); });
    shortcut(Qt::Key_M, [this] { m_autoMix->toggle(); });
    shortcut(Qt::Key_R, [this] { m_autoRepeat->toggle(); });
    shortcut(Qt::Key_H, [this] { m_touch->toggle(); });
    shortcut(Qt::Key_A, [this] { m_assign->toggle(); });
    shortcut(Qt::Key_P, [this] {
        if (featureOn(feature::kOutputs))
            m_preListen->toggle();
    });
    shortcut(Qt::Key_E, [this] { newPalette(); });
    shortcut(Qt::Key_N, [this] {
        if (!featureOn(feature::kTime))
            return;
        m_tabs->setCurrentIndex(1);
        m_announceArm->toggle();
    });
    shortcut(Qt::Key_C, [this] {
        if (!featureOn(feature::kTime))
            return;
        m_tabs->setCurrentIndex(1);
        m_announcePick->toggle();
    });
    shortcut(Qt::Key_L, [this] {
        if (!featureOn(feature::kStream))
            return;
        m_tabs->setCurrentIndex(2);
        m_streamUrl->setFocus();
    });
    shortcut(Qt::Key_PageUp, [this] { stepPalette(-1); });
    shortcut(Qt::Key_PageDown, [this] { stepPalette(1); });
}

void MainWindow::showAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::showMessage(const QString &text, int timeoutMs)
{
    statusBar()->showMessage(text, timeoutMs);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_player.isAnythingOnAir()
        && QMessageBox::question(this, windowTitle(), tr("Sound is on air. Quit anyway?")) != QMessageBox::Yes) {
        event->ignore();
        return;
    }
    showCueScreen(false); // the window is saved as it was before
    saveLibrary();
    m_settings.setWindowGeometry(saveGeometry());
    EventLog::log(QStringLiteral("Session ended normally"));
    Session::end();
    event->accept();
}

} // namespace ojp
