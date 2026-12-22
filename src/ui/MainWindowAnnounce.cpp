// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "DisplayPanel.h"
#include "MainWindowSupport.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace ojp {

using namespace window_support;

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

} // namespace ojp
