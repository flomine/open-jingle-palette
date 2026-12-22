// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"
#include "app/ShowCheck.h"
#include <QProgressDialog>

#include "AboutDialog.h"
#include "DisplayPanel.h"
#include "DuckingDialog.h"
#include "EffectsDialog.h"
#include "Features.h"
#include "FeaturesDialog.h"
#include "JingleButton.h"
#include "Settings.h"
#include "CueDialog.h"
#include "CueExport.h"
#include "GroupRoleDialog.h"
#include "SettingsDialog.h"
#include "WaveformDialog.h"
#include "audio/Decoder.h"
#include "audio/PcmCache.h"
#include "Theme.h"
#include "VuMeter.h"
#include "app/Log.h"
#include "app/UpdateChecker.h"
#include "model/CueCsv.h"
#include "model/LegacyImport.h"

#ifdef OJP_HAVE_MIDI
#include "MidiDialog.h"
#include "model/Collect.h"
#include "RelinkDialog.h"
#include "app/MidiInput.h"
#endif

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QStorageInfo>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>

namespace ojp {

namespace {

constexpr int kHotColumns = Library::kHotColumns;

// "19, 22 and 25" for buttons given by slot (numbers shown start at 1).
QString buttonNumbers(const QVector<int> &buttons)
{
    QStringList numbers;
    for (int slot : buttons)
        numbers << QString::number(slot + 1);
    return QLocale().createSeparatedList(numbers);
}

QString audioFileFilter()
{
    return QCoreApplication::translate("ojp::MainWindow", "Audio files")
           + QStringLiteral(" (*.wav *.mp3 *.mp2 *.mp1 *.mpa *.ogg *.oga *.opus *.flac *.m4a *.aac *.wma "
                            "*.aif *.aiff *.mod *.xm *.s3m *.it);;")
           + QCoreApplication::translate("ojp::MainWindow", "All files") + QStringLiteral(" (*)");
}

QPushButton *makeToggle(const QString &text, const QString &objectName, const QString &toolTip, QWidget *parent)
{
    auto *button = new QPushButton(text, parent);
    button->setCheckable(true);
    button->setObjectName(objectName);
    button->setToolTip(toolTip);
    button->setFocusPolicy(Qt::NoFocus);
    button->setMinimumHeight(38);
    return button;
}

} // namespace

MainWindow::MainWindow(Settings &settings, QWidget *parent)
    : QMainWindow(parent)
    , m_settings(settings)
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

// ---------------------------------------------------------------------------
// Construction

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
    for (QPushButton *b : {m_undoButton, m_redoButton, backups}) {
        b->setFocusPolicy(Qt::NoFocus);
        history->addWidget(b);
    }
    connect(m_undoButton, &QPushButton::clicked, this, &MainWindow::undo);
    connect(m_redoButton, &QPushButton::clicked, this, &MainWindow::redo);
    connect(backups, &QPushButton::clicked, this, &MainWindow::openBackups);
    layout->addLayout(history);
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

QWidget *MainWindow::buildProjectTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_projectName = new QLabel(page);
    QFont bold = m_projectName->font();
    bold.setBold(true);
    m_projectName->setFont(bold);
    m_projectName->setWordWrap(true);
    layout->addWidget(m_projectName);
    m_projectFile = new QLabel(page);
    m_projectFile->setWordWrap(true);
    m_projectFile->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_projectFile);

    auto *actions = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, void (MainWindow::*slot)()) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, slot);
        actions->addWidget(button, row, column);
        return button;
    };
    add(tr("New…"), tr("Create an empty project"), 0, 0, &MainWindow::newProject);
    add(tr("Open…"), tr("Open a project file"), 0, 1, &MainWindow::openProjectDialog);
    add(tr("Save as…"),
        tr("Save the palettes shown as a project file; later changes are saved in that file"), 1, 0,
        &MainWindow::saveProjectAs);
    m_closeProject = add(tr("Close"), tr("Go back to the default palettes"), 1, 1, &MainWindow::closeProject);
    layout->addLayout(actions);

    auto *root = new QGroupBox(tr("Sound folder"), page);
    auto *rootLayout = new QVBoxLayout(root);
    m_soundRootLabel = new QLabel(root);
    m_soundRootLabel->setWordWrap(true);
    m_soundRootLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_soundRootLabel->setToolTip(tr("Sounds inside this folder are saved with a path relative to it, "
                                    "so the project can move with its sounds."));
    rootLayout->addWidget(m_soundRootLabel);
    auto *rootButtons = new QHBoxLayout;
    auto *choose = new QPushButton(tr("Choose…"), root);
    choose->setFocusPolicy(Qt::NoFocus);
    connect(choose, &QPushButton::clicked, this, [this] { chooseSoundRoot(false); });
    m_noSoundRoot = new QPushButton(tr("None"), root);
    m_noSoundRoot->setFocusPolicy(Qt::NoFocus);
    connect(m_noSoundRoot, &QPushButton::clicked, this, [this] { chooseSoundRoot(true); });
    rootButtons->addWidget(choose);
    rootButtons->addWidget(m_noSoundRoot);
    rootLayout->addLayout(rootButtons);
    layout->addWidget(root);

    auto *missing = new QPushButton(tr("Missing sounds…"), page);
    missing->setToolTip(tr("List the sounds that cannot be found and find them again"));
    missing->setFocusPolicy(Qt::NoFocus);
    connect(missing, &QPushButton::clicked, this, &MainWindow::relinkMissing);
    layout->addWidget(missing);
    auto *collect = new QPushButton(tr("Collect sounds…"), page);
    collect->setToolTip(tr("Copy every sound of the project into a Sounds folder next to the project file"));
    collect->setFocusPolicy(Qt::NoFocus);
    connect(collect, &QPushButton::clicked, this, &MainWindow::collectSounds);
    layout->addWidget(collect);
    auto *check = new QPushButton(tr("Pre-show check…"), page);
    check->setToolTip(tr("Check that every sound exists and plays, and that the audio output answers"));
    check->setFocusPolicy(Qt::NoFocus);
    connect(check, &QPushButton::clicked, this, &MainWindow::preShowCheck);
    layout->addWidget(check);

    layout->addWidget(new QLabel(tr("Recent projects"), page));
    m_recentProjects = new QListWidget(page);
    m_recentProjects->setFocusPolicy(Qt::NoFocus);
    m_recentProjects->setToolTip(tr("Double-click to open"));
    connect(m_recentProjects, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        openProject(item->data(Qt::UserRole).toString());
    });
    layout->addWidget(m_recentProjects, 1);
    return page;
}

QWidget *MainWindow::buildAnnounceTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_announceArm = makeToggle(tr("Time announce"), QStringLiteral("announce"),
                               tr("Play the time signal at the chosen time (N)"), page);
    m_announceArm->setMinimumHeight(48);
    connect(m_announceArm, &QPushButton::toggled, this, [this](bool on) { m_player.setAnnounceArmed(on); });
    layout->addWidget(m_announceArm);

    auto *timeRow = new QHBoxLayout;
    timeRow->addWidget(new QLabel(tr("Signal at minute:second"), page));
    m_announceTime = new QTimeEdit(page);
    m_announceTime->setDisplayFormat(QStringLiteral("mm:ss"));
    connect(m_announceTime, &QTimeEdit::timeChanged, this, &MainWindow::announceSettingsEdited);
    timeRow->addWidget(m_announceTime);
    layout->addLayout(timeRow);

    layout->addWidget(new QLabel(tr("Time signal:"), page));
    m_announceSignal = new QLabel(page);
    m_announceSignal->setWordWrap(true);
    layout->addWidget(m_announceSignal);
    auto *signalRow = new QHBoxLayout;
    auto *chooseSignal = new QPushButton(tr("Choose…"), page);
    auto *builtinSignal = new QPushButton(tr("Built-in"), page);
    builtinSignal->setToolTip(tr("Six pips, the last one on the hour"));
    connect(chooseSignal, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, tr("Time signal"), m_settings.lastFolder(),
                                                          audioFileFilter());
        if (file.isEmpty())
            return;
        m_settings.setLastFolder(QFileInfo(file).absolutePath());
        m_announceSignalPath = file;
        announceSettingsEdited();
    });
    connect(builtinSignal, &QPushButton::clicked, this, [this] {
        m_announceSignalPath.clear();
        announceSettingsEdited();
    });
    signalRow->addWidget(chooseSignal);
    signalRow->addWidget(builtinSignal);
    layout->addLayout(signalRow);

    layout->addWidget(new QLabel(tr("Jingle after the signal:"), page));
    m_announceJingle = new QLabel(page);
    m_announceJingle->setWordWrap(true);
    layout->addWidget(m_announceJingle);
    auto *jingleRow = new QHBoxLayout;
    m_announcePick = new QPushButton(tr("Pick a button"), page);
    m_announcePick->setCheckable(true);
    m_announcePick->setToolTip(tr("Then click the button of the jingle to play after the signal (C)"));
    connect(m_announcePick, &QPushButton::toggled, this,
            [this](bool on) { setMode(on ? Mode::PickAnnounceJingle : Mode::Normal); });
    auto *clearJingle = new QPushButton(tr("None"), page);
    connect(clearJingle, &QPushButton::clicked, this, [this] {
        m_announceJingleData = Jingle();
        announceSettingsEdited();
    });
    jingleRow->addWidget(m_announcePick);
    jingleRow->addWidget(clearJingle);
    layout->addLayout(jingleRow);

    auto *delayRow = new QHBoxLayout;
    delayRow->addWidget(new QLabel(tr("Jingle delay:"), page));
    m_announceDelay = new QSpinBox(page);
    m_announceDelay->setRange(0, 59);
    m_announceDelay->setSuffix(tr(" s"));
    connect(m_announceDelay, &QSpinBox::valueChanged, this, &MainWindow::announceSettingsEdited);
    delayRow->addWidget(m_announceDelay);
    layout->addLayout(delayRow);

    m_announceEveryHour = new QCheckBox(tr("Repeat every hour"), page);
    m_announceFadeStream = new QCheckBox(tr("Fade out the stream"), page);
    connect(m_announceEveryHour, &QCheckBox::toggled, this, &MainWindow::announceSettingsEdited);
    connect(m_announceFadeStream, &QCheckBox::toggled, this, &MainWindow::announceSettingsEdited);
    layout->addWidget(m_announceEveryHour);
    layout->addWidget(m_announceFadeStream);
    layout->addStretch(1);
    return page;
}

QWidget *MainWindow::buildStreamTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel(tr("Address of an Internet radio or audio stream:"), page));
    m_streamUrl = new QComboBox(page);
    m_streamUrl->setEditable(true);
    m_streamUrl->setInsertPolicy(QComboBox::NoInsert);
    m_streamUrl->addItems(m_settings.streamHistory());
    m_streamUrl->lineEdit()->setPlaceholderText(QStringLiteral("http://…"));
    layout->addWidget(m_streamUrl);

    m_streamPlay = makeToggle(tr("Play the stream"), QStringLiteral("stream"), QString(), page);
    m_streamPlay->setMinimumHeight(48);
    connect(m_streamPlay, &QPushButton::toggled, this, &MainWindow::toggleStream);
    layout->addWidget(m_streamPlay);

    m_streamStatus = new QLabel(tr("Not connected"), page);
    m_streamStatus->setWordWrap(true);
    layout->addWidget(m_streamStatus);
    layout->addStretch(1);
    return page;
}

QWidget *MainWindow::buildControlBar()
{
    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("controlBar"));
    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(0, 0, 0, 0);

    m_autoMix = makeToggle(tr("Auto mix"), QStringLiteral("automix"),
                           tr("Fade out the playing jingles when another one starts (M)"), bar);
    m_autoRepeat = makeToggle(tr("Auto repeat"), QStringLiteral("autorepeat"),
                              tr("Pressing a playing button restarts it instead of stopping it (R)"), bar);
    m_touch = makeToggle(tr("Touch play"), QStringLiteral("touch"),
                         tr("Jingles play only while the button is held down (H)"), bar);
    m_assign = makeToggle(tr("Assign"), QStringLiteral("assign"),
                          tr("Click a button to choose its audio file (A)"), bar);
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
    for (QPushButton *b : {m_autoMix, m_autoRepeat, m_touch, m_assign})
        layout->addWidget(b);

    layout->addSpacing(16);
    layout->addWidget(new QLabel(tr("Volume"), bar));
    m_volume = new QSlider(Qt::Horizontal, bar);
    m_volume->setObjectName(QStringLiteral("volume"));
    m_volume->setRange(0, 100);
    m_volume->setFocusPolicy(Qt::NoFocus);
    m_volume->setMinimumWidth(120);
    m_volumeLabel = new QLabel(bar);
    m_volumeLabel->setMinimumWidth(40);
    connect(m_volume, &QSlider::valueChanged, this, [this](int value) {
        m_player.setMasterVolume(value);
        m_settings.setMasterVolume(value);
        m_volumeLabel->setText(QStringLiteral("%1 %").arg(value));
    });
    layout->addWidget(m_volume, 1);
    layout->addWidget(m_volumeLabel);
    layout->addSpacing(16);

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
    m_showModeButton = new QPushButton(tr("Show mode"), bar);
    m_showModeButton->setObjectName(QStringLiteral("showmode"));
    m_showModeButton->setFocusPolicy(Qt::NoFocus);
    m_showModeButton->setMinimumHeight(38);
    m_showModeButton->setToolTip(tr("Lock every editing action: only playing remains possible"));
    m_unlockTimer.setSingleShot(true);
    connect(&m_unlockTimer, &QTimer::timeout, this, [this] { setShowMode(false); });
    connect(m_showModeButton, &QPushButton::pressed, this, &MainWindow::showModeButtonPressed);
    connect(m_showModeButton, &QPushButton::released, this, &MainWindow::showModeButtonReleased);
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
    shortcut(Qt::Key_M, [this] { m_autoMix->toggle(); });
    shortcut(Qt::Key_R, [this] { m_autoRepeat->toggle(); });
    shortcut(Qt::Key_H, [this] { m_touch->toggle(); });
    shortcut(Qt::Key_A, [this] { m_assign->toggle(); });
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

// ---------------------------------------------------------------------------
// Library and palettes

