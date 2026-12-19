// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;

namespace ojp {

// Ducking of a button: while its sound plays, the other sounds are lowered by a
// set amount and come back afterwards (a voice over a music bed).
class DuckingDialog : public QDialog {
    Q_OBJECT
public:
    DuckingDialog(const Jingle &jingle, const QVector<Group> &groups, QWidget *parent = nullptr);

    // The jingle with the ducking the user chose.
    Jingle result() const;

private:
    void updateFields();

    Jingle m_jingle;
    QCheckBox *m_enabled = nullptr;
    QDoubleSpinBox *m_amount = nullptr;
    QDoubleSpinBox *m_down = nullptr;
    QDoubleSpinBox *m_up = nullptr;
    QComboBox *m_scope = nullptr;
};

} // namespace ojp
