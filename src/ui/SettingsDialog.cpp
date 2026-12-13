// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "SettingsDialog.h"

#include "Settings.h"
#include "audio/Engine.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace ojp {

SettingsDialog::SettingsDialog(Settings &settings, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
{
    setWindowTitle(tr("Settings"));
    auto *layout = new QVBoxLayout(this);

    // Audio
    auto *audio = new QGroupBox(tr("Audio"), this);
    auto *audioForm = new QFormLayout(audio);
    m_device = new QComboBox(audio);
    m_device->addItem(tr("System default"), QString());
    for (const std::string &name : Engine::playbackDevices()) {
        const QString device = QString::fromStdString(name);
        m_device->addItem(device, device);
    }
    const QString current = settings.outputDevice();
    int index = m_device->findData(current);
    if (index < 0 && !current.isEmpty()) {
        m_device->addItem(tr("%1 (not connected)").arg(current), current);
        index = m_device->count() - 1;
    }
    m_device->setCurrentIndex(std::max(0, index));
    audioForm->addRow(tr("Output device:"), m_device);

    m_fade = new QSpinBox(audio);
    m_fade->setRange(0, 10000);
    m_fade->setSingleStep(100);
    m_fade->setSuffix(tr(" ms"));
    m_fade->setValue(settings.fadeMilliseconds());
    m_fade->setToolTip(tr("Fade-out time used by automatic mixing."));
    audioForm->addRow(tr("Auto mix fade:"), m_fade);
    layout->addWidget(audio);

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

    m_onTop = new QCheckBox(tr("Keep the window above the others"), display);
    m_onTop->setChecked(settings.alwaysOnTop());
    displayForm->addRow(QString(), m_onTop);

    m_language = new QComboBox(display);
    m_language->addItem(tr("System language"), QString());
    m_language->addItem(QStringLiteral("English"), QStringLiteral("en"));
    m_language->addItem(QStringLiteral("Français"), QStringLiteral("fr"));
    m_language->setCurrentIndex(std::max(0, m_language->findData(settings.language())));
    displayForm->addRow(tr("Language:"), m_language);
    layout->addWidget(display);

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
    m_settings.setOutputDevice(m_device->currentData().toString());
    m_settings.setFadeMilliseconds(m_fade->value());
    m_settings.setRemainingWarning(m_warning->value());
    m_settings.setWarningColor(m_color);
    m_settings.setTimeFormat(m_timeFormat->text());
    m_settings.setDateFormat(m_dateFormat->text());
    m_settings.setAlwaysOnTop(m_onTop->isChecked());
    const QString language = m_language->currentData().toString();
    m_languageChanged = language != m_settings.language();
    m_settings.setLanguage(language);
}

} // namespace ojp