void MainWindow::loadLibrary()
{
    // Start with the project that was open last time, if it can still be read.
    const QString last = m_settings.lastProject();
    bool opened = false;
    if (!last.isEmpty()) {
        QString error;
        Project project;
        if (QFileInfo::exists(last) && project.load(last, &error)) {
            m_project = project;
            opened = true;
        } else {
            QMessageBox::warning(this, windowTitle(),
                                 tr("The project %1 could not be opened (%2). The default palettes are shown.")
                                     .arg(QDir::toNativeSeparators(last),
                                          QFileInfo::exists(last) ? error : tr("the file does not exist")));
            m_settings.setLastProject(QString());
        }
    }
    if (!opened)
        loadDefaultWorkspace();
    showProject();
}

void MainWindow::loadDefaultWorkspace()
{
    m_project = Project();
    QString error;
    const QString file = Settings::libraryFile();
    if (QFileInfo::exists(file) && !m_library.load(file, &error)) {
        // Never overwrite a file we could not read: keep a copy aside.
        QFile::copy(file, file + QStringLiteral(".unreadable"));
        log::warning(QStringLiteral("The palettes could not be read: %1 (%2)").arg(error, file));
        QMessageBox::warning(this, windowTitle(),
                             tr("The palettes could not be read (%1). A copy of the file was kept as %2.")
                                 .arg(error, file + QStringLiteral(".unreadable")));
    }
    m_project.currentPalette = m_settings.currentPalette();
}

void MainWindow::showProject()
{
    m_history.reset(m_library.toJson()); // what was loaded is the starting point of undo
    if (m_library.palettes.isEmpty())
        m_library.palettes.append(Palette::create(tr("My palette")));

    applyProjectSettings(m_project.settings);
    refreshPaletteList();
    int index = m_library.indexOfId(m_project.currentPalette);
    if (index < 0)
        index = 0;
    m_paletteList->setCurrentRow(index);
    selectPalette(index);
    updateProjectWidgets();
    m_player.setCueCursor(0);
    refreshCues();
}

bool MainWindow::refuseIfAnyOnAir()
{
    bool onAir = false;
    for (int slot = 0; slot < currentPalette().size(); ++slot)
        onAir = onAir || m_player.isSlotActive(slot);
    for (int i = 0; i < Player::kHotSlots; ++i)
        onAir = onAir || m_player.isSlotActive(Player::kFirstHotSlot + i);
    if (onAir)
        QMessageBox::information(this, windowTitle(), tr("Stop the sounds that are on air first."));
    return onAir;
}

QJsonObject MainWindow::projectSettings() const
{
    QJsonObject settings;
    settings.insert(QStringLiteral("autoMix"), m_autoMix->isChecked());
    settings.insert(QStringLiteral("autoRepeat"), m_autoRepeat->isChecked());
    settings.insert(QStringLiteral("touchPlay"), m_touch->isChecked());
    settings.insert(QStringLiteral("hotRows"), m_settings.hotRows());
    return settings;
}

void MainWindow::applyProjectSettings(const QJsonObject &settings)
{
    // A setting missing from the project leaves the current one alone.
    if (settings.contains(QStringLiteral("autoRepeat")))
        m_autoRepeat->setChecked(settings.value(QStringLiteral("autoRepeat")).toBool());
    if (settings.contains(QStringLiteral("touchPlay")))
        m_touch->setChecked(settings.value(QStringLiteral("touchPlay")).toBool() && !m_autoRepeat->isChecked());
    if (settings.contains(QStringLiteral("autoMix")))
        m_autoMix->setChecked(settings.value(QStringLiteral("autoMix")).toBool());
    if (settings.contains(QStringLiteral("hotRows"))) {
        m_settings.setHotRows(std::clamp(settings.value(QStringLiteral("hotRows")).toInt(), 0, 2));
        applyHotRows();
    }
}

void MainWindow::updateProjectWidgets()
{
    const bool isProject = !m_project.fileName.isEmpty();
    setWindowTitle(isProject ? tr("%1 – Open Jingle Palette").arg(QFileInfo(m_project.fileName).completeBaseName())
                             : tr("Open Jingle Palette"));
    m_projectName->setText(isProject ? QFileInfo(m_project.fileName).completeBaseName()
                                     : tr("Default palettes (no project)"));
    m_projectFile->setText(isProject ? QDir::toNativeSeparators(m_project.fileName)
                                     : tr("Use “Save as…” to keep these palettes in a project file."));
    m_closeProject->setEnabled(isProject);
    m_soundRootLabel->setText(m_project.soundRoot.isEmpty() ? tr("None: sounds keep their full path")
                                                            : QDir::toNativeSeparators(m_project.soundRoot));
    m_noSoundRoot->setEnabled(!m_project.soundRoot.isEmpty());

    m_recentProjects->clear();
    for (const QString &file : m_settings.recentProjects()) {
        auto *item = new QListWidgetItem(QFileInfo(file).completeBaseName(), m_recentProjects);
        item->setData(Qt::UserRole, file);
        item->setToolTip(QDir::toNativeSeparators(file));
        if (file == m_project.fileName)
            item->setSelected(true);
    }
}

bool MainWindow::openProject(const QString &file)
{
    if (file.isEmpty() || refuseIfAnyOnAir())
        return false;
    Project project;
    QString error;
    if (!project.load(file, &error)) {
        log::warning(QStringLiteral("The project %1 could not be opened: %2").arg(file, error));
        QMessageBox::warning(this, windowTitle(),
                             tr("The project %1 could not be opened: %2").arg(QDir::toNativeSeparators(file), error));
        m_settings.removeRecentProject(file);
        updateProjectWidgets();
        return false;
    }
    saveLibrary(); // what is shown now goes back to its own file
    m_project = project;
    log::info(QStringLiteral("Project opened: %1 (%2 palettes)").arg(file).arg(m_project.library.palettes.size()));
    m_settings.setLastProject(m_project.fileName);
    m_settings.addRecentProject(m_project.fileName);
    m_settings.setLastFolder(QFileInfo(file).absolutePath());
    Session::update(m_project.fileName);
    EventLog::log(QStringLiteral("Project opened: %1").arg(m_project.fileName));
    showProject();
    const int missing = static_cast<int>(findMissingSounds(m_project).size());
    if (missing > 0)
        showMessage(tr("%n sound(s) of this project cannot be found. See “Missing sounds…” in the Project tab.", nullptr,
                       missing),
                    15000);
    return true;
}

void MainWindow::openProjectDialog()
{
    if (refuseIfLocked())
        return;
    const QString file = QFileDialog::getOpenFileName(
        this, tr("Open a project"), m_settings.lastFolder(),
        tr("Projects") + QStringLiteral(" (*.%1);;").arg(Project::fileExtension()) + tr("All files")
            + QStringLiteral(" (*)"));
    openProject(file);
}

namespace {

// Asks for the file of a project, with the right extension.
QString askProjectFile(QWidget *parent, const QString &title, const QString &folder, const QString &name)
{
    QString file = QFileDialog::getSaveFileName(
        parent, title, QDir(folder).filePath(name + QLatin1Char('.') + Project::fileExtension()),
        QCoreApplication::translate("ojp::MainWindow", "Projects")
            + QStringLiteral(" (*.%1)").arg(Project::fileExtension()));
    if (!file.isEmpty() && QFileInfo(file).suffix().compare(Project::fileExtension(), Qt::CaseInsensitive) != 0)
        file += QLatin1Char('.') + Project::fileExtension();
    return file;
}

} // namespace

void MainWindow::newProject()
{
    if (refuseIfLocked())
        return;
    if (refuseIfAnyOnAir())
        return;
    const QString file = askProjectFile(this, tr("New project"), m_settings.lastFolder(), tr("My show"));
    if (file.isEmpty())
        return;
    Project project;
    project.library.palettes.append(Palette::create(tr("My palette")));
    project.currentPalette = project.library.palettes[0].id;
    project.soundRoot = QFileInfo(file).absolutePath();
    QString error;
    if (!project.save(file, &error)) {
        log::warning(QStringLiteral("The project could not be saved: %1 (%2)").arg(error, file));
        QMessageBox::warning(this, windowTitle(), tr("The project could not be saved: %1").arg(error));
        return;
    }
    openProject(file);
}

void MainWindow::saveProjectAs()
{
    if (refuseIfLocked())
        return;
    const QString current = m_project.fileName.isEmpty() ? tr("My show")
                                                         : QFileInfo(m_project.fileName).completeBaseName();
    const QString file = askProjectFile(this, tr("Save the project as"), m_settings.lastFolder(), current);
    if (file.isEmpty())
        return;
    // The sounds inside the project folder move with it, unless a sound folder was chosen.
    if (m_project.soundRoot.isEmpty())
        m_project.soundRoot = QFileInfo(file).absolutePath();
    m_project.settings = projectSettings();
    QString error;
    if (!m_project.save(file, &error)) {
        QMessageBox::warning(this, windowTitle(), tr("The project could not be saved: %1").arg(error));
        return;
    }
    m_settings.setLastProject(m_project.fileName);
    m_settings.addRecentProject(m_project.fileName);
    m_settings.setLastFolder(QFileInfo(file).absolutePath());
    updateProjectWidgets();
    log::info(QStringLiteral("Project saved as %1").arg(file));
    showMessage(tr("Project saved as %1").arg(QDir::toNativeSeparators(file)));
}

void MainWindow::closeProject()
{
    if (refuseIfLocked())
        return;
    if (m_project.fileName.isEmpty() || refuseIfAnyOnAir())
        return;
    saveLibrary();
    log::info(QStringLiteral("Project closed: %1").arg(m_project.fileName));
    m_settings.setLastProject(QString());
    loadDefaultWorkspace();
    showProject();
}

void MainWindow::relinkMissing()
{
    if (refuseIfLocked())
        return;
    const QVector<MissingSound> missing = findMissingSounds(m_project);
    if (missing.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("All the sounds of the project were found."));
        return;
    }
    // Start where the project is, or where its sounds are expected.
    const QString start = !m_project.soundRoot.isEmpty() ? m_project.soundRoot
                          : !m_project.fileName.isEmpty() ? QFileInfo(m_project.fileName).absolutePath()
                                                          : m_settings.lastFolder();
    RelinkDialog dialog(missing, start, this);
    if (dialog.exec() != QDialog::Accepted || dialog.changes().isEmpty())
        return;
    const int count = applyRelinks(m_project, dialog.changes());
    paletteChanged();
    showMessage(tr("%n button(s) relinked.", nullptr, count));
}

