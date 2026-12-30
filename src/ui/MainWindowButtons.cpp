// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "audio/Decoder.h"
#include "DisplayPanel.h"
#include "DuckingDialog.h"
#include "SoundListDialog.h"
#include "EffectsDialog.h"
#include "Features.h"
#include "MainWindowSupport.h"
#include "Settings.h"
#include "Theme.h"
#include "VuMeter.h"
#include "WaveformDialog.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QAction>
#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace ojp {

using namespace window_support;

namespace {
// Never on air instead: that is what pre-listening is meant to avoid.
QString noPreListenText()
{
    return QCoreApplication::translate("ojp::MainWindow",
                                       "Choose the sound card of the headphones first: Settings, Outputs tab, last line.");
}
} // namespace

void MainWindow::setMode(Mode mode)
{
    if (m_showMode && mode != Mode::Normal && mode != Mode::PreListen)
        mode = Mode::Normal;
    const bool refused = mode == Mode::PreListen && !m_player.canPreListen();
    if (refused)
        mode = Mode::Normal;
    if (m_mode == Mode::PreListen && mode != Mode::PreListen)
        m_player.stopPreListen();
    m_mode = mode;
    {
        const QSignalBlocker c(m_preListen);
        m_preListen->setChecked(mode == Mode::PreListen);
    }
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
    else if (mode == Mode::PreListen)
        showMessage(tr("Pre-listen: the buttons play in the headphones only."), 0);
    else if (refused)
        showMessage(noPreListenText(), 10000);
    else
        statusBar()->clearMessage();
    onTick();
}

void MainWindow::preListen(int slot)
{
    if (!m_player.canPreListen()) {
        showMessage(noPreListenText(), 10000);
        return;
    }
    if (!m_player.isOutputReady(Engine::kPreListen))
        showMessage(tr("The headphones are not connected: nothing will be heard."));
    m_player.togglePreListen(slot);
}

// The Play / Stop of the editors: a sound that is heard is stopped, whether it is on air or
// in the headphones; a silent one is listened to, in the headphones when there are some.
void MainWindow::auditionToggle(int slot)
{
    if (m_player.isPreListening(slot)) {
        m_player.stopPreListen();
        return;
    }
    const Player::SlotInfo info = m_player.slotInfo(slot);
    if (info.state == Player::SlotState::Playing && !info.fadingOut) {
        m_player.stopSlot(slot);
        return;
    }
    if (featureOn(feature::kOutputs) && m_player.canPreListen())
        preListen(slot);
    else
        m_player.press(slot);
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
    if (m_mode == Mode::PreListen) {
        preListen(slot);
        return;
    }
    m_player.press(slot);
}

void MainWindow::onButtonReleased(int slot)
{
    if (m_mode != Mode::PreListen)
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
        QAction *list = menu.addAction(tr("Several sounds…"), this, [this, slot] { editSoundList(slot); });
        list->setCheckable(true);
        list->setChecked(jingle.hasList());
        list->setEnabled(!active);
        list->setToolTip(tr("A playlist, or a sound drawn at random at each press"));
    }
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
        if (active && info.duration > 0.0 && info.track == 0)
            addCutHereActions(menu, slot, info.position);
        QAction *loop = menu.addAction(tr("Loop"), this, [this, slot] { toggleLoop(slot); });
        loop->setCheckable(true);
        loop->setChecked(jingle.loop);
        loop->setEnabled(!active && !jingle.hasLoopPart()); // a repeated part takes its place
        if (featureOn(feature::kGroups))
            addGroupMenu(menu, slot, jingle);
        if (featureOn(feature::kOutputs))
            addOutputMenu(menu, slot, jingle);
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
        if (info.vamping)
            menu.addAction(tr("Finish the repeated part"), this, [this, slot] { m_player.devamp(slot); });
    } else {
        menu.addAction(tr("Play"), this, [this, slot] { m_player.press(slot); });
    }
    if (featureOn(feature::kOutputs)) {
        menu.addAction(m_player.isPreListening(slot) ? tr("Stop pre-listening") : tr("Pre-listen"), this,
                       [this, slot] { preListen(slot); });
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

void MainWindow::addOutputMenu(QMenu &menu, int slot, const Jingle &jingle)
{
    const OutputChoices choices = outputChoices();
    if (choices.size() < 2 && jingle.outputs == 0)
        return; // only the main output: nothing to choose
    fillOutputMenu(menu.addMenu(tr("Output")), jingle.outputs, choices, tr("Main output, or those of the group"),
                   [this, slot](OutputMask mask) {
                       jingleAt(slot).outputs = mask;
                       paletteChanged();
                   });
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
    EffectsDialog dialog(jingleAt(slot), apply, [this, slot] { auditionToggle(slot); },
                         m_settings.buttonAppearance().volumeInPercent, this);
    if (dialog.exec() == QDialog::Accepted)
        apply(dialog.jingle());
    if (m_player.isPreListening(slot))
        m_player.stopPreListen();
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
        jingle.loopFrom = edited.loopFrom;
        jingle.loopTo = edited.loopTo;
        jingle.loopCount = edited.loopCount;
        jingle.markers = edited.markers;
        jingle.effects.fadeIn = edited.effects.fadeIn;
        jingle.effects.fadeOut = edited.effects.fadeOut;
        paletteChanged();
    };
    auto position = [this, slot] {
        if (m_player.isPreListening(slot))
            return m_player.preListenPosition();
        const Player::SlotInfo info = m_player.slotInfo(slot);
        const bool sounding = info.state == Player::SlotState::Playing || info.state == Player::SlotState::Paused;
        return sounding && info.track == 0 ? info.position : -1.0;
    };
    CueChoices cues;
    if (featureOn(feature::kCues) && !m_library.cues.isEmpty()) {
        m_library.ensureCueIds();
        for (const Cue &cue : std::as_const(m_library.cues))
            cues.append({cue.id, cue.label()});
    }
    WaveformDialog dialog(jingleAt(slot), m_analysis, apply, [this, slot] { auditionToggle(slot); }, position, cues, this);
    if (dialog.exec() == QDialog::Accepted)
        apply(dialog.jingle());
    if (m_player.isPreListening(slot))
        m_player.stopPreListen();
}

void MainWindow::editSoundList(int slot)
{
    if (refuseIfLocked() || refuseIfOnAir(slot))
        return;
    SoundListDialog dialog(jingleAt(slot), this);
    if (dialog.exec() != QDialog::Accepted || refuseIfOnAir(slot))
        return;
    jingleAt(slot) = dialog.result();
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
            if (!jingle.normalize)
                continue;
            for (const QString &path : jingle.pathsWithoutLoudness()) {
                if (!m_analysisSkipped.contains(path) && !Decoder::isUrl(path.toStdString()) && QFileInfo(path).isFile())
                    m_analysis.request(path);
            }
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
        for (Jingle &jingle : palette.jingles)
            jingle.setLoudnessOf(path, result->loudness);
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

} // namespace ojp
