// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "app/OutputSetup.h"

#include <QVector>
#include <QWidget>

#include <vector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;

namespace ojp {

// The Outputs tab of the settings: which sound card, and which of its channels, each output is.
class OutputsPage : public QWidget {
    Q_OBJECT
public:
    OutputsPage(const OutputSetups &outputs, const QString &backupDevice,
                const std::vector<Engine::PlaybackDevice> &devices, QWidget *parent = nullptr);

    // The device of the main output is chosen in the Audio tab; its channels depend on it.
    void setMainDevice(const QString &device);
    OutputSetups values() const;
    QString backupDevice() const;

private:
    struct Row {
        QLineEdit *name = nullptr;
        QComboBox *device = nullptr;
        QComboBox *channels = nullptr;
        QDoubleSpinBox *ceiling = nullptr;
        QSpinBox *delay = nullptr;
        QCheckBox *fallback = nullptr;
    };
    int channelsOf(const QString &device) const;
    void fillDevices(QComboBox *combo, const QString &firstItem, const QString &current) const;
    void fillChannels(QComboBox *combo, const QString &device, int firstChannel) const;
    void updateRow(int output);

    OutputSetups m_outputs;
    std::vector<Engine::PlaybackDevice> m_devices;
    QString m_mainDevice;
    QVector<Row> m_rows; // by output
    QComboBox *m_backup = nullptr;
};

} // namespace ojp