void MainWindow::collectSounds()
{
    if (refuseIfLocked())
        return;
    if (m_project.fileName.isEmpty()) {
        QMessageBox::information(this, windowTitle(),
                                 tr("Save the palettes as a project first (“Save as…”): the sounds are gathered "
                                    "next to the project file."));
        return;
    }
    if (refuseIfAnyOnAir())
        return;
    const QString projectFolder = QFileInfo(m_project.fileName).absolutePath();
    const CollectPlan plan = planCollect(m_project, projectFolder + QStringLiteral("/Sounds"));
    if (plan.items.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("This project has no sound file to collect."));
        return;
    }
    const QStorageInfo storage(projectFolder);
    if (storage.isValid() && storage.bytesAvailable() >= 0 && storage.bytesAvailable() < plan.bytesToCopy) {
        QMessageBox::warning(this, windowTitle(),
                             tr("There is not enough free space for the %1 to copy (%2 available).")
                                 .arg(QLocale().formattedDataSize(plan.bytesToCopy),
                                      QLocale().formattedDataSize(storage.bytesAvailable())));
        return;
    }
    QString question = tr("Copy %n sound(s) (%1) into %2? The sounds already there are not copied again, and the "
                          "original files are left in place.", nullptr, plan.copyCount())
                           .arg(QLocale().formattedDataSize(plan.bytesToCopy), QDir::toNativeSeparators(plan.folder));
    if (!plan.missing.isEmpty())
        question += QLatin1Char('\n') + tr("%n sound(s) cannot be found and will stay as they are.", nullptr,
                                          static_cast<int>(plan.missing.size()));
    if (QMessageBox::question(this, windowTitle(), question) != QMessageBox::Yes)
        return;

    QProgressDialog progress(tr("Copying the sounds…"), tr("Cancel"), 0, plan.copyCount(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    const CollectResult result = runCollect(plan, [&progress](int done, int) {
        progress.setValue(done);
        QCoreApplication::processEvents();
        return !progress.wasCanceled();
    });
    progress.close();
    if (result.cancelled) {
        showMessage(tr("Collecting stopped: %n file(s) copied, the project was not changed.", nullptr, result.copied));
        return;
    }
    if (!result.errors.isEmpty()) {
        QMessageBox::warning(this, windowTitle(),
                             tr("These files could not be copied, so the project was not changed:") + QLatin1Char('\n')
                                 + result.errors.join(QLatin1Char('\n')));
        return;
    }
    const int count = applyCollect(m_project, plan);
    paletteChanged();
    updateProjectWidgets();
    showMessage(tr("%n button(s) now use the sounds of the project folder.", nullptr, count));
}

void MainWindow::chooseSoundRoot(bool none)
{
    if (refuseIfLocked())
        return;
    QString folder;
    if (!none) {
        folder = QFileDialog::getExistingDirectory(
            this, tr("Sound folder of the project"),
            m_project.soundRoot.isEmpty() ? m_settings.lastFolder() : m_project.soundRoot);
        if (folder.isEmpty())
            return;
        folder = QDir::cleanPath(folder);
    }
    m_project.soundRoot = folder;
    updateProjectWidgets();
    scheduleSave();
}

void MainWindow::scheduleSave()
{
    m_saveTimer.start();
    recordHistory(); // every change of the show goes through here
}

void MainWindow::reportPreviousCrash(const Session::Previous &previous)
{
    // Keep the files as the crash left them, apart from the ones we keep saving.
    QDir().mkpath(Settings::backupFolder());
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QStringList kept;
    for (const QString &source : {Settings::libraryFile(), previous.project}) {
        if (source.isEmpty() || !QFileInfo::exists(source))
            continue;
        const QString target = QDir(Settings::backupFolder())
                                   .filePath(QStringLiteral("after-crash-%1-%2").arg(stamp, QFileInfo(source).fileName()));
        if (QFile::copy(source, target))
            kept << QDir::toNativeSeparators(target);
    }
    QMessageBox box(QMessageBox::Warning, windowTitle(),
                    tr("The program did not close properly last time (it had started on %1).\n\nYour show was "
                       "reopened as it was: every change is saved at once%2.")
                        .arg(QDateTime::fromString(previous.started, Qt::ISODate).toString(Qt::TextDate),
                             m_showMode ? tr(", and show mode is still on") : QString()),
                    QMessageBox::Ok, this);
    QString details = tr("Copies of the files, as they were:") + QLatin1Char('\n') + kept.join(QLatin1Char('\n'))
                      + QStringLiteral("\n\n") + tr("Last events (full log: %1):").arg(QDir::toNativeSeparators(EventLog::file()))
                      + QLatin1Char('\n') + EventLog::tail(20).join(QLatin1Char('\n'));
    box.setDetailedText(details);
    box.exec();
}

void MainWindow::startPreload()
{
    if (!m_settings.preload()) {
        if (!m_preloadPaths.isEmpty()) {
            m_preloadPaths.clear();
            PcmCache::instance().clear();
        }
        return;
    }
    PcmCache::instance().setBudget(static_cast<size_t>(m_settings.preloadMegabytes()) * 1024 * 1024);
    QStringList paths;
    auto scan = [&](const Palette &palette) {
        for (const Jingle &jingle : palette.jingles) {
            if (!jingle.path.isEmpty() && !Decoder::isUrl(jingle.path.toStdString()))
                paths << jingle.path;
        }
    };
    for (const Palette &palette : std::as_const(m_library.palettes))
        scan(palette);
    scan(m_library.hot);
    paths.removeDuplicates();
    paths.sort();
    if (paths == m_preloadPaths)
        return;
    m_preloadPaths = paths;
    // The current palette goes first, since it is the one about to be played.
    QStringList ordered;
    for (const Jingle &jingle : currentPalette().jingles) {
        if (paths.contains(jingle.path) && !ordered.contains(jingle.path))
            ordered << jingle.path;
    }
    for (const QString &path : std::as_const(paths)) {
        if (!ordered.contains(path))
            ordered << path;
    }
    m_preloader.start(ordered, Engine::kSampleRate);
}

void MainWindow::recordHistory()
{
    if (m_restoring)
        return;
    if (!m_historyClock.isValid())
        m_historyClock.start();
    m_history.record(m_library.toJson(), m_historyClock.elapsed());
    updateUndoButtons();
}

void MainWindow::updateUndoButtons()
{
    if (m_undoButton)
        m_undoButton->setEnabled(m_history.canUndo() && !m_showMode);
    if (m_redoButton)
        m_redoButton->setEnabled(m_history.canRedo() && !m_showMode);
}

void MainWindow::undo()
{
    if (refuseIfLocked() || !m_history.canUndo())
        return;
    restoreState(m_history.undo());
}

void MainWindow::redo()
{
    if (refuseIfLocked() || !m_history.canRedo())
        return;
    restoreState(m_history.redo());
}

void MainWindow::restoreState(const QByteArray &state)
{
    if (state.isEmpty())
        return;
    const QString currentId = m_current >= 0 ? currentPalette().id : QString();
    m_restoring = true;
    // The palettes may be rebuilt: keep the sounds that are on air playing by
    // letting the player resynchronise with the restored library.
    Library restored;
    if (restored.fromJson(state)) {
        m_library = restored;
        if (m_library.palettes.isEmpty())
            m_library.palettes.append(Palette::create(tr("My palette")));
        const int index = m_library.indexOfId(currentId);
        m_current = index >= 0 ? index : 0;
        refreshPaletteList();
        selectPalette(m_current);
        paletteChanged();
        refreshCues();
        refreshGroupList();
    }
    m_restoring = false;
    updateUndoButtons();
}

void MainWindow::rotateBackup()
{
    const QDateTime now = QDateTime::currentDateTime();
    if (m_lastBackup.isValid() && m_lastBackup.secsTo(now) < 300)
        return;
    m_lastBackup = now;
    QDir dir(Settings::backupFolder());
    if (!dir.mkpath(QStringLiteral(".")))
        return;
    QFile file(dir.filePath(QStringLiteral("autosave-%1.json").arg(now.toString(QStringLiteral("yyyyMMdd-HHmmss")))));
    if (file.open(QIODevice::WriteOnly))
        file.write(m_library.toJson());
    // Keep the newest ones.
    const QStringList old = dir.entryList({QStringLiteral("autosave-*.json")}, QDir::Files, QDir::Name);
    for (int i = 0; i < old.size() - 40; ++i)
        dir.remove(old[i]);
}

void MainWindow::preShowCheck()
{
    QProgressDialog progress(tr("Checking the sounds…"), tr("Cancel"), 0, 100, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(300);
    std::atomic<bool> cancel{false};
    const ShowCheckResult result = checkShow(
        m_library,
        [&](int done, int total) {
            progress.setMaximum(total);
            progress.setValue(done);
            QCoreApplication::processEvents();
            if (progress.wasCanceled())
                cancel = true;
        },
        &cancel);
    if (cancel.load())
        return;
    QStringList problems;
    for (const auto &problem : result.problems)
        problems << QStringLiteral("• %1: %2").arg(problem.where, problem.message);
    if (m_player.audioDeviceLost())
        problems << tr("• Audio output: the device does not answer.");
    QString summary = tr("%n sound(s) checked on %1 button(s)", nullptr, result.sounds).arg(result.buttons);
    if (result.streams > 0)
        summary += QStringLiteral("\n") + tr("%n stream(s) cannot be checked in advance.", nullptr, result.streams);
    EventLog::log(QStringLiteral("Pre-show check: %1 problem(s)").arg(problems.size()));
    QMessageBox box(problems.isEmpty() ? QMessageBox::Information : QMessageBox::Warning,
                    tr("Pre-show check"), problems.isEmpty() ? tr("Everything is ready.") : tr("%n problem(s) found.", nullptr, problems.size()),
                    QMessageBox::Ok, this);
    box.setInformativeText(summary);
    if (!problems.isEmpty())
        box.setDetailedText(problems.join(QLatin1Char('\n')));
    box.exec();
}

void MainWindow::openBackups()
{
    QDir().mkpath(Settings::backupFolder());
    QDesktopServices::openUrl(QUrl::fromLocalFile(Settings::backupFolder()));
}

void MainWindow::saveLibrary()
{
    m_saveTimer.stop();
    QString error;
    bool saved;
    if (m_project.fileName.isEmpty()) {
        saved = m_library.save(Settings::libraryFile(), &error);
    } else {
        m_project.settings = projectSettings();
        saved = m_project.save(m_project.fileName, &error);
    }
    if (!saved) {
        log::warning(QStringLiteral("The palettes could not be saved: %1").arg(error));
        showMessage(tr("The palettes could not be saved: %1").arg(error), 15000);
    } else {
        rotateBackup();
    }
}

void MainWindow::refreshPaletteList()
{
    const QSignalBlocker blocker(m_paletteList);
    m_paletteList->clear();
    for (const Palette &palette : m_library.palettes)
        m_paletteList->addItem(palette.name);
    if (m_current >= 0 && m_current < m_paletteList->count())
        m_paletteList->setCurrentRow(m_current);
}

Palette &MainWindow::currentPalette()
{
    return m_library.palettes[m_current];
}

Jingle &MainWindow::jingleAt(int slot)
{
    if (Player::isHotSlot(slot))
        return m_library.hot.jingles[slot - Player::kFirstHotSlot];
    return currentPalette().jingles[slot];
}

JingleButton *MainWindow::buttonAt(int slot)
{
    if (Player::isHotSlot(slot))
        return m_hotButtons[slot - Player::kFirstHotSlot];
    return m_buttons[slot];
}

void MainWindow::wireButton(JingleButton *button)
{
    button->setEditingLocked(m_showMode);
    connect(button, &JingleButton::pressed, this, &MainWindow::onButtonPressed);
    connect(button, &JingleButton::released, this, &MainWindow::onButtonReleased);
    connect(button, &JingleButton::contextMenuRequested, this, &MainWindow::showButtonMenu);
    connect(button, &JingleButton::filesDropped, this, &MainWindow::assignFiles);
    connect(button, &JingleButton::gainEdited, this, [this](int slot, double db) {
        Jingle &jingle = jingleAt(slot);
        if (jingle.isEmpty() || jingle.gainDb == db)
            return;
        jingle.gainDb = db;
        paletteChanged();
    });
    connect(button, &JingleButton::buttonDropped, this, &MainWindow::dropButton);
}

void MainWindow::buildGrid(int rows, int columns)
{
    if (m_buttons.size() == rows * columns && m_gridColumns == columns)
        return;
    for (JingleButton *button : m_buttons) {
        m_grid->removeWidget(button);
        button->hide();
        button->deleteLater();
    }
    m_buttons.clear();
    const JingleButton::Appearance appearance = m_settings.buttonAppearance();
    for (int slot = 0; slot < rows * columns; ++slot) {
        auto *button = new JingleButton(slot, centralWidget());
        button->setAppearance(appearance);
        wireButton(button);
        m_grid->addWidget(button, slot / columns, slot % columns);
        m_buttons.append(button);
    }
    // Every row and column shares the space equally.
    for (int row = 0; row < rows; ++row)
        m_grid->setRowStretch(row, 1);
    for (int column = 0; column < columns; ++column)
        m_grid->setColumnStretch(column, 1);
    for (int row = rows; row < Palette::kMaxRows; ++row)
        m_grid->setRowStretch(row, 0);
    for (int column = columns; column < Palette::kMaxColumns; ++column)
        m_grid->setColumnStretch(column, 0);
    m_gridColumns = columns;
}

void MainWindow::applyHotRows()
{
    m_hotRows = featureOn(feature::kHot) ? std::clamp(m_settings.hotRows(), 0, Player::kHotSlots / kHotColumns) : 0;
    m_hotPanel->setVisible(m_hotRows > 0);
    // Hot rows get the same height as the palette rows.
    m_buttonsColumn->setStretch(0, std::max(1, m_hotRows));
    for (int i = 0; i < m_hotButtons.size(); ++i)
        m_hotButtons[i]->setVisible(i < visibleHotSlots());
}

void MainWindow::selectPalette(int index)
{
    if (index < 0 || index >= m_library.palettes.size())
        return;
    m_current = index;
    if (m_paletteList->currentRow() != index) {
        const QSignalBlocker blocker(m_paletteList);
        m_paletteList->setCurrentRow(index);
    }
    if (m_project.fileName.isEmpty())
        m_settings.setCurrentPalette(currentPalette().id);
    m_project.currentPalette = currentPalette().id;
    buildGrid(currentPalette().rows, currentPalette().columns);
    m_player.setHotJingles(m_library.hot);
    m_player.setPalette(currentPalette());
    updateGridInfo();
    onTick();
}

void MainWindow::stepPalette(int delta)
{
    if (m_library.palettes.isEmpty())
        return;
    const int count = m_library.palettes.size();
    selectPalette(((m_current + delta) % count + count) % count);
}

void MainWindow::paletteChanged()
{
    m_player.setHotJingles(m_library.hot);
    m_player.setPalette(currentPalette());
    requestLoudness();
    startPreload();
    refreshGroupList();
    updateGridInfo();
    scheduleSave();
    onTick();
}

void MainWindow::newPalette()
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New palette"), tr("Name of the new palette:"),
                                               QLineEdit::Normal, m_library.uniqueName(tr("New palette")), &ok);
    if (!ok)
        return;
    m_library.palettes.append(Palette::create(m_library.uniqueName(name)));
    refreshPaletteList();
    selectPalette(m_library.palettes.size() - 1);
    scheduleSave();
}

void MainWindow::renamePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename palette"), tr("New name:"), QLineEdit::Normal,
                                               currentPalette().name, &ok)
                             .trimmed();
    if (!ok || name.isEmpty() || name == currentPalette().name)
        return;
    const int existing = m_library.indexOfName(name);
    if (existing >= 0 && existing != m_current) {
        QMessageBox::information(this, windowTitle(), tr("Another palette is already named “%1”.").arg(name));
        return;
    }
    currentPalette().name = name;
    refreshPaletteList();
    paletteChanged();
}

void MainWindow::duplicatePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    Palette copy = currentPalette();
    copy.id = Palette::create(QString()).id;
    copy.name = m_library.uniqueName(tr("%1 (copy)").arg(currentPalette().name));
    for (Jingle &jingle : copy.jingles)
        jingle.forgetIdentity(); // the copy is not part of the groups of the original
    m_library.palettes.insert(m_current + 1, copy);
    refreshPaletteList();
    selectPalette(m_current + 1);
    scheduleSave();
}

void MainWindow::deletePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    for (int slot = 0; slot < currentPalette().size(); ++slot) {
        if (m_player.isSlotActive(slot)) {
            QMessageBox::information(this, windowTitle(), tr("This palette has jingles on air."));
            return;
        }
    }
    if (QMessageBox::question(this, windowTitle(), tr("Delete the palette “%1”?").arg(currentPalette().name))
        != QMessageBox::Yes)
        return;
    m_library.palettes.removeAt(m_current);
    if (m_library.palettes.isEmpty())
        m_library.palettes.append(Palette::create(tr("My palette")));
    m_current = std::min(m_current, static_cast<int>(m_library.palettes.size()) - 1);
    refreshPaletteList();
    selectPalette(m_current);
    scheduleSave();
}

