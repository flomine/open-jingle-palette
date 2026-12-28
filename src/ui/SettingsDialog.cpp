// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "SettingsDialog.h"

#include "Features.h"
#include "FeaturesDialog.h"
#include "OutputsPage.h"
#include "Settings.h"
#include "app/DataFolder.h"
#include "audio/Engine.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QKeySequenceEdit>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

namespace ojp {

SettingsDialog::SettingsDialog(Settings &settings, const QMap<QString, QString> &featureNotes, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
{
    setWindowTitle(tr("Settings"));
    auto *layout = new QVBoxLayout(this);
    // One tab per group, so that the window stays low on a small screen.
    auto *tabs = new QTabWidget(this);
    layout->addWidget(tabs);
    auto addPage = [tabs](QWidget *content, const QString &title) {
        auto *page = new QWidget(tabs);
        auto *column = new QVBoxLayout(page);
        column->addWidget(content);
        column->addStretch(1);
        tabs->addTab(page, title);
    };

    // Features come first: they say what the other tabs are about.
    QMap<QString, bool> enabled;
    for (const QString &id : feature::all())
        enabled.insert(id, settings.featureEnabled(id));
    m_featuresPage = new FeaturesPage(enabled, featureNotes, this);
    tabs->addTab(m_featuresPage, tr("Features"));

    // Audio
    auto *audio = new QGroupBox(tr("Audio"), this);
    auto *audioForm = new QFormLayout(audio);
    const std::vector<Engine::PlaybackDevice> devices = Engine::playbackDeviceInfos();
    auto fillDevices = [&](QComboBox *combo, const QString &firstItem, const QString &current) {
        combo->addItem(firstItem, QString());
        for (const Engine::PlaybackDevice &known : devices) {
            const QString device = QString::fromStdString(known.name);
            combo->addItem(device, device);
        }
        int index = combo->findData(current);
        if (index < 0 && !current.isEmpty()) {
            combo->addItem(tr("%1 (not connected)").arg(current), current);
            index = combo->count() - 1;
        }
        combo->setCurrentIndex(std::max(0, index));
    };
    m_device = new QComboBox(audio);
    fillDevices(m_device, tr("System default"), settings.outputDevice());
    audioForm->addRow(tr("Output device:"), m_device);

    m_auxDevice = new QComboBox(audio);
    fillDevices(m_auxDevice, tr("None"), settings.auxDevice());
    m_auxDevice->setToolTip(tr("Sends a copy of the jingles to a second device, for example a virtual cable "
                               "feeding a streaming encoder. The main volume does not affect it."));
    audioForm->addRow(tr("Auxiliary output:"), m_auxDevice);
    m_auxLevel = new QDoubleSpinBox(audio);
    m_auxLevel->setRange(-40.0, 12.0);
    m_auxLevel->setSingleStep(0.5);
    m_auxLevel->setDecimals(1);
    m_auxLevel->setSuffix(tr(" dB"));
    m_auxLevel->setValue(settings.auxLevel());
    connect(m_auxDevice, &QComboBox::currentIndexChanged, m_auxLevel,
            [this](int) { m_auxLevel->setEnabled(!m_auxDevice->currentData().toString().isEmpty()); });
    m_auxLevel->setEnabled(!settings.auxDevice().isEmpty());
    audioForm->addRow(tr("Auxiliary level:"), m_auxLevel);

    m_fade = new QSpinBox(audio);
    m_fade->setRange(0, 10000);
    m_fade->setSingleStep(100);
    m_fade->setSuffix(tr(" ms"));
    m_fade->setValue(settings.fadeMilliseconds());
    m_fade->setToolTip(tr("Fade-out time used by automatic mixing."));
    audioForm->addRow(tr("Auto mix fade:"), m_fade);

    m_normalizeTarget = new QDoubleSpinBox(audio);
    m_normalizeTarget->setRange(-40.0, -5.0);
    m_normalizeTarget->setSingleStep(1.0);
    m_normalizeTarget->setDecimals(1);
    m_normalizeTarget->setSuffix(tr(" LUFS"));
    m_normalizeTarget->setValue(settings.normalizeTarget());
    m_normalizeTarget->setToolTip(tr("Loudness that normalised buttons are brought to. -23 LUFS is the EBU R128 "
                                     "broadcast standard."));
    audioForm->addRow(tr("Normalisation target:"), m_normalizeTarget);

    m_preload = new QCheckBox(tr("Load the sounds of the project into memory"), audio);
    m_preload->setChecked(settings.preload());
    m_preload->setToolTip(tr("Nothing is read from the disk while playing. Uses memory: about 23 MB per minute of sound."));
    audioForm->addRow(QString(), m_preload);
    m_preloadMb = new QSpinBox(audio);
    m_preloadMb->setRange(64, 16384);
    m_preloadMb->setSingleStep(128);
    m_preloadMb->setSuffix(tr(" MB"));
    m_preloadMb->setValue(settings.preloadMegabytes());
    m_preloadMb->setToolTip(tr("Sounds that do not fit are still played from the disk."));
    audioForm->addRow(tr("Memory limit:"), m_preloadMb);
    connect(m_preload, &QCheckBox::toggled, m_preloadMb, &QWidget::setEnabled);
    m_preloadMb->setEnabled(settings.preload());
    addPage(audio, tr("Audio"));

    // Outputs
    m_outputs = new OutputsPage(settings.outputs(), settings.backupDevice(), devices, this);
    connect(m_device, &QComboBox::currentIndexChanged, m_outputs,
            [this] { m_outputs->setMainDevice(m_device->currentData().toString()); });
    addPage(m_outputs, tr("Outputs"));
    m_outputs->setEnabled(enabled.value(feature::kOutputs, true));
    connect(m_featuresPage, &FeaturesPage::toggled, m_outputs, [this](const QString &id, bool on) {
        if (id == feature::kOutputs)
            m_outputs->setEnabled(on);
    });

    // Cue list
    auto *cues = new QGroupBox(tr("Cue list"), this);
    auto *cueForm = new QFormLayout(cues);
    m_goKey = new QKeySequenceEdit(QKeySequence(settings.cueGoKey()), cues);
    m_goKey->setToolTip(tr("The key that fires the next cue (GO). It is only used when the project has cues."));
    cueForm->addRow(tr("GO key:"), m_goKey);
    m_undoKey = new QKeySequenceEdit(QKeySequence(settings.cueUndoKey()), cues);
    m_undoKey->setToolTip(tr("The key that takes back the last GO. It is only used when the project has cues."));
    cueForm->addRow(tr("Undo GO key:"), m_undoKey);
    m_fadeAll = new QDoubleSpinBox(cues);
    m_fadeAll->setRange(0.2, 120.0);
    m_fadeAll->setDecimals(1);
    m_fadeAll->setSingleStep(0.5);
    m_fadeAll->setSuffix(tr(" s"));
    m_fadeAll->setValue(settings.fadeAllSeconds());
    m_fadeAll->setToolTip(tr("How long “Fade all” takes to bring everything down."));
    cueForm->addRow(tr("Fade all duration:"), m_fadeAll);
    addPage(cues, tr("Cue list"));
    cues->setEnabled(enabled.value(feature::kCues, true));
    connect(m_featuresPage, &FeaturesPage::toggled, cues, [cues](const QString &id, bool on) {
        if (id == feature::kCues)
            cues->setEnabled(on);
    });

    // Show mode
    auto *showGroup = new QGroupBox(tr("Show mode"), this);
    auto *showForm = new QFormLayout(showGroup);
    m_showCode = new QLineEdit(showGroup);
    m_showCode->setEchoMode(QLineEdit::Password);
    m_showCode->setPlaceholderText(settings.showCodeHash().isEmpty() ? tr("none: hold the button to unlock")
                                                                      : tr("a code is set; type a new one to change it"));
    m_showCode->setToolTip(tr("Code asked to unlock editing. Leave empty to unlock with a long press instead."));
    showForm->addRow(tr("Unlock code:"), m_showCode);
    addPage(showGroup, tr("Show mode"));
    showGroup->setEnabled(enabled.value(feature::kShow, true));
    connect(m_featuresPage, &FeaturesPage::toggled, showGroup, [showGroup](const QString &id, bool on) {
        if (id == feature::kShow)
            showGroup->setEnabled(on);
    });

    // Display
    auto *display = new QGroupBox(tr("Display"), this);
    auto *displayForm = new QFormLayout(display);
    m_warning = new QSpinBox(display);
    m_warning->setRange(0, 60);
    m_warning->setSuffix(tr(" s"));
    m_warning->setValue(settings.remainingWarning());
    m_warning->setToolTip(tr("Warn when less than this time remains. 0 disables the warning."));
    displayForm->addRow(tr("End warning:"), m_warning);

    m_color = settings.warningColor();
    m_warningColor = new QPushButton(display);
    connect(m_warningColor, &QPushButton::clicked, this, [this] {
        const QColor color = QColorDialog::getColor(m_color, this, tr("Warning colour"));
        if (color.isValid()) {
            m_color = color;
            updateColorButton();
        }
    });
    updateColorButton();
    displayForm->addRow(tr("Warning colour:"), m_warningColor);

    m_timeFormat = new QLineEdit(settings.timeFormat(), display);
    m_dateFormat = new QLineEdit(settings.dateFormat(), display);
    auto *preview = new QLabel(display);
    auto refreshPreview = [this, preview] {
        const QDateTime now = QDateTime::currentDateTime();
        preview->setText(QLocale().toString(now.time(), m_timeFormat->text()) + QStringLiteral("   ")
                         + QLocale().toString(now.date(), m_dateFormat->text()));
    };
    connect(m_timeFormat, &QLineEdit::textChanged, this, refreshPreview);
    connect(m_dateFormat, &QLineEdit::textChanged, this, refreshPreview);
    refreshPreview();
    displayForm->addRow(tr("Time format:"), m_timeFormat);
    displayForm->addRow(tr("Date format:"), m_dateFormat);
    displayForm->addRow(tr("Preview:"), preview);

    m_spectrum = new QCheckBox(tr("Show the sound spectrum in the display"), display);
    m_spectrum->setChecked(settings.showSpectrum());
    displayForm->addRow(QString(), m_spectrum);

    m_onTop = new QCheckBox(tr("Keep the window above the others"), display);
    m_onTop->setChecked(settings.alwaysOnTop());
    displayForm->addRow(QString(), m_onTop);

    m_language = new QComboBox(display);
    m_language->addItem(tr("System language"), QString());
    m_language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    m_language->addItem(QStringLiteral("Français"), QStringLiteral("fr"));
    m_language->addItem(QStringLiteral("Italiano"), QStringLiteral("it"));
    m_language->addItem(QStringLiteral("Español"), QStringLiteral("es"));
    m_language->addItem(QStringLiteral("Deutsch"), QStringLiteral("de"));
    m_language->addItem(QStringLiteral("Ελληνικά"), QStringLiteral("el"));
    m_language->addItem(QStringLiteral("Magyar"), QStringLiteral("hu"));
    m_language->addItem(QStringLiteral("Português (Brasil)"), QStringLiteral("pt_BR"));
    m_language->setCurrentIndex(std::max(0, m_language->findData(settings.language())));
    displayForm->addRow(tr("Language:"), m_language);
    m_scheme = new QComboBox(display);
    m_scheme->addItem(tr("Dark"), QStringLiteral("dark"));
    m_scheme->addItem(tr("Light"), QStringLiteral("light"));
    m_scheme->setCurrentIndex(std::max(0, m_scheme->findData(settings.colourScheme())));
    displayForm->addRow(tr("Colour scheme:"), m_scheme);
    m_sidePanel = new QComboBox(display);
    m_sidePanel->addItem(tr("Right"), false);
    m_sidePanel->addItem(tr("Left"), true);
    m_sidePanel->setCurrentIndex(settings.sidePanelLeft() ? 1 : 0);
    m_sidePanel->setToolTip(tr("Side of the window where the tabs (palettes, time, stream, project, groups) are"));
    displayForm->addRow(tr("Side panel:"), m_sidePanel);
    m_detailedLog = new QCheckBox(tr("Detailed log (every press of a button)"), display);
    m_detailedLog->setChecked(settings.detailedLog());
    m_detailedLog->setToolTip(tr("The log file records problems and useful events in any case. This also records every button pressed, to find a problem that happened during a show. Nothing is sent anywhere."));
    displayForm->addRow(QString(), m_detailedLog);
    m_checkUpdates = new QCheckBox(tr("Check for a new version at startup"), display);
    m_checkUpdates->setChecked(settings.checkUpdatesAtStartup());
    m_checkUpdates->setToolTip(tr("Asks GitHub for the latest release. Nothing else is sent."));
    displayForm->addRow(QString(), m_checkUpdates);
    // Only said when it is not the usual place, to check that a USB stick is taken into account.
    if (DataFolder::isUsed()) {
        auto *folder = new QLabel(QDir::toNativeSeparators(DataFolder::path()), display);
        folder->setObjectName(QStringLiteral("dataFolder"));
        folder->setWordWrap(true);
        folder->setTextInteractionFlags(Qt::TextSelectableByMouse);
        displayForm->addRow(tr("Settings kept in:"), folder);
    }
    addPage(display, tr("Display"));

    // Buttons
    const JingleButton::Appearance appearance = settings.buttonAppearance();
    auto *buttonGroup = new QGroupBox(tr("Jingle buttons"), this);
    auto *buttonForm = new QFormLayout(buttonGroup);
    auto *fontRow = new QHBoxLayout;
    m_buttonDefaultFont = new QCheckBox(tr("Default"), buttonGroup);
    m_buttonFont = new QFontComboBox(buttonGroup);
    m_buttonDefaultFont->setChecked(appearance.fontFamily.isEmpty());
    if (!appearance.fontFamily.isEmpty())
        m_buttonFont->setCurrentFont(QFont(appearance.fontFamily));
    m_buttonFont->setEnabled(!appearance.fontFamily.isEmpty());
    connect(m_buttonDefaultFont, &QCheckBox::toggled, m_buttonFont, [this](bool on) { m_buttonFont->setEnabled(!on); });
    fontRow->addWidget(m_buttonDefaultFont);
    fontRow->addWidget(m_buttonFont, 1);
    buttonForm->addRow(tr("Label font:"), fontRow);
    m_buttonBold = new QCheckBox(tr("Bold"), buttonGroup);
    m_buttonBold->setChecked(appearance.bold);
    buttonForm->addRow(QString(), m_buttonBold);
    m_buttonMaxSize = new QDoubleSpinBox(buttonGroup);
    m_buttonMaxSize->setRange(7.0, 40.0);
    m_buttonMaxSize->setSuffix(tr(" pt"));
    m_buttonMaxSize->setValue(appearance.maxPointSize);
    m_buttonMaxSize->setToolTip(tr("Labels shrink to fit small buttons but never grow beyond this size."));
    buttonForm->addRow(tr("Largest label size:"), m_buttonMaxSize);
    m_showNumbers = new QCheckBox(tr("Show button numbers"), buttonGroup);
    m_showNumbers->setChecked(appearance.showNumbers);
    m_showLengths = new QCheckBox(tr("Show the length of idle jingles"), buttonGroup);
    m_showLengths->setChecked(appearance.showLengths);
    buttonForm->addRow(QString(), m_showNumbers);
    buttonForm->addRow(QString(), m_showLengths);
    m_iconBadges = new QCheckBox(tr("Show the indicators of the buttons as icons"), buttonGroup);
    m_iconBadges->setChecked(appearance.iconBadges);
    m_iconBadges->setToolTip(tr("Loop, play mode, start position, volume, normalisation, effects and keep-playing are shown as small icons instead of letters."));
    buttonForm->addRow(QString(), m_iconBadges);
    m_raised = new QCheckBox(tr("Raised buttons (3D look)"), buttonGroup);
    m_raised->setChecked(appearance.raised);
    m_raised->setToolTip(tr("A gradient, a light edge and a shadow give the buttons some relief. Turn it off for flat buttons."));
    buttonForm->addRow(QString(), m_raised);
    m_volumePercent = new QCheckBox(tr("Show the volume of each button in % instead of dB"), buttonGroup);
    m_volumePercent->setChecked(appearance.volumeInPercent);
    m_volumePercent->setToolTip(tr("100 % is the original level of the file (0 dB)."));
    buttonForm->addRow(QString(), m_volumePercent);
    m_volumeSlider = new QCheckBox(tr("Show a volume slider on each button"), buttonGroup);
    m_volumeSlider->setChecked(appearance.volumeSlider);
    m_volumeSlider->setToolTip(tr("The slider is locked at first: right-click it to unlock it, and again to lock it."));
    buttonForm->addRow(QString(), m_volumeSlider);
    m_hotRows = new QComboBox(buttonGroup);
    m_hotRows->addItem(tr("None"), 0);
    m_hotRows->addItem(tr("One row (6 buttons)"), 1);
    m_hotRows->addItem(tr("Two rows (12 buttons)"), 2);
    m_hotRows->setCurrentIndex(std::max(0, m_hotRows->findData(settings.hotRows())));
    m_hotRows->setToolTip(tr("Hot jingles stay available whatever the palette shown."));
    buttonForm->addRow(tr("Hot jingles:"), m_hotRows);
    addPage(buttonGroup, tr("Jingle buttons"));
    m_hotRows->setEnabled(enabled.value(feature::kHot, true));
    connect(m_featuresPage, &FeaturesPage::toggled, m_hotRows, [this](const QString &id, bool on) {
        if (id == feature::kHot)
            m_hotRows->setEnabled(on);
    });

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

void SettingsDialog::updateColorButton()
{
    m_warningColor->setText(m_color.name());
    m_warningColor->setStyleSheet(QStringLiteral("QPushButton { background: %1; color: %2; }")
                                      .arg(m_color.name(), m_color.lightness() > 128 ? "#000" : "#fff"));
}

void SettingsDialog::apply()
{
    m_settings.setOutputs(m_outputs->values());
    m_settings.setBackupDevice(m_outputs->backupDevice());
    m_settings.setOutputDevice(m_device->currentData().toString());
    m_settings.setAuxDevice(m_auxDevice->currentData().toString());
    m_settings.setAuxLevel(m_auxLevel->value());
    if (!m_showCode->text().isEmpty())
        m_settings.setShowCode(m_showCode->text());
    m_settings.setPreload(m_preload->isChecked());
    m_settings.setPreloadMegabytes(m_preloadMb->value());
    m_settings.setFadeMilliseconds(m_fade->value());
    m_settings.setCueUndoKey(m_undoKey->keySequence().isEmpty() ? QString() : QKeySequence(m_undoKey->keySequence()[0]).toString());
    m_settings.setCueGoKey(m_goKey->keySequence().isEmpty() ? QString() : QKeySequence(m_goKey->keySequence()[0]).toString());
    m_settings.setFadeAllSeconds(m_fadeAll->value());
    m_settings.setNormalizeTarget(m_normalizeTarget->value());
    m_settings.setRemainingWarning(m_warning->value());
    m_settings.setWarningColor(m_color);
    m_settings.setTimeFormat(m_timeFormat->text());
    m_settings.setDateFormat(m_dateFormat->text());
    const QMap<QString, bool> shown = m_featuresPage->values();
    for (auto it = shown.cbegin(); it != shown.cend(); ++it)
        m_settings.setFeatureEnabled(it.key(), it.value());
    m_settings.setShowSpectrum(m_spectrum->isChecked());
    m_settings.setAlwaysOnTop(m_onTop->isChecked());
    m_settings.setCheckUpdatesAtStartup(m_checkUpdates->isChecked());
    JingleButton::Appearance appearance;
    appearance.fontFamily = m_buttonDefaultFont->isChecked() ? QString() : m_buttonFont->currentFont().family();
    appearance.bold = m_buttonBold->isChecked();
    appearance.maxPointSize = m_buttonMaxSize->value();
    appearance.showNumbers = m_showNumbers->isChecked();
    appearance.showLengths = m_showLengths->isChecked();
    appearance.iconBadges = m_iconBadges->isChecked();
    appearance.raised = m_raised->isChecked();
    appearance.volumeInPercent = m_volumePercent->isChecked();
    appearance.volumeSlider = m_volumeSlider->isChecked();
    m_settings.setButtonAppearance(appearance);
    m_settings.setHotRows(m_hotRows->currentData().toInt());
    const QString language = m_language->currentData().toString();
    m_languageChanged = language != m_settings.language();
    m_settings.setLanguage(language);
    m_settings.setColourScheme(m_scheme->currentData().toString());
    m_settings.setSidePanelLeft(m_sidePanel->currentData().toBool());
    m_settings.setDetailedLog(m_detailedLog->isChecked());
}

} // namespace ojp
