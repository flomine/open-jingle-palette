// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/DataFolder.h"
#include "app/Log.h"
#include "app/ShowCheck.h"
#include "audio/Decoder.h"
#include "audio/PcmCache.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "JingleButton.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QByteArray>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIODevice>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimeEdit>
#include <QUrl>
#include <QVBoxLayout>

namespace ojp {

void MainWindow::scheduleSave()
{
    m_saveTimer.start();
    recordHistory(); // every change of the show goes through here
}

void MainWindow::reportPreviousCrash(const Session::Previous &previous)
{
    // Keep the files as the crash left them, apart from the ones we keep saving.
    const QStringList kept = Session::keepCopies({Settings::libraryFile(), previous.project}, Settings::backupFolder());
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
    const QStringList paths = preloadPaths(m_library);
    if (paths == m_preloadPaths)
        return;
    m_preloadPaths = paths;
    // The current palette goes first, since it is the one about to be played.
    const QStringList ordered = preloadOrder(paths, currentPalette());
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
    const OutputMask used = m_library.usedOutputs();
    for (int i = 1; i < Engine::kBuses; ++i) {
        const bool configured = m_player.isOutputConfigured(i);
        if (configured && !m_player.isOutputReady(i))
            problems << tr("• %1: its sound card is not connected.").arg(m_player.outputName(i));
        else if (!configured && i < Engine::kOutputs && (used & (1u << i)))
            problems << tr("• %1 is used but is not set up on this computer: its sounds go to the main output.")
                            .arg(m_player.outputName(i));
    }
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
    QDir().mkpath(m_backups.folder());
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_backups.folder()));
}

void MainWindow::saveLibrary()
{
    m_saveTimer.stop();
    QString error;
    bool saved;
    if (m_project.fileName.isEmpty()) {
        saved = DataFolder::stored(m_library).save(Settings::libraryFile(), &error);
    } else {
        m_project.settings = projectSettings();
        saved = m_project.save(m_project.fileName, &error);
    }
    if (!saved) {
        log::warning(QStringLiteral("The palettes could not be saved: %1").arg(error));
        showMessage(tr("The palettes could not be saved: %1").arg(error), 15000);
    } else {
        m_backups.saveIfDue(m_library.toJson());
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
    m_showModeButton->setLocked(on);
    showMessage(on ? tr("Show mode: editing is locked.") : tr("Editing unlocked."), 4000);
}

} // namespace ojp