void MainWindow::importPalettes()
{
    if (refuseIfLocked())
        return;
    const QString file = QFileDialog::getOpenFileName(
        this, tr("Import palettes"), m_settings.lastFolder(),
        tr("Palettes") + QStringLiteral(" (*.ini *.json);;") + tr("All files") + QStringLiteral(" (*)"));
    if (file.isEmpty())
        return;
    m_settings.setLastFolder(QFileInfo(file).absolutePath());

    QVector<Palette> imported;
    QString summary;
    if (file.endsWith(QLatin1String(".json"), Qt::CaseInsensitive)) {
        Library backup;
        QString error;
        if (!backup.load(file, &error)) {
            QMessageBox::warning(this, windowTitle(), tr("This file cannot be imported: %1").arg(error));
            return;
        }
        imported = backup.palettes;
    } else {
        const LegacyImportResult result = importLegacyPalettes(file);
        if (!result.error.isEmpty()) {
            QMessageBox::warning(this, windowTitle(), tr("This file cannot be imported: %1").arg(result.error));
            return;
        }
        imported = result.palettes;
        if (result.missingCount > 0)
            summary = tr("%n audio file(s) could not be found. Use “Assign” to locate them.", nullptr,
                         result.missingCount);
    }

    for (Palette palette : imported) {
        palette.name = m_library.uniqueName(palette.name);
        for (Jingle &jingle : palette.jingles)
            jingle.forgetIdentity(); // the groups of another library do not exist here
        if (m_library.indexOfId(palette.id) >= 0)
            palette.id = Palette::create(QString()).id;
        m_library.palettes.append(palette);
    }
    refreshPaletteList();
    selectPalette(m_library.palettes.size() - imported.size());
    scheduleSave();
    QMessageBox::information(this, windowTitle(),
                             (tr("%n palette(s) imported.", nullptr, imported.size()) + QLatin1Char(' ') + summary)
                                 .trimmed());
}

void MainWindow::exportPalettes()
{
    QString file = QFileDialog::getSaveFileName(this, tr("Export palettes"),
                                                QDir(m_settings.lastFolder()).filePath(QStringLiteral("palettes.json")),
                                                tr("Palettes") + QStringLiteral(" (*.json)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
        file += QStringLiteral(".json");
    QString error;
    if (!m_library.save(file, &error))
        QMessageBox::warning(this, windowTitle(), tr("The palettes could not be saved: %1").arg(error));
    else
        showMessage(tr("Palettes exported to %1").arg(QDir::toNativeSeparators(file)));
}

// ---------------------------------------------------------------------------
// Buttons

void MainWindow::setMode(Mode mode)
{
    if (m_showMode && mode != Mode::Normal)
        mode = Mode::Normal;
    m_mode = mode;
    {
        const QSignalBlocker a(m_assign);
        m_assign->setChecked(mode == Mode::Assign);
    }
    {
        const QSignalBlocker b(m_announcePick);
        m_announcePick->setChecked(mode == Mode::PickAnnounceJingle);
    }
    if (mode == Mode::Assign)
        showMessage(tr("Click the button to assign a file to."));
    else if (mode == Mode::PickAnnounceJingle)
        showMessage(tr("Click the jingle to play after the time signal."));
    else
        statusBar()->clearMessage();
    onTick();
}

bool MainWindow::refuseIfOnAir(int slot)
{
    if (!m_player.isSlotActive(slot))
        return false;
    showMessage(tr("Button %1 is on air and cannot be changed now.").arg(slot + 1));
    return true;
}

void MainWindow::onButtonPressed(int slot)
{
    if (m_mode == Mode::Assign) {
        setMode(Mode::Normal);
        assignFile(slot);
        return;
    }
    if (m_mode == Mode::PickAnnounceJingle) {
        setMode(Mode::Normal);
        useForAnnounce(slot);
        return;
    }
    const Jingle &jingle = jingleAt(slot);
    if (jingle.isEmpty())
        return;
    const Player::SlotInfo info = m_player.slotInfo(slot);
    if (info.state == Player::SlotState::Missing) {
        log::warning(QStringLiteral("Button %1 cannot play: file not found (%2)").arg(slot + 1).arg(jingle.path));
        showMessage(tr("Button %1: file not found: %2").arg(slot + 1).arg(QDir::toNativeSeparators(jingle.path)));
        return;
    }
    if (info.state == Player::SlotState::Error) {
        log::warning(QStringLiteral("Button %1 cannot be played: %2 (%3)").arg(slot + 1).arg(info.error, jingle.path));
        showMessage(tr("Button %1 cannot be played: %2").arg(slot + 1).arg(info.error));
        return;
    }
    m_player.press(slot);
}

void MainWindow::onButtonReleased(int slot)
{
    m_player.release(slot);
}

void MainWindow::showButtonMenu(int slot, const QPoint &globalPos)
{
    if (refuseIfLocked())
        return;
    const Jingle jingle = jingleAt(slot);
    const Player::SlotInfo info = m_player.slotInfo(slot);
    const bool active = m_player.isSlotActive(slot);
    QMenu menu(this);
    if (!jingle.isEmpty())
        addPlaybackActions(menu, slot, jingle, info, active);
    QAction *assign = menu.addAction(tr("Assign a file…"), this, [this, slot] { assignFile(slot); });
    assign->setEnabled(!active);
    if (!jingle.isEmpty()) {
        menu.addAction(tr("Label…"), this, [this, slot] { editLabel(slot); });
        addColorMenu(menu, slot, jingle);
        if (featureOn(feature::kEffects))
            menu.addAction(tr("Volume and effects…"), this, [this, slot] { editEffects(slot); });
        menu.addAction(tr("Waveform…"), this, [this, slot] { editWaveform(slot); })
            ->setEnabled(!Decoder::isUrl(jingle.path.toStdString()));
        menu.addAction(tr("Start position…"), this, [this, slot] { editStart(slot); });
        menu.addAction(tr("End position…"), this, [this, slot] { editEnd(slot); });
        menu.addAction(tr("Offset…"), this, [this, slot] { editOffset(slot); });
        QAction *normalize = menu.addAction(tr("Normalise level"), this, [this, slot] { toggleNormalize(slot); });
        normalize->setCheckable(true);
        normalize->setChecked(jingle.normalize);
        normalize->setToolTip(tr("Bring the sound to the loudness set in the settings (EBU R128)"));
        if (active && info.duration > 0.0)
            addCutHereActions(menu, slot, info.position);
        QAction *loop = menu.addAction(tr("Loop"), this, [this, slot] { toggleLoop(slot); });
        loop->setCheckable(true);
        loop->setChecked(jingle.loop);
        loop->setEnabled(!active);
        if (featureOn(feature::kGroups))
            addGroupMenu(menu, slot, jingle);
        QAction *ducking = menu.addAction(tr("Ducking…"), this, [this, slot] { editDucking(slot); });
        ducking->setCheckable(true);
        ducking->setChecked(jingle.duck);
        ducking->setToolTip(tr("Lower the other sounds while this one plays"));
        addPlayModeMenu(menu, slot, jingle);
        menu.addAction(tr("Play after the time signal"), this, [this, slot] { useForAnnounce(slot); });
        menu.addSeparator();
        QAction *clear = menu.addAction(tr("Clear"), this, [this, slot] { clearSlot(slot); });
        clear->setEnabled(!active);
        if (!jingle.path.contains(QLatin1String("://"))) {
            menu.addSeparator();
            QAction *path = menu.addAction(QDir::toNativeSeparators(jingle.path));
            path->setEnabled(false);
        }
    }
    menu.addSeparator();
    addClipboardActions(menu, slot, jingle, active);
    if (!Player::isHotSlot(slot))
        addGridMenus(menu, slot);
    menu.exec(globalPos);
}

void MainWindow::addPlaybackActions(QMenu &menu, int slot, const Jingle &jingle, const Player::SlotInfo &info, bool active)
{
    menu.addSection(jingle.caption());
    if (active) {
        menu.addAction(tr("Stop"), this, [this, slot] { m_player.stopSlot(slot); });
        menu.addAction(info.state == Player::SlotState::Paused ? tr("Resume") : tr("Pause"), this,
                       [this, slot] { m_player.togglePause(slot); });
    } else {
        menu.addAction(tr("Play"), this, [this, slot] { m_player.press(slot); });
    }
    menu.addSeparator();
}

void MainWindow::addColorMenu(QMenu &menu, int slot, const Jingle &jingle)
{
    QMenu *colors = menu.addMenu(tr("Colour"));
    const std::pair<QString, QString> swatches[] = {
        {QStringLiteral("#c62828"), tr("Red")},    {QStringLiteral("#ef6c00"), tr("Orange")},
        {QStringLiteral("#f9a825"), tr("Yellow")}, {QStringLiteral("#2e7d32"), tr("Green")},
        {QStringLiteral("#00838f"), tr("Teal")},   {QStringLiteral("#1565c0"), tr("Blue")},
        {QStringLiteral("#6a1b9a"), tr("Purple")}, {QStringLiteral("#ad1457"), tr("Pink")},
        {QStringLiteral("#6d4c41"), tr("Brown")},  {QStringLiteral("#cfd8dc"), tr("White")},
    };
    for (const auto &[code, name] : swatches) {
        QPixmap swatch(16, 16);
        swatch.fill(QColor(code));
        QAction *action = colors->addAction(QIcon(swatch), name, this,
                                            [this, slot, code = code] { setColor(slot, code); });
        action->setCheckable(true);
        action->setChecked(jingle.color.compare(code, Qt::CaseInsensitive) == 0);
    }
    colors->addSeparator();
    colors->addAction(tr("Other…"), this, [this, slot] {
        const QColor initial(jingleAt(slot).color);
        const QColor chosen = QColorDialog::getColor(initial.isValid() ? initial : theme::kButtonReady, this,
                                                     tr("Button colour"));
        if (chosen.isValid())
            setColor(slot, chosen.name());
    });
    colors->addAction(tr("No colour"), this, [this, slot] { setColor(slot, QString()); })
        ->setEnabled(!jingle.color.isEmpty());
}

void MainWindow::addCutHereActions(QMenu &menu, int slot, double here)
{
    menu.addAction(tr("Start here (%1)").arg(QString::number(here, 'f', 1)), this, [this, slot, here] {
        jingleAt(slot).startSeconds = std::floor(here * 10.0) / 10.0;
        paletteChanged();
    });
    menu.addAction(tr("Stop here (%1)").arg(QString::number(here, 'f', 1)), this, [this, slot, here] {
        jingleAt(slot).endSeconds = std::ceil(here * 10.0) / 10.0;
        paletteChanged();
    });
}

void MainWindow::addGroupMenu(QMenu &menu, int slot, const Jingle &jingle)
{
    QMenu *groups = menu.addMenu(tr("Group"));
    for (const Group &group : std::as_const(m_library.groups)) {
        QAction *action = groups->addAction(group.name, this, [this, slot, id = group.id] { setGroup(slot, id); });
        action->setCheckable(true);
        action->setChecked(jingle.groupId == group.id);
    }
    if (!m_library.groups.isEmpty())
        groups->addSeparator();
    groups->addAction(tr("New group…"), this, [this, slot] { newGroupFor(slot); });
    groups->addAction(tr("Role in the group…"), this, [this, slot] { editGroupRole(slot); })
        ->setEnabled(!jingle.groupId.isEmpty());
    groups->addAction(tr("No group"), this, [this, slot] { setGroup(slot, QString()); })
        ->setEnabled(!jingle.groupId.isEmpty());
}

void MainWindow::addPlayModeMenu(QMenu &menu, int slot, const Jingle &jingle)
{
    QMenu *modes = menu.addMenu(tr("Play mode"));
    const std::pair<PlayMode, QString> choices[] = {
        {PlayMode::Global, tr("Follow the main buttons")},
        {PlayMode::Normal, tr("Press again to stop")},
        {PlayMode::AutoRepeat, tr("Press again to restart")},
        {PlayMode::Touch, tr("Play while held down")},
    };
    for (const auto &[mode, label] : choices) {
        QAction *action = modes->addAction(label, this, [this, slot, mode = mode] { setPlayMode(slot, mode); });
        action->setCheckable(true);
        action->setChecked(jingle.mode == mode);
    }
    modes->addSeparator();
    QAction *noStop = modes->addAction(tr("Keep playing (ignore presses and auto mix)"), this,
                                       [this, slot] { toggleNoStop(slot); });
    noStop->setCheckable(true);
    noStop->setChecked(jingle.noStop);
}

void MainWindow::addClipboardActions(QMenu &menu, int slot, const Jingle &jingle, bool active)
{
    QAction *copy = menu.addAction(tr("Copy\tCtrl+C"), this, [this, slot] { copySlot(slot); });
    copy->setEnabled(!jingle.isEmpty());
    QAction *paste = menu.addAction(tr("Paste\tCtrl+V"), this, [this, slot] { pasteSlot(slot); });
    paste->setEnabled(!m_clipboard.isEmpty() && !active);
    QAction *pasteSettingsAction = menu.addAction(tr("Paste settings only\tCtrl+Shift+V"), this,
                                                  [this, slot] { pasteSettings(slot); });
    pasteSettingsAction->setToolTip(tr("Volume, effects and colour only; the sound stays the same"));
    pasteSettingsAction->setEnabled(!m_clipboard.isEmpty() && !jingle.isEmpty() && !active);
}

void MainWindow::addGridMenus(QMenu &menu, int slot)
{
    const int row = slot / currentPalette().columns;
    menu.addSeparator();
    QMenu *grid = menu.addMenu(tr("Row %1").arg(row + 1));
    grid->addAction(tr("Insert a row above"), this, [this, row] { insertRow(row); });
    grid->addAction(tr("Insert a row below"), this, [this, row] { insertRow(row + 1); });
    grid->addAction(tr("Delete this row"), this, [this, row] { deleteRow(row); });
    const int column = slot % currentPalette().columns;
    QMenu *columnMenu = menu.addMenu(tr("Column %1").arg(column + 1));
    columnMenu->addAction(tr("Insert a column on the left"), this, [this, column] { insertColumn(column); });
    columnMenu->addAction(tr("Insert a column on the right"), this,
                          [this, column] { insertColumn(column + 1); });
    columnMenu->addAction(tr("Delete this column"), this, [this, column] { deleteColumn(column); });
}

bool MainWindow::gridChangeAllowed()
{
    for (int slot = 0; slot < currentPalette().size(); ++slot) {
        if (m_player.isSlotActive(slot)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("The grid cannot change while jingles of this palette are on air."));
            return false;
        }
    }
    return true;
}

void MainWindow::updateGridInfo()
{
    if (m_current < 0)
        return;
    const Palette &palette = currentPalette();
    m_gridInfo->setText(tr("%1 rows × %2 columns").arg(palette.rows).arg(palette.columns));
    m_addRow->setEnabled(palette.rows < Palette::kMaxRows);
    m_removeRow->setEnabled(palette.rows > Palette::kMinRows);
    m_addColumn->setEnabled(palette.columns < Palette::kMaxColumns);
    m_removeColumn->setEnabled(palette.columns > Palette::kMinColumns);
}

void MainWindow::insertRow(int at)
{
    if (refuseIfLocked())
        return;
    if (currentPalette().rows >= Palette::kMaxRows) {
        showMessage(tr("A palette has at most %1 rows.").arg(Palette::kMaxRows));
        return;
    }
    if (!gridChangeAllowed())
        return;
    currentPalette().insertRow(at);
    buildGrid(currentPalette().rows, currentPalette().columns);
    paletteChanged();
}

void MainWindow::deleteRow(int row)
{
    if (refuseIfLocked())
        return;
    Palette &palette = currentPalette();
    if (palette.rows <= Palette::kMinRows) {
        showMessage(tr("A palette has at least one row."));
        return;
    }
    if (!gridChangeAllowed())
        return;
    // A row holding sounds is never deleted before its sounds have been moved.
    const QVector<int> assigned = palette.assignedInRow(row);
    if (!assigned.isEmpty()) {
        const int count = static_cast<int>(assigned.size());
        Palette moved = palette;
        if (!moved.freeRow(row)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("Row %1 cannot be deleted: %n button(s) assigned (%2), and there are not "
                                        "enough free buttons to move them.", nullptr, count)
                                         .arg(row + 1)
                                         .arg(buttonNumbers(assigned)));
            return;
        }
        if (QMessageBox::question(this, windowTitle(),
                                  tr("Row %1 holds %n sound(s) (button(s) %2). Move them to free buttons and "
                                     "delete the row?", nullptr, count)
                                      .arg(row + 1)
                                      .arg(buttonNumbers(assigned)))
            != QMessageBox::Yes)
            return;
        palette = moved;
    }
    palette.removeRow(row);
    buildGrid(palette.rows, palette.columns);
    paletteChanged();
}

