// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;

namespace ojp {

// The sounds of a button: one, or a list that is played in order or drawn from at random.
class SoundListDialog : public QDialog {
    Q_OBJECT
public:
    explicit SoundListDialog(const Jingle &jingle, QWidget *parent = nullptr);

    void addFiles(const QStringList &files);
    // The jingle with the sounds the user chose. The positions, the repeated part and the
    // markers are dropped when another sound became the first.
    Jingle result() const;

private:
    void addFile(const QString &path);
    void chooseFiles();
    void moveCurrent(int by);
    void updateFields();

    Jingle m_jingle;
    QListWidget *m_list = nullptr;
    QComboBox *m_mode = nullptr;
    QDoubleSpinBox *m_crossfade = nullptr;
    QPushButton *m_remove = nullptr;
    QPushButton *m_up = nullptr;
    QPushButton *m_down = nullptr;
    QLabel *m_firstChanged = nullptr;
    QPushButton *m_ok = nullptr;
};

} // namespace ojp
