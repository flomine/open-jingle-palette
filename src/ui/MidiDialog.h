// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/MidiMap.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace ojp {

class MidiInput;

// Chooses the MIDI input and links notes or controllers to actions, by
// "learning": select an action, click Learn, then press a key or pad.
class MidiDialog : public QDialog {
    Q_OBJECT
public:
    MidiDialog(MidiInput &input, const MidiMap &map, bool programChangesPalette,
               int buttonCount, QWidget *parent = nullptr);

    const MidiMap &map() const { return m_map; }
    bool programChangesPalette() const;

    static QString actionLabel(const QString &action);

private:
    void refreshTable();
    void choosePort(int index);
    void onMessage(const MidiMessage &message);
    void setLearning(bool on);

    MidiInput &m_input;
    MidiMap m_map;
    bool m_learning = false;
    QComboBox *m_port = nullptr;
    QLabel *m_status = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_learn = nullptr;
    int m_buttonCount = 30;
    QCheckBox *m_programChange = nullptr;
};

} // namespace ojp