void MainWindow::insertColumn(int at)
{
    if (refuseIfLocked())
        return;
    if (currentPalette().columns >= Palette::kMaxColumns) {
        showMessage(tr("A palette has at most %1 columns.").arg(Palette::kMaxColumns));
        return;
    }
    if (!gridChangeAllowed())
        return;
    currentPalette().insertColumn(at);
    buildGrid(currentPalette().rows, currentPalette().columns);
    paletteChanged();
}

void MainWindow::deleteColumn(int column)
{
    if (refuseIfLocked())
        return;
    Palette &palette = currentPalette();
    if (palette.columns <= Palette::kMinColumns) {
        showMessage(tr("A palette has at least %1 columns.").arg(Palette::kMinColumns));
        return;
    }
    if (!gridChangeAllowed())
        return;
    const QVector<int> assigned = palette.assignedInColumn(column);
    if (!assigned.isEmpty()) {
        const int count = static_cast<int>(assigned.size());
        Palette moved = palette;
        if (!moved.freeColumn(column)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("Column %1 cannot be deleted: %n button(s) assigned (%2), and there are "
                                        "not enough free buttons to move them.", nullptr, count)
                                         .arg(column + 1)
                                         .arg(buttonNumbers(assigned)));
            return;
        }
        if (QMessageBox::question(this, windowTitle(),
                                  tr("Column %1 holds %n sound(s) (button(s) %2). Move them to free buttons and "
                                     "delete the column?", nullptr, count)
                                      .arg(column + 1)
                                      .arg(buttonNumbers(assigned)))
            != QMessageBox::Yes)
            return;
        palette = moved;
    }
    palette.removeColumn(column);
    buildGrid(palette.rows, palette.columns);
    paletteChanged();
}

void MainWindow::assignFile(int slot)
{
    if (refuseIfLocked())
        return;
    if (refuseIfOnAir(slot))
        return;
    QString folder = m_settings.lastFolder();
    const QString current = jingleAt(slot).path;
    if (!current.isEmpty() && QFileInfo(current).absoluteDir().exists())
        folder = QFileInfo(current).absolutePath();
    const QString file = QFileDialog::getOpenFileName(this, tr("Assign to button %1").arg(slot + 1), folder,
                                                      audioFileFilter());
    if (file.isEmpty())
        return;
    assignFiles(slot, {file});
}

void MainWindow::assignFiles(int slot, const QStringList &files)
{
    if (refuseIfLocked())
        return;
    if (refuseIfOnAir(slot))
        return;
    // Several files fill the following empty buttons of the same group.
    const int end = Player::isHotSlot(slot) ? Player::kFirstHotSlot + visibleHotSlots() : currentPalette().size();
    int target = slot;
    int assigned = 0;
    for (const QString &file : files) {
        while (target < end && target != slot && (!jingleAt(target).isEmpty() || m_player.isSlotActive(target)))
            ++target;
        if (target >= end)
            break;
        Jingle &jingle = jingleAt(target);
        jingle = Jingle();
        jingle.path = QDir::cleanPath(file);
        ++assigned;
        ++target;
    }
    if (assigned == 0)
        return;
    m_settings.setLastFolder(QFileInfo(files.first()).absolutePath());
    if (assigned < files.size())
        showMessage(tr("Not enough free buttons: %1 of %2 files assigned.").arg(assigned).arg(files.size()));
    paletteChanged();
}

void MainWindow::editEffects(int slot)
{
    if (refuseIfLocked())
        return;
    const QString paletteId = currentPalette().id;
    // Changes are applied live; the palette may not change while the dialog is open.
    auto apply = [this, slot, paletteId](const Jingle &edited) {
        if (m_current < 0 || (!Player::isHotSlot(slot) && currentPalette().id != paletteId))
            return;
        Jingle &jingle = jingleAt(slot);
        jingle.gainDb = edited.gainDb;
        jingle.effects = edited.effects;
        paletteChanged();
    };
    EffectsDialog dialog(jingleAt(slot), apply, [this, slot] { m_player.press(slot); },
                         m_settings.buttonAppearance().volumeInPercent, this);
    if (dialog.exec() == QDialog::Accepted)
        apply(dialog.jingle());
}

void MainWindow::editWaveform(int slot)
{
    if (refuseIfLocked())
        return;
    const QString paletteId = currentPalette().id;
    // Like the effects dialog, changes are applied live while the dialog is open.
    auto apply = [this, slot, paletteId](const Jingle &edited) {
        if (m_current < 0 || (!Player::isHotSlot(slot) && currentPalette().id != paletteId))
            return;
        Jingle &jingle = jingleAt(slot);
        jingle.startSeconds = edited.startSeconds;
        jingle.endSeconds = edited.endSeconds;
        jingle.offsetSeconds = edited.offsetSeconds;
        jingle.effects.fadeIn = edited.effects.fadeIn;
        jingle.effects.fadeOut = edited.effects.fadeOut;
        paletteChanged();
    };
    auto position = [this, slot] {
        const Player::SlotInfo info = m_player.slotInfo(slot);
        const bool sounding = info.state == Player::SlotState::Playing || info.state == Player::SlotState::Paused;
        return sounding ? info.position : -1.0;
    };
    WaveformDialog dialog(jingleAt(slot), m_analysis, apply, [this, slot] { m_player.press(slot); }, position, this);
    if (dialog.exec() == QDialog::Accepted)
        apply(dialog.jingle());
}

void MainWindow::setGroup(int slot, const QString &groupId)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    if (jingle.groupId == groupId)
        return;
    if (groupId.isEmpty()) {
        jingle.leaveGroup();
    } else {
        // Joining another group starts again with the plain role.
        jingle.leaveGroup();
        jingle.groupId = groupId;
    }
    paletteChanged();
}

void MainWindow::newGroupFor(int slot)
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New group"), tr("Name of the new group:"),
                                               QLineEdit::Normal, m_library.uniqueGroupName(tr("Group")), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    setGroup(slot, m_library.addGroup(name).id);
}

void MainWindow::editGroupRole(int slot)
{
    if (refuseIfLocked())
        return;
    const Jingle &jingle = jingleAt(slot);
    const Group *group = m_library.findGroup(jingle.groupId);
    if (!group)
        return;
    GroupRoleDialog dialog(jingle, group->name, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Jingle edited = dialog.result();
    Jingle &target = jingleAt(slot);
    target.groupAction = edited.groupAction;
    target.groupDelay = edited.groupDelay;
    target.groupGainDb = edited.groupGainDb;
    target.groupFade = edited.groupFade;
    paletteChanged();
}

void MainWindow::editDucking(int slot)
{
    DuckingDialog dialog(jingleAt(slot), m_library.groups, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const Jingle edited = dialog.result();
    Jingle &target = jingleAt(slot);
    target.duck = edited.duck;
    target.duckDb = edited.duckDb;
    target.duckDown = edited.duckDown;
    target.duckUp = edited.duckUp;
    target.duckPaletteOnly = edited.duckPaletteOnly;
    target.duckGroupId = edited.duckGroupId;
    paletteChanged();
}

QWidget *MainWindow::buildCuesTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    m_cueCurrent = new QLabel(page);
    m_cueCurrent->setWordWrap(true);
    m_cueCurrent->setStyleSheet(QStringLiteral("color: #8a919c;"));
    layout->addWidget(m_cueCurrent);
    m_cueNext = new QLabel(page);
    m_cueNext->setWordWrap(true);
    QFont big = m_cueNext->font();
    big.setBold(true);
    big.setPointSizeF(big.pointSizeF() * 1.15);
    m_cueNext->setFont(big);
    layout->addWidget(m_cueNext);

    m_goButton = new QPushButton(tr("GO"), page);
    m_goButton->setMinimumHeight(84);
    m_goButton->setFocusPolicy(Qt::NoFocus);
    m_goButton->setStyleSheet(QStringLiteral(
        "QPushButton { background: #2e9e47; color: white; font-size: 30px; font-weight: bold; border-radius: 8px; }"
        "QPushButton:pressed { background: #23773a; } QPushButton:disabled { background: #2a2e35; color: #5b616b; }"));
    connect(m_goButton, &QPushButton::clicked, this, &MainWindow::cueGo);
    layout->addWidget(m_goButton);

    m_undoGoButton = new QPushButton(tr("Undo GO"), page);
    m_undoGoButton->setToolTip(tr("Take back the last GO: stops what that cue started and puts the cursor back on it"));
    m_undoGoButton->setFocusPolicy(Qt::NoFocus);
    connect(m_undoGoButton, &QPushButton::clicked, this, &MainWindow::cueUndo);
    layout->addWidget(m_undoGoButton);

    auto *move = new QHBoxLayout;
    auto *back = new QPushButton(tr("◀ Back"), page);
    back->setToolTip(tr("Move the cursor to the previous cue without playing"));
    auto *forward = new QPushButton(tr("Skip ▶"), page);
    forward->setToolTip(tr("Move the cursor to the next cue without playing"));
    auto *fadeAll = new QPushButton(tr("Fade all"), page);
    fadeAll->setToolTip(tr("Bring every sound down (blackout, interval); the duration is set in the settings"));
    for (QPushButton *b : {back, forward, fadeAll}) {
        b->setFocusPolicy(Qt::NoFocus);
        move->addWidget(b);
    }
    connect(back, &QPushButton::clicked, this, [this] { cueMove(-1); });
    connect(forward, &QPushButton::clicked, this, [this] { cueMove(1); });
    connect(fadeAll, &QPushButton::clicked, this, [this] { m_player.fadeAll(m_settings.fadeAllSeconds()); });
    layout->addLayout(move);

    m_cueList = new QListWidget(page);
    m_cueList->setFocusPolicy(Qt::NoFocus);
    m_cueList->setToolTip(tr("Double-click a cue to put the cursor on it (for rehearsals)"));
    connect(m_cueList, &QListWidget::itemDoubleClicked, this,
            [this] { m_player.setCueCursor(m_cueList->currentRow()); });
    layout->addWidget(m_cueList, 1);

    auto *edit = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, std::function<void()> action) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, std::move(action));
        edit->addWidget(button, row, column);
    };
    add(tr("Add"), tr("Add a cue after the selected one"), 0, 0, [this] { addCue(); });
    add(tr("Edit"), tr("Edit the selected cue"), 0, 1, [this] { editCue(); });
    add(tr("Delete"), tr("Delete the selected cue"), 0, 2, [this] { deleteCue(); });
    add(tr("Up"), tr("Move the selected cue up"), 1, 0, [this] { moveCue(-1); });
    add(tr("Down"), tr("Move the selected cue down"), 1, 1, [this] { moveCue(1); });
    add(tr("PDF…"), tr("Export the cue list as a PDF for the stage manager"), 1, 2, [this] { exportCues(); });
    layout->addLayout(edit);
    auto *csv = new QHBoxLayout;
    auto *importCsv = new QPushButton(tr("Import CSV…"), page);
    importCsv->setToolTip(tr("Add the cues of a spreadsheet (CSV): number, title, script, note"));
    auto *exportCsv = new QPushButton(tr("Export CSV…"), page);
    exportCsv->setToolTip(tr("Save the cue list as a spreadsheet (CSV) file"));
    for (QPushButton *b : {importCsv, exportCsv}) {
        b->setFocusPolicy(Qt::NoFocus);
        csv->addWidget(b);
    }
    connect(importCsv, &QPushButton::clicked, this, [this] { importCuesCsv(); });
    connect(exportCsv, &QPushButton::clicked, this, [this] { exportCuesCsv(); });
    layout->addLayout(csv);
    refreshCues();
    return page;
}

