// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "FeaturesDialog.h"
#include "JingleButton.h"
#include "OutputsPanel.h"
#include "Settings.h"
#include "SettingsDialog.h"
#include "Theme.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace ojp {

bool MainWindow::featureOn(const QString &id) const
{
    return m_settings.featureEnabled(id);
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
    constexpr int kTimeTab = 1, kStreamTab = 2, kGroupsTab = 4, kCuesTab = 5, kOutputsTab = 6;
    m_tabs->setTabVisible(kTimeTab, featureOn(feature::kTime));
    m_tabs->setTabVisible(kStreamTab, featureOn(feature::kStream));
    m_tabs->setTabVisible(kGroupsTab, featureOn(feature::kGroups));
    m_tabs->setTabVisible(kCuesTab, featureOn(feature::kCues));
    m_tabs->setTabVisible(kOutputsTab, featureOn(feature::kOutputs));
    m_groupOutputs->setVisible(featureOn(feature::kOutputs));
    m_preListen->setVisible(featureOn(feature::kOutputs));
    if (!featureOn(feature::kOutputs))
        m_preListen->setChecked(false);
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
    m_playerButton->setVisible(featureOn(feature::kPlayer) && MediaPlayer::isSupported());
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

void MainWindow::applyOutputs()
{
    m_player.setBackupDevice(m_settings.backupDevice());
    m_player.setOutputs(m_settings.outputs());
    QVector<OutputsPanel::Line> lines;
    for (int i = 0; i < Engine::kBuses; ++i) {
        if (m_player.isOutputConfigured(i))
            lines.append({i, m_player.outputName(i), m_settings.outputs()[static_cast<size_t>(i)].volume});
    }
    m_outputsPanel->setLines(lines);
    if (m_mode == Mode::PreListen && !m_player.canPreListen())
        setMode(Mode::Normal);
}

OutputChoices MainWindow::outputChoices() const
{
    OutputChoices choices;
    if (!featureOn(feature::kOutputs))
        return choices;
    for (int i = 0; i < Engine::kOutputs; ++i) {
        if (m_player.isOutputConfigured(i))
            choices.append({i, m_player.outputName(i)});
    }
    return choices;
}

void MainWindow::updateOutputsPanel()
{
    for (int i = 1; i < Engine::kBuses; ++i) {
        if (!m_player.isOutputConfigured(i))
            continue;
        float left = 0.0f;
        float right = 0.0f;
        m_player.takeOutputPeak(i, left, right);
        m_outputsPanel->addPeaks(i, left, right);
        m_outputsPanel->setReady(i, m_player.isOutputReady(i));
    }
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
    applyOutputs();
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

void MainWindow::playPauseOtherPlayer()
{
    if (featureOn(feature::kPlayer) && !m_mediaPlayer.playPause())
        showMessage(m_mediaPlayer.refused()
                        ? tr("The system refused to let the program control the music player.")
                        : tr("No music player was found on this computer."),
                    8000);
}

} // namespace ojp
