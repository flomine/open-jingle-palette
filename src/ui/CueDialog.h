// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "OutputMenu.h"
#include "model/Palette.h"

#include <QDialog>

class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;
class QTableWidget;

namespace ojp {

// Edits one cue: its number, title and notes, what it does (start a group or run
// a list of actions on buttons) and whether it follows the previous cue by itself.
class CueDialog : public QDialog {
    Q_OBJECT
public:
    // `library` gives the buttons that can be chosen; it is only changed (buttons
    // get an identity) when the dialog is accepted.
    CueDialog(Library &library, const Cue &cue, const OutputChoices &outputs = {}, QWidget *parent = nullptr);

    // The edited cue; call after exec() returned Accepted.
    Cue result();

private:
    void addStep(const CueStep &step);
    void updateTarget();

    struct Choice {
        QString paletteId;
        int slot = 0;
        QString uid; // of the button, empty if it has none yet
        QString text;
    };
    Library &m_library;
    Cue m_cue;
    QVector<Choice> m_choices;
    QLineEdit *m_number = nullptr;
    QLineEdit *m_title = nullptr;
    QLineEdit *m_script = nullptr;
    QLineEdit *m_line = nullptr;
    QPlainTextEdit *m_note = nullptr;
    QComboBox *m_target = nullptr; // "actions" or a group
    OutputPicker *m_outputs = nullptr; // absent when there is only the main output
    QTableWidget *m_steps = nullptr;
    QWidget *m_stepsPanel = nullptr;
    QComboBox *m_follow = nullptr;
    QDoubleSpinBox *m_followDelay = nullptr;
};

} // namespace ojp