void MainWindow::refreshCues()
{
    if (!m_cueList)
        return;
    const int row = m_cueList->currentRow();
    const int cursor = m_player.cueCursor();
    const int last = m_player.lastCue();
    const QVector<Cue> &cues = m_library.cues;
    {
        const QSignalBlocker blocker(m_cueList);
        m_cueList->clear();
        for (int i = 0; i < cues.size(); ++i) {
            QString text = cues[i].label();
            if (text.isEmpty())
                text = tr("(no title)");
            if (cues[i].follow != CueFollow::None)
                text += QStringLiteral("  ↪");
            auto *item = new QListWidgetItem((i == cursor ? QStringLiteral("▶ ") : QStringLiteral("    ")) + text,
                                             m_cueList);
            if (i == cursor) {
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
            }
            if (i == last)
                item->setForeground(QColor(0x7c, 0xf0, 0x9a));
        }
        m_cueList->setCurrentRow(std::clamp(row, 0, std::max(0, static_cast<int>(cues.size()) - 1)));
    }
    m_cueCurrent->setText(last >= 0 && last < cues.size() ? tr("Now: %1").arg(cues[last].label()) : tr("Nothing played yet"));
    if (cursor < cues.size()) {
        const Cue &next = cues[cursor];
        QString text = tr("Next: %1").arg(next.label());
        if (!next.script.isEmpty())
            text += QStringLiteral("\n") + tr("Script: %1").arg(next.script);
        if (!next.note.isEmpty())
            text += QStringLiteral("\n") + next.note;
        if (m_player.isFollowPending())
            text += QStringLiteral("\n") + tr("It starts by itself.");
        m_cueNext->setText(text);
    } else {
        m_cueNext->setText(cues.isEmpty() ? tr("No cue yet: use Add.") : tr("End of the cue list"));
    }
    m_goButton->setEnabled(cursor < cues.size());
    m_undoGoButton->setEnabled(m_player.canUndoGo());
    if (m_goShortcut)
        m_goShortcut->setEnabled(cuesAvailable());
    if (m_undoShortcut)
        m_undoShortcut->setEnabled(cuesAvailable());
}

void MainWindow::cueGo()
{
    if (!featureOn(feature::kCues))
        return;
    m_player.go();
}

void MainWindow::cueUndo()
{
    if (featureOn(feature::kCues) && m_player.undoGo())
        showMessage(tr("GO taken back"), 3000);
}

void MainWindow::cueMove(int step)
{
    if (!featureOn(feature::kCues))
        return;
    m_player.setCueCursor(m_player.cueCursor() + step);
}

void MainWindow::addCue()
{
    if (refuseIfLocked())
        return;
    Cue cue;
    // The next number: the one of the previous cue, plus one when it is a plain number.
    const int at = m_cueList->currentRow() >= 0 ? m_cueList->currentRow() + 1 : static_cast<int>(m_library.cues.size());
    if (at > 0) {
        const QString previous = m_library.cues[at - 1].number;
        QString digits;
        for (int i = previous.size() - 1; i >= 0 && previous[i].isDigit(); --i)
            digits.prepend(previous[i]);
        if (!digits.isEmpty())
            cue.number = previous.left(previous.size() - digits.size()) + QString::number(digits.toInt() + 1);
    }
    CueDialog dialog(m_library, cue, this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_library.cues.insert(at, dialog.result());
    if (at < m_player.cueCursor())
        m_player.setCueCursor(m_player.cueCursor() + 1);
    else
        refreshCues();
    m_cueList->setCurrentRow(at);
    paletteChanged();
}

void MainWindow::editCue()
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    if (row < 0 || row >= m_library.cues.size())
        return;
    CueDialog dialog(m_library, m_library.cues[row], this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_library.cues[row] = dialog.result();
    refreshCues();
    paletteChanged();
}

void MainWindow::deleteCue()
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    if (row < 0 || row >= m_library.cues.size())
        return;
    if (QMessageBox::question(this, windowTitle(), tr("Delete the cue “%1”?").arg(m_library.cues[row].label()))
        != QMessageBox::Yes)
        return;
    m_library.cues.removeAt(row);
    m_player.setCueCursor(m_player.cueCursor() - (row < m_player.cueCursor() ? 1 : 0));
    refreshCues();
    scheduleSave();
}

void MainWindow::moveCue(int step)
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    const int target = row + step;
    if (row < 0 || target < 0 || target >= m_library.cues.size())
        return;
    std::swap(m_library.cues[row], m_library.cues[target]);
    refreshCues();
    m_cueList->setCurrentRow(target);
    scheduleSave();
}

void MainWindow::exportCues()
{
    if (m_library.cues.isEmpty()) {
        showMessage(tr("There is no cue to export."));
        return;
    }
    const QString title = m_project.fileName.isEmpty() ? tr("Cue list") : QFileInfo(m_project.fileName).completeBaseName();
    QString file = QFileDialog::getSaveFileName(this, tr("Export the cue list"),
                                                QDir(m_settings.lastFolder()).filePath(title + QStringLiteral(".pdf")),
                                                tr("PDF") + QStringLiteral(" (*.pdf)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
        file += QStringLiteral(".pdf");
    if (exportCueListPdf(m_library, title, file))
        showMessage(tr("Cue list exported to %1").arg(QDir::toNativeSeparators(file)));
    else
        QMessageBox::warning(this, windowTitle(), tr("The cue list could not be exported."));
}

void MainWindow::exportCuesCsv()
{
    if (m_library.cues.isEmpty()) {
        showMessage(tr("There is no cue to export."));
        return;
    }
    const QString title = m_project.fileName.isEmpty() ? tr("Cue list") : QFileInfo(m_project.fileName).completeBaseName();
    QString file = QFileDialog::getSaveFileName(this, tr("Export the cue list"),
                                                QDir(m_settings.lastFolder()).filePath(title + QStringLiteral(".csv")),
                                                tr("Spreadsheet") + QStringLiteral(" (*.csv)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive))
        file += QStringLiteral(".csv");
    QFile out(file);
    if (!out.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, windowTitle(), tr("The cue list could not be exported."));
        return;
    }
    // UTF-8 with the mark that makes Excel read the accents correctly.
    out.write("\xEF\xBB\xBF" + cuesToCsv(m_library.cues).toUtf8());
    showMessage(tr("Cue list exported to %1").arg(QDir::toNativeSeparators(file)));
}

void MainWindow::importCuesCsv()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Import cues"), m_settings.lastFolder(),
                                                      tr("Spreadsheet") + QStringLiteral(" (*.csv *.txt);;")
                                                          + tr("All files") + QStringLiteral(" (*)"));
    if (file.isEmpty())
        return;
    QFile in(file);
    QVector<Cue> cues;
    if (!in.open(QIODevice::ReadOnly) || !cuesFromCsv(QString::fromUtf8(in.readAll()), cues)) {
        QMessageBox::warning(this, windowTitle(), tr("No cue could be read from this file."));
        return;
    }
    const CueMergeResult result = mergeCues(m_library.cues, cues);
    refreshCues();
    paletteChanged();
    showMessage(tr("%1 cue(s) added, %2 updated").arg(result.added).arg(result.updated));
}

QWidget *MainWindow::buildGroupsTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *help = new QLabel(tr("A group links buttons, even from other palettes or the hot jingles: pressing one that "
                               "plays starts them all, each after its own delay. Add a button to a group from its "
                               "menu."),
                            page);
    help->setWordWrap(true);
    layout->addWidget(help);
    m_groupList = new QListWidget(page);
    m_groupList->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_groupList, 1);
    auto *actions = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, std::function<void()> action) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, std::move(action));
        actions->addWidget(button, row, column);
    };
    add(tr("Start"), tr("Start the selected group"), 0, 0, [this] {
        if (const QString id = selectedGroup(); !id.isEmpty())
            m_player.startGroup(id);
    });
    add(tr("Stop"), tr("Stop the selected group, with the sounds still waiting"), 0, 1, [this] {
        if (const QString id = selectedGroup(); !id.isEmpty())
            m_player.stopGroup(id);
    });
    add(tr("New"), tr("Create an empty group"), 1, 0, [this] { newGroup(); });
    add(tr("Rename"), tr("Rename the selected group"), 1, 1, [this] { renameGroup(); });
    add(tr("Delete"), tr("Delete the selected group; its buttons stay where they are"), 2, 0, [this] { deleteGroup(); });
    layout->addLayout(actions);
    refreshGroupList();
    return page;
}

QString MainWindow::selectedGroup() const
{
    const QListWidgetItem *item = m_groupList ? m_groupList->currentItem() : nullptr;
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void MainWindow::refreshGroupList()
{
    if (!m_groupList)
        return;
    const QString selected = selectedGroup();
    const QSignalBlocker blocker(m_groupList);
    m_groupList->clear();
    for (const Group &group : std::as_const(m_library.groups)) {
        auto *item = new QListWidgetItem(tr("%1 (%n button(s))", nullptr, m_library.memberCount(group.id)).arg(group.name),
                                         m_groupList);
        item->setData(Qt::UserRole, group.id);
        if (group.id == selected)
            m_groupList->setCurrentItem(item);
    }
}

void MainWindow::newGroup()
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New group"), tr("Name of the new group:"),
                                               QLineEdit::Normal, m_library.uniqueGroupName(tr("Group")), &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    m_library.addGroup(name);
    refreshGroupList();
    scheduleSave();
}

void MainWindow::renameGroup()
{
    if (refuseIfLocked())
        return;
    const QString id = selectedGroup();
    const int index = m_library.indexOfGroup(id);
    if (index < 0)
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename the group"), tr("New name:"), QLineEdit::Normal,
                                               m_library.groups[index].name, &ok);
    if (!ok || name.trimmed().isEmpty())
        return;
    m_library.groups[index].name.clear(); // so that its own name does not count as taken
    m_library.groups[index].name = m_library.uniqueGroupName(name);
    paletteChanged();
}

void MainWindow::deleteGroup()
{
    if (refuseIfLocked())
        return;
    const QString id = selectedGroup();
    const Group *group = m_library.findGroup(id);
    if (!group)
        return;
    if (QMessageBox::question(this, windowTitle(), tr("Delete the group “%1”? Its buttons are kept.").arg(group->name))
        != QMessageBox::Yes)
        return;
    m_player.stopGroup(id);
    m_library.removeGroup(id);
    paletteChanged();
}

void MainWindow::editStart(int slot)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    const double duration = m_player.slotInfo(slot).duration;
    bool ok = false;
    const double value = QInputDialog::getDouble(
        this, tr("Start position"),
        tr("Start “%1” after this many seconds (loops also come back here):").arg(jingle.caption()),
        jingle.startSeconds, 0.0, duration > 0.0 ? std::max(0.0, duration - 0.1) : 3600.0, 2, &ok,
        Qt::WindowFlags(), 0.1);
    if (!ok)
        return;
    jingleAt(slot).startSeconds = value;
    paletteChanged();
}

void MainWindow::editEnd(int slot)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    const double duration = m_player.slotInfo(slot).duration;
    bool ok = false;
    const double value = QInputDialog::getDouble(
        this, tr("End position"),
        tr("Stop “%1” at this many seconds from the beginning of the file (0: play to the end):")
            .arg(jingle.caption()),
        jingle.endSeconds, 0.0, duration > 0.0 ? duration : 3600.0, 2, &ok, Qt::WindowFlags(), 0.1);
    if (!ok)
        return;
    if (value > 0.0 && value <= jingleAt(slot).startSeconds) {
        showMessage(tr("The end position must come after the start position."));
        return;
    }
    jingleAt(slot).endSeconds = value;
    paletteChanged();
}

void MainWindow::editOffset(int slot)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    const double length = m_player.slotInfo(slot).duration - jingle.startSeconds;
    bool ok = false;
    const double value = QInputDialog::getDouble(
        this, tr("Offset"),
        tr("Start “%1” this many seconds after its start position the first time (0: no offset). Loops still go "
           "back to the start position:")
            .arg(jingle.caption()),
        jingle.offsetSeconds, 0.0, length > 0.0 ? length : 3600.0, 2, &ok, Qt::WindowFlags(), 0.1);
    if (!ok)
        return;
    jingleAt(slot).offsetSeconds = value;
    paletteChanged();
}

void MainWindow::toggleNormalize(int slot)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    jingle.normalize = !jingle.normalize;
    paletteChanged();
}

void MainWindow::normalizePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    Palette &palette = currentPalette();
    bool all = true;
    bool any = false;
    for (const Jingle &jingle : std::as_const(palette.jingles)) {
        if (jingle.isEmpty())
            continue;
        any = true;
        all = all && jingle.normalize;
    }
    if (!any)
        return;
    for (Jingle &jingle : palette.jingles) {
        if (!jingle.isEmpty())
            jingle.normalize = !all;
    }
    m_analysisSkipped.clear(); // the user asked again: try the failed files once more
    paletteChanged();
}

void MainWindow::requestLoudness()
{
    auto scan = [this](const Palette &palette) {
        for (const Jingle &jingle : palette.jingles) {
            if (!jingle.normalize || jingle.hasLoudness() || jingle.path.isEmpty()
                || m_analysisSkipped.contains(jingle.path) || Decoder::isUrl(jingle.path.toStdString()))
                continue;
            if (QFileInfo(jingle.path).isFile())
                m_analysis.request(jingle.path);
        }
    };
    for (const Palette &palette : std::as_const(m_library.palettes))
        scan(palette);
    scan(m_library.hot);
}

void MainWindow::analysisFinished(const QString &path, bool ok)
{
    const AnalysisQueue::Result result = ok ? m_analysis.cached(path) : AnalysisQueue::Result();
    if (!result || result->loudness <= -70.0) {
        m_analysisSkipped.insert(path);
        if (!result) {
            log::warning(QStringLiteral("Could not measure the loudness of %1").arg(path));
            showMessage(tr("Could not measure the loudness of %1").arg(QFileInfo(path).fileName()));
        } else
            showMessage(tr("%1 is silent: its level is left unchanged").arg(QFileInfo(path).fileName()));
        return;
    }
    auto apply = [&](Palette &palette) {
        for (Jingle &jingle : palette.jingles) {
            if (jingle.path == path)
                jingle.setLoudness(result->loudness);
        }
    };
    for (Palette &palette : m_library.palettes)
        apply(palette);
    apply(m_library.hot);
    paletteChanged();
}

void MainWindow::editLabel(int slot)
{
    if (refuseIfLocked())
        return;
    Jingle &jingle = jingleAt(slot);
    bool ok = false;
    const QString label = QInputDialog::getText(this, tr("Label"),
                                                tr("Text shown on the button (leave empty to show the file name):"),
                                                QLineEdit::Normal, jingle.label, &ok);
    if (!ok)
        return;
    jingleAt(slot).label = label.trimmed();
    paletteChanged();
}

