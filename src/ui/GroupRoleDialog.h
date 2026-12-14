// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLabel;

namespace ojp {

// What a button does when its group starts: play, stop, fade to a level, fade
// out or restart, and after how long.
class GroupRoleDialog : public QDialog {
    Q_OBJECT
public:
    GroupRoleDialog(const Jingle &jingle, const QString &groupName, QWidget *parent = nullptr);

    // The jingle with the role the user chose.
    Jingle result() const;

private:
    void updateFields();

    Jingle m_jingle;
    QComboBox *m_action = nullptr;
    QDoubleSpinBox *m_delay = nullptr;
    QLabel *m_levelLabel = nullptr;
    QDoubleSpinBox *m_level = nullptr;
    QLabel *m_fadeLabel = nullptr;
    QDoubleSpinBox *m_fade = nullptr;
};

} // namespace ojp
