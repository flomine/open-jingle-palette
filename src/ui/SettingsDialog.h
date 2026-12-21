// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QColor>
#include <QDialog>
#include <QMap>

class QCheckBox;
class QKeySequenceEdit;
class QComboBox;
class QDoubleSpinBox;
class QFontComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace ojp {

class Settings;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    SettingsDialog(Settings &settings, QWidget *parent = nullptr);

    // Writes the values back to the settings.
    void apply();
    bool languageChanged() const { return m_languageChanged; }
    // What each hidden part of the program still holds, for the Features window (id -> text).
    void setFeatureNotes(const QMap<QString, QString> &notes) { m_featureNotes = notes; }

private:
    void updateColorButton();

    Settings &m_settings;
    QComboBox *m_device = nullptr;
    QComboBox *m_auxDevice = nullptr;
    QDoubleSpinBox *m_auxLevel = nullptr;
    QSpinBox *m_fade = nullptr;
    QKeySequenceEdit *m_goKey = nullptr;
    QKeySequenceEdit *m_undoKey = nullptr;
    QDoubleSpinBox *m_fadeAll = nullptr;
    QDoubleSpinBox *m_normalizeTarget = nullptr;
    QSpinBox *m_warning = nullptr;
    QPushButton *m_warningColor = nullptr;
    QColor m_color;
    QLineEdit *m_timeFormat = nullptr;
    QLineEdit *m_dateFormat = nullptr;
    QMap<QString, bool> m_features;
    QMap<QString, QString> m_featureNotes;
    QCheckBox *m_onTop = nullptr;
    QCheckBox *m_spectrum = nullptr;
    QComboBox *m_language = nullptr;
    QComboBox *m_scheme = nullptr;
    QComboBox *m_sidePanel = nullptr;
    QCheckBox *m_checkUpdates = nullptr;
    QFontComboBox *m_buttonFont = nullptr;
    QCheckBox *m_buttonDefaultFont = nullptr;
    QCheckBox *m_buttonBold = nullptr;
    QDoubleSpinBox *m_buttonMaxSize = nullptr;
    QCheckBox *m_showNumbers = nullptr;
    QCheckBox *m_showLengths = nullptr;
    QCheckBox *m_iconBadges = nullptr;
    QCheckBox *m_raised = nullptr;
    QCheckBox *m_detailedLog = nullptr;
    QCheckBox *m_volumePercent = nullptr;
    QCheckBox *m_volumeSlider = nullptr;
    QComboBox *m_hotRows = nullptr;
    bool m_languageChanged = false;
};

} // namespace ojp