void MainWindow::setColor(int slot, const QString &color)
{
    if (refuseIfLocked())
        return;
    jingleAt(slot).color = color;
    paletteChanged();
}

void MainWindow::toggleLoop(int slot)
{
    if (refuseIfLocked())
        return;
    if (refuseIfOnAir(slot))
        return;
    jingleAt(slot).loop = !jingleAt(slot).loop;
    paletteChanged();
}

void MainWindow::setPlayMode(int slot, PlayMode mode)
{
    if (refuseIfLocked())
        return;
    jingleAt(slot).mode = mode;
    paletteChanged();
}

void MainWindow::toggleNoStop(int slot)
{
    if (refuseIfLocked())
        return;
    jingleAt(slot).noStop = !jingleAt(slot).noStop;
    paletteChanged();
}

void MainWindow::clearSlot(int slot)
{
    if (refuseIfLocked())
        return;
    if (refuseIfOnAir(slot))
        return;
    jingleAt(slot) = Jingle();
    paletteChanged();
}

void MainWindow::dropButton(int from, int to, bool copy)
{
    if (refuseIfLocked())
        return;
    if (from == to || !(Player::isHotSlot(from) || (from >= 0 && from < currentPalette().size())))
        return;
    if (refuseIfOnAir(to) || (!copy && refuseIfOnAir(from)))
        return;
    Jingle &source = jingleAt(from);
    Jingle &target = jingleAt(to);
    if (copy) {
        if (source == target)
            return;
        if (!target.isEmpty()
            && QMessageBox::question(this, windowTitle(),
                                     tr("Replace “%1” on this button with “%2”?").arg(target.caption(),
                                                                                    source.caption()))
                   != QMessageBox::Yes)
            return;
        target = source;
        target.forgetIdentity();
    } else {
        // The target takes the place of the moved button.
        std::swap(source, target);
    }
    paletteChanged();
}

int MainWindow::slotUnderCursor() const
{
    for (const JingleButton *button : m_buttons) {
        if (button->underMouse())
            return button->slot();
    }
    for (const JingleButton *button : m_hotButtons) {
        if (button->isVisible() && button->underMouse())
            return button->slot();
    }
    return -1;
}

void MainWindow::copySlot(int slot)
{
    if (slot < 0)
        return;
    if (jingleAt(slot).isEmpty()) {
        showMessage(tr("Nothing to copy: button %1 is empty.").arg(slot + 1));
        return;
    }
    m_clipboard = jingleAt(slot);
    m_clipboard.forgetIdentity(); // a copy is a new button, not another member
    showMessage(tr("“%1” copied.").arg(m_clipboard.caption()));
}

void MainWindow::pasteSlot(int slot)
{
    if (refuseIfLocked())
        return;
    if (slot < 0)
        return;
    if (m_clipboard.isEmpty()) {
        showMessage(tr("Nothing to paste: copy a button first."));
        return;
    }
    if (refuseIfOnAir(slot))
        return;
    const Jingle &target = jingleAt(slot);
    if (target == m_clipboard)
        return;
    if (!target.isEmpty()
        && QMessageBox::question(this, windowTitle(),
                                 tr("Replace “%1” on this button with “%2”?").arg(target.caption(),
                                                                                m_clipboard.caption()))
               != QMessageBox::Yes)
        return;
    jingleAt(slot) = m_clipboard;
    paletteChanged();
}

void MainWindow::pasteSettings(int slot)
{
    if (refuseIfLocked())
        return;
    if (slot < 0)
        return;
    if (m_clipboard.isEmpty()) {
        showMessage(tr("Nothing to paste: copy a button first."));
        return;
    }
    if (jingleAt(slot).isEmpty()) {
        showMessage(tr("Button %1 is empty: there is no sound to apply the settings to.").arg(slot + 1));
        return;
    }
    if (refuseIfOnAir(slot))
        return;
    Jingle &target = jingleAt(slot);
    target.copySettingsFrom(m_clipboard);
    paletteChanged();
}

void MainWindow::useForAnnounce(int slot)
{
    if (refuseIfLocked())
        return;
    const Jingle &jingle = jingleAt(slot);
    if (jingle.isEmpty())
        return;
    m_announceJingleData = jingle;
    m_announceJingleData.loop = false;
    announceSettingsEdited();
    showMessage(tr("“%1” will play after the time signal.").arg(jingle.caption()));
}

// ---------------------------------------------------------------------------
// Time announce and stream

void MainWindow::loadAnnounceSettings()
{
    const QSignalBlocker a(m_announceTime);
    const QSignalBlocker b(m_announceDelay);
    const QSignalBlocker c(m_announceEveryHour);
    const QSignalBlocker d(m_announceFadeStream);
    m_announceTime->setTime(QTime(0, m_settings.announceMinute(), m_settings.announceSecond()));
    m_announceDelay->setValue(m_settings.announceDelay());
    m_announceEveryHour->setChecked(m_settings.announceEveryHour());
    m_announceFadeStream->setChecked(m_settings.announceFadeStream());
    m_announceSignalPath = m_settings.announceSignal();
    m_announceJingleData = Jingle();
    m_announceJingleData.path = m_settings.announceJingle();
    m_announceJingleData.gainDb = m_settings.announceJingleGain();
    announceSettingsEdited();
}

void MainWindow::announceSettingsEdited()
{
    Player::AnnounceSettings settings;
    settings.minute = m_announceTime->time().minute();
    settings.second = m_announceTime->time().second();
    settings.jingleDelay = m_announceDelay->value();
    settings.signalPath = m_announceSignalPath.isEmpty() ? Settings::builtinTimeSignal() : m_announceSignalPath;
    settings.jingle = m_announceJingleData;
    settings.everyHour = m_announceEveryHour->isChecked();
    settings.fadeStream = m_announceFadeStream->isChecked();
    m_player.setAnnounceSettings(settings);
    m_settings.setAnnounce(settings.minute, settings.second, settings.jingleDelay, m_announceSignalPath,
                           m_announceJingleData.path, m_announceJingleData.gainDb, settings.everyHour,
                           settings.fadeStream);

    m_announceSignal->setText(m_announceSignalPath.isEmpty() ? tr("Built-in pips")
                                                             : QFileInfo(m_announceSignalPath).fileName());
    m_announceJingle->setText(m_announceJingleData.isEmpty() ? tr("None") : m_announceJingleData.caption());
    updateAnnounceWidgets();
}

void MainWindow::updateAnnounceWidgets()
{
    const Player::AnnounceState state = m_player.announceState();
    const QSignalBlocker blocker(m_announceArm);
    m_announceArm->setChecked(state != Player::AnnounceState::Off);
    switch (state) {
    case Player::AnnounceState::Off:
        m_announceArm->setText(tr("Time announce"));
        break;
    case Player::AnnounceState::Armed:
        m_announceArm->setText(tr("Ready for %1").arg(m_player.nextAnnounce().time().toString(QStringLiteral("HH:mm:ss"))));
        break;
    case Player::AnnounceState::Signal:
    case Player::AnnounceState::Jingle:
        m_announceArm->setText(tr("Time signal on air"));
        break;
    }
}

void MainWindow::toggleStream(bool on)
{
    if (!on) {
        m_player.stopStream();
        return;
    }
    const QString url = m_streamUrl->currentText().trimmed();
    if (url.isEmpty() || !url.contains(QLatin1String("://"))) {
        showMessage(tr("Enter the address of the stream, for example http://example.org:8000/live"));
        const QSignalBlocker blocker(m_streamPlay);
        m_streamPlay->setChecked(false);
        return;
    }
    m_player.playStream(url);
    m_settings.addStreamUrl(url);
    const QSignalBlocker blocker(m_streamUrl);
    m_streamUrl->clear();
    m_streamUrl->addItems(m_settings.streamHistory());
    m_streamUrl->setCurrentText(url);
}

// ---------------------------------------------------------------------------
// Settings

bool MainWindow::featureOn(const QString &id) const
{
    return m_settings.featureEnabled(id);
}

bool MainWindow::cuesAvailable() const
{
    return featureOn(feature::kCues) && !m_library.cues.isEmpty();
}

QMap<QString, QString> MainWindow::featureNotes() const
{
    QMap<QString, QString> notes;
    if (!m_library.cues.isEmpty())
        notes.insert(feature::kCues, tr("The project holds %1 cues; they are kept.").arg(m_library.cues.size()));
    if (!m_library.groups.isEmpty())
        notes.insert(feature::kGroups, tr("The project holds %1 groups; they are kept and still work.").arg(m_library.groups.size()));
    int hot = 0;
    for (const Jingle &jingle : m_library.hot.jingles)
        hot += jingle.isEmpty() ? 0 : 1;
    if (hot > 0)
        notes.insert(feature::kHot, tr("The project holds %1 hot jingles; they are kept.").arg(hot));
    return notes;
}

void MainWindow::applyFeatures()
{
    // The side tabs keep their place (their index is saved and used by the keys): they are hidden.
    constexpr int kTimeTab = 1, kStreamTab = 2, kGroupsTab = 4, kCuesTab = 5;
    m_tabs->setTabVisible(kTimeTab, featureOn(feature::kTime));
    m_tabs->setTabVisible(kStreamTab, featureOn(feature::kStream));
    m_tabs->setTabVisible(kGroupsTab, featureOn(feature::kGroups));
    m_tabs->setTabVisible(kCuesTab, featureOn(feature::kCues));
    if (!m_tabs->isTabVisible(m_tabs->currentIndex()))
        m_tabs->setCurrentIndex(0);
    if (!featureOn(feature::kTime))
        m_announceArm->setChecked(false);
    if (!featureOn(feature::kStream) && m_streamPlay->isChecked())
        m_streamPlay->setChecked(false);
    applyHotRows();
    if (m_goShortcut)
        m_goShortcut->setEnabled(cuesAvailable());
    if (m_undoShortcut)
        m_undoShortcut->setEnabled(cuesAvailable());
    if (m_midiButton)
        m_midiButton->setVisible(featureOn(feature::kMidi));
    if (!featureOn(feature::kShow) && m_showMode)
        setShowMode(false); // never leave the editing locked with no way to unlock it
    m_showModeButton->setVisible(featureOn(feature::kShow));
#ifdef OJP_HAVE_MIDI
    if (m_midi) {
        if (!featureOn(feature::kMidi))
            m_midi->close();
        else if (m_midi->portName().isEmpty())
            m_midi->open(m_settings.midiPort());
    }
#endif
}

void MainWindow::askAboutFeatures()
{
    if (m_settings.featuresAsked())
        return;
    m_settings.setFeaturesAsked(true);
    // Someone who already uses the program keeps everything and is not asked.
    if (QFileInfo::exists(Settings::libraryFile()) || !m_settings.lastProject().isEmpty())
        return;
    QMessageBox box(QMessageBox::Question, windowTitle(),
                    tr("Which parts of the program do you want to see?\n\nYou can change this at any time in "
                       "Settings, in the Features tab."),
                    QMessageBox::NoButton, this);
    QPushButton *all = box.addButton(tr("Show everything"), QMessageBox::AcceptRole);
    QPushButton *choose = box.addButton(tr("I choose the features"), QMessageBox::ActionRole);
    box.setDefaultButton(all);
    box.exec();
    if (box.clickedButton() != choose)
        return;
    QMap<QString, bool> current;
    for (const QString &id : feature::all())
        current.insert(id, featureOn(id));
    FeaturesDialog dialog(current, featureNotes(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const QMap<QString, bool> chosen = dialog.values();
    for (auto it = chosen.cbegin(); it != chosen.cend(); ++it)
        m_settings.setFeatureEnabled(it.key(), it.value());
    applyFeatures();
}

void MainWindow::applySettings()
{
    m_timeFormat = m_settings.timeFormat();
    m_dateFormat = m_settings.dateFormat();
    m_warningSeconds = m_settings.remainingWarning();
    m_warningColor = m_settings.warningColor();
    m_player.setFadeMilliseconds(m_settings.fadeMilliseconds());
    m_player.setNormalizeTarget(m_settings.normalizeTarget());
    m_preloadPaths.clear(); // the memory limit may have changed: look again
    startPreload();
    if (m_goShortcut)
        m_goShortcut->setKey(QKeySequence(m_settings.cueGoKey()));
    if (m_undoShortcut)
        m_undoShortcut->setKey(QKeySequence(m_settings.cueUndoKey()));
    const JingleButton::Appearance appearance = m_settings.buttonAppearance();
    for (JingleButton *button : m_buttons)
        button->setAppearance(appearance);
    for (JingleButton *button : m_hotButtons)
        button->setAppearance(appearance);
    applyFeatures();
    const bool onTop = m_settings.alwaysOnTop();
    if (onTop != bool(windowFlags() & Qt::WindowStaysOnTopHint)) {
        const bool visible = isVisible();
        setWindowFlag(Qt::WindowStaysOnTopHint, onTop);
        if (visible)
            show();
    }
}

// The side panel sits on the right of the buttons, or on their left if the user prefers.
void MainWindow::applySidePanelPosition()
{
    m_middle->removeWidget(m_tabs);
    m_middle->insertWidget(m_settings.sidePanelLeft() ? 0 : m_middle->count(), m_tabs);
}

void MainWindow::openSettings()
{
    if (refuseIfLocked())
        return;
    SettingsDialog dialog(m_settings, featureNotes(), this);
    const QString previousDevice = m_settings.outputDevice();
    const QString previousAux = m_settings.auxDevice();
    if (dialog.exec() != QDialog::Accepted)
        return;
    dialog.apply();
    m_player.setAuxLevel(m_settings.auxLevel());
    if (m_settings.outputDevice() != previousDevice) {
        QString message;
        m_player.startAux(m_settings.auxDevice()); // reopened together with the main device
        if (!m_player.startAudio(m_settings.outputDevice(), &message))
            QMessageBox::warning(this, windowTitle(), message);
    } else if (m_settings.auxDevice() != previousAux) {
        QString message;
        if (!m_player.startAux(m_settings.auxDevice(), &message))
            QMessageBox::warning(this, windowTitle(), message);
    }
    applySettings();
    log::setDetailed(m_settings.detailedLog());
    applySidePanelPosition();
    if (theme::schemeName(theme::schemeFromName(m_settings.colourScheme())) != m_appliedScheme) {
        m_appliedScheme = m_settings.colourScheme();
        theme::apply(*qApp, theme::schemeFromName(m_appliedScheme));
        for (QWidget *widget : QApplication::allWidgets())
            widget->update();
    }
    if (dialog.languageChanged())
        QMessageBox::information(this, windowTitle(), tr("The new language will be used after a restart."));
}

void MainWindow::setupMidi()
{
#ifdef OJP_HAVE_MIDI
    m_midi = new MidiInput(this);
    if (!featureOn(feature::kMidi))
        return; // the port is opened when the part is shown again, see applyFeatures()
    m_midiMap.fromJson(m_settings.midiBindings());
    m_midiProgramChange = m_settings.midiProgramChange();
    connect(m_midi, &MidiInput::messageReceived, this, &MainWindow::onMidiMessage);
    QString error;
    if (!m_midi->open(m_settings.midiPort(), &error)) {
        log::warning(QStringLiteral("MIDI: %1").arg(error));
        showMessage(error, 15000);
    } else if (!m_midi->portName().isEmpty()) {
        log::info(QStringLiteral("MIDI input: \"%1\"").arg(m_midi->portName()));
    }
#endif
}

void MainWindow::openMidiSettings()
{
    if (refuseIfLocked())
        return;
#ifdef OJP_HAVE_MIDI
    const QString previousPort = m_midi->portName().isEmpty() ? m_settings.midiPort() : m_midi->portName();
    m_midiDialogOpen = true;
    int buttonCount = 0;
    for (const Palette &palette : m_library.palettes)
        buttonCount = std::max(buttonCount, palette.size());
    MidiDialog dialog(*m_midi, m_midiMap, m_midiProgramChange, buttonCount, this);
    const bool accepted = dialog.exec() == QDialog::Accepted;
    m_midiDialogOpen = false;
    if (!accepted) {
        if (m_midi->portName() != previousPort)
            m_midi->open(previousPort);
        return;
    }
    m_midiMap = dialog.map();
    m_midiProgramChange = dialog.programChangesPalette();
    m_settings.setMidiPort(m_midi->portName());
    m_settings.setMidiBindings(m_midiMap.toJson());
    m_settings.setMidiProgramChange(m_midiProgramChange);
#endif
}

void MainWindow::onMidiMessage(const MidiMessage &message)
{
    if (m_midiDialogOpen || !featureOn(feature::kMidi))
        return;
    if (message.kind == MidiMessage::Kind::Program) {
        if (m_midiProgramChange && message.number < m_library.palettes.size())
            selectPalette(message.number);
        return;
    }
    const QString action = m_midiMap.actionFor(message);
    if (action.isEmpty())
        return;
    int slot = -1;
    if (action.startsWith(QLatin1String("button:")))
        slot = action.mid(7).toInt() - 1;
    else if (action.startsWith(QLatin1String("hot:")))
        slot = Player::kFirstHotSlot + action.mid(4).toInt() - 1;
    if (slot >= 0) {
        if (message.pressed)
            onButtonPressed(slot);
        else
            onButtonReleased(slot);
        return;
    }
    if (!message.pressed)
        return;
    if (action == QLatin1String("stop-all")) {
        m_player.stopAll();
        setMode(Mode::Normal);
    } else if (action == QLatin1String("next-palette")) {
        stepPalette(1);
    } else if (action == QLatin1String("previous-palette")) {
        stepPalette(-1);
    } else if (action == QLatin1String("auto-mix")) {
        m_autoMix->toggle();
    } else if (action == QLatin1String("auto-repeat")) {
        m_autoRepeat->toggle();
    } else if (action == QLatin1String("touch-play")) {
        m_touch->toggle();
    } else if (action == QLatin1String("assign")) {
        m_assign->toggle();
    } else if (action == QLatin1String("time-announce")) {
        if (featureOn(feature::kTime))
            m_announceArm->toggle();
    } else if (action == QLatin1String("cue-go")) {
        cueGo();
    } else if (action == QLatin1String("cue-undo")) {
        cueUndo();
    } else if (action == QLatin1String("cue-back")) {
        cueMove(-1);
    } else if (action == QLatin1String("cue-forward")) {
        cueMove(1);
    } else if (action == QLatin1String("fade-all")) {
        m_player.fadeAll(m_settings.fadeAllSeconds());
    }
}

bool MainWindow::refuseIfLocked()
{
    if (!m_showMode)
        return false;
    showMessage(tr("Show mode: editing is locked."), 3000);
    return true;
}

void MainWindow::setShowMode(bool on)
{
    on = on && featureOn(feature::kShow);
    m_showMode = on;
    m_settings.setShowMode(on);
    if (on)
        setMode(Mode::Normal);
    m_assign->setEnabled(!on);
    updateUndoButtons();
    for (JingleButton *button : m_buttons)
        button->setEditingLocked(on);
    for (JingleButton *button : m_hotButtons)
        button->setEditingLocked(on);
    m_showModeButton->setText(on ? tr("Show mode: ON") : tr("Show mode"));
    m_showModeButton->setStyleSheet(on ? QStringLiteral("QPushButton { background: #b3261e; color: white; "
                                                         "font-weight: bold; }")
                                       : QString());
    m_showModeButton->setToolTip(on ? (m_settings.showCodeHash().isEmpty()
                                           ? tr("Editing is locked. Hold this button for two seconds to unlock.")
                                           : tr("Editing is locked. Click to enter the code and unlock."))
                                    : tr("Lock every editing action: only playing remains possible"));
    showMessage(on ? tr("Show mode: editing is locked.") : tr("Editing unlocked."), 4000);
}

void MainWindow::showModeButtonPressed()
{
    if (!m_showMode) {
        setShowMode(true);
        return;
    }
    if (m_settings.showCodeHash().isEmpty())
        m_unlockTimer.start(2000); // a long press unlocks
}

void MainWindow::showModeButtonReleased()
{
    const bool wasTiming = m_unlockTimer.isActive();
    m_unlockTimer.stop();
    if (!m_showMode || m_settings.showCodeHash().isEmpty()) {
        if (wasTiming)
            showMessage(tr("Hold the button for two seconds to unlock."), 4000);
        return;
    }
    bool ok = false;
    const QString code = QInputDialog::getText(this, tr("Show mode"), tr("Code to unlock editing:"),
                                               QLineEdit::Password, QString(), &ok);
    if (ok && Settings::hashCode(code) == m_settings.showCodeHash())
        setShowMode(false);
    else if (ok)
        showMessage(tr("Wrong code."), 4000);
}

void MainWindow::showAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

// ---------------------------------------------------------------------------

void MainWindow::showMessage(const QString &text, int timeoutMs)
{
    statusBar()->showMessage(text, timeoutMs);
}

void MainWindow::onTick()
{
    if (m_current < 0)
        return;
    const bool blink = (QTime::currentTime().msec() / 250) % 2 == 0;
    updateButtons(blink);
    updateDisplay(blink);

    float left = 0.0f;
    float right = 0.0f;
    m_player.takeMasterPeak(left, right);
    m_vu->addPeaks(left, right);
}

void MainWindow::updateButtons(bool blink)
{
    QColor modeColor;
    if (m_mode == Mode::Assign)
        modeColor = theme::kModeAssign;
    else if (m_mode == Mode::PickAnnounceJingle)
        modeColor = theme::kModeAnnounce;

    const Palette &palette = currentPalette();
    for (int index = 0; index < palette.size() + visibleHotSlots(); ++index) {
        const int slot = index < palette.size() ? index : Player::kFirstHotSlot + index - palette.size();
        buttonAt(slot)->setView(buttonView(slot, blink, modeColor));
    }
}

JingleButton::View MainWindow::buttonView(int slot, bool blink, const QColor &modeColor)
{
    const Jingle &jingle = jingleAt(slot);
    const Player::SlotInfo info = m_player.slotInfo(slot);
    JingleButton::View view;
    view.caption = jingle.caption();
    view.color = jingle.color.isEmpty() ? QColor() : QColor(jingle.color);
    view.state = info.state;
    view.position = info.position;
    view.duration = info.duration;
    view.start = info.start;
    view.end = info.end;
    view.remaining = info.remaining;
    view.length = info.length;
    view.fadingOut = info.fadingOut;
    view.loop = jingle.loop;
    view.customGain = jingle.gainDb != 0.0;
    view.gainDb = jingle.gainDb;
    view.effects = !jingle.effects.isNeutral();
    view.duck = jingle.duck;
    view.normalized = jingle.normalize;
    if (!jingle.groupId.isEmpty()) {
        if (const Group *group = m_library.findGroup(jingle.groupId))
            view.groupName = group->name;
    }
    view.noStop = jingle.noStop;
    view.mode = jingle.mode;
    switch (jingle.mode) {
    case PlayMode::Global:
        break;
    case PlayMode::Normal:
        view.modeBadge = tr("STOP");
        break;
    case PlayMode::AutoRepeat:
        view.modeBadge = tr("REP");
        break;
    case PlayMode::Touch:
        view.modeBadge = tr("HOLD");
        break;
    }
    view.blinkOn = blink && info.state == Player::SlotState::Paused; // only a paused button blinks
    view.warning = info.state == Player::SlotState::Playing && !jingle.loop && m_warningSeconds > 0
                   && info.duration > 0.0 && info.remaining < m_warningSeconds && !info.fadingOut;
    if (m_mode == Mode::Assign || (m_mode == Mode::PickAnnounceJingle && !jingle.isEmpty()))
        view.modeColor = modeColor;
    if (!jingle.isEmpty()) {
        view.toolTip = QDir::toNativeSeparators(jingle.path);
        if (!info.error.isEmpty())
            view.toolTip += QLatin1Char('\n') + info.error;
    }
    return view;
}

void MainWindow::updateDisplay(bool blink)
{
    const QDateTime now = QDateTime::currentDateTime();
    const Player::DisplayInfo info = m_player.displayInfo();
    DisplayPanel::View view;
    view.palette = currentPalette().name;
    view.title = info.title;
    view.active = info.active;
    view.looping = info.looping;
    view.remaining = info.remaining;
    view.duration = info.duration;
    view.playing = info.playing;
    if (const auto &cues = m_library.cues; featureOn(feature::kCues) && !cues.isEmpty()) {
        const int cursor = m_player.cueCursor();
        view.nextCue = cursor >= 0 && cursor < cues.size() ? tr("GO: %1").arg(cues.at(cursor).label()) : tr("End of the cue list");
    }
    if (m_settings.showSpectrum())
        updateSpectrum(view);
    view.warning = info.active && !info.looping && info.duration > 0.0 && m_warningSeconds > 0
                   && info.remaining < m_warningSeconds && blink;
    view.warningColor = m_warningColor;
    view.clock = QLocale().toString(now.time(), m_timeFormat);
    view.date = QLocale().toString(now.date(), m_dateFormat);
    view.week = tr("Week %1").arg(now.date().weekNumber());

    switch (m_player.announceState()) {
    case Player::AnnounceState::Off:
        break;
    case Player::AnnounceState::Armed:
        view.announce = tr("Time signal at %1").arg(m_player.nextAnnounce().time().toString(QStringLiteral("HH:mm:ss")));
        break;
    default:
        view.announce = tr("Time signal on air");
        break;
    }

    updateStream(view);
    m_display->setView(view);
}

void MainWindow::updateSpectrum(DisplayPanel::View &view)
{
    std::array<float, Spectrum::kSize> recent;
    m_player.recentOutput(recent.data(), Spectrum::kSize);
    m_spectrum.analyse(recent.data(), m_spectrumLevels);
    const int bands = m_spectrum.bands();
    if (m_bandShown.size() != bands) {
        m_bandShown.fill(0.0f, bands);
        m_bandPeaks.fill(0.0f, bands);
    }
    for (int b = 0; b < bands; ++b) {
        // Quick to rise, slower to fall; the peak mark falls slowest. Rounded to 1/48 (one block
        // of the display) so that the panel is only redrawn when a bar really moves.
        const float level = m_spectrumLevels[static_cast<size_t>(b)];
        float &shown = m_bandShown[b];
        shown = level > shown ? level : std::max(level, shown * 0.84f - 0.004f);
        float &peak = m_bandPeaks[b];
        peak = shown > peak ? shown : std::max(shown, peak - 0.014f);
    }
    view.bands.resize(bands);
    view.peaks.resize(bands);
    for (int b = 0; b < bands; ++b) {
        view.bands[b] = std::round(m_bandShown[b] * 48.0f) / 48.0f;
        view.peaks[b] = std::round(m_bandPeaks[b] * 48.0f) / 48.0f;
    }
}

void MainWindow::updateStream(DisplayPanel::View &view)
{
    QString streamText;
    switch (m_player.streamState()) {
    case Player::StreamState::Stopped:
        streamText = m_player.streamError().isEmpty() ? tr("Not connected") : m_player.streamError();
        if (m_streamPlay->isChecked()) {
            const QSignalBlocker blocker(m_streamPlay);
            m_streamPlay->setChecked(false);
        }
        break;
    case Player::StreamState::Connecting:
        streamText = tr("Connecting…");
        view.stream = tr("Stream: connecting…");
        break;
    case Player::StreamState::Playing:
        streamText = tr("Playing");
        view.stream = tr("Stream on air");
        break;
    case Player::StreamState::Error:
        streamText = tr("Connection failed: %1").arg(m_player.streamError());
        view.stream = tr("Stream error");
        break;
    }
    if (m_streamStatus->text() != streamText)
        m_streamStatus->setText(streamText);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    bool onAir = false;
    for (int slot = 0; slot < currentPalette().size(); ++slot)
        onAir = onAir || m_player.isSlotActive(slot);
    onAir = onAir || m_player.streamState() == Player::StreamState::Playing;
    if (onAir
        && QMessageBox::question(this, windowTitle(), tr("Sound is on air. Quit anyway?")) != QMessageBox::Yes) {
        event->ignore();
        return;
    }
    saveLibrary();
    m_settings.setWindowGeometry(saveGeometry());
    EventLog::log(QStringLiteral("Session ended normally"));
    Session::end();
    event->accept();
}

} // namespace ojp
