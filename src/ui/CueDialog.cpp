// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "CueDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace ojp {

namespace {

enum Column { ColButton, ColAction, ColDelay, ColLevel, ColFade, ColCount };

QDoubleSpinBox *spin(double minimum, double maximum, double value, const QString &suffix, QWidget *parent)
{
    auto *box = new QDoubleSpinBox(parent);
    box->setRange(minimum, maximum);
    box->setDecimals(1);
    box->setSingleStep(0.5);
    box->setSuffix(suffix);
    box->setValue(value);
    return box;
}

} // namespace

CueDialog::CueDialog(Library &library, const Cue &cue, const OutputChoices &outputs, QWidget *parent)
    : QDialog(parent)
    , m_library(library)
    , m_cue(cue)
{
    setWindowTitle(tr("Cue"));
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    m_number = new QLineEdit(cue.number, this);
    m_number->setPlaceholderText(tr("Q12"));
    form->addRow(tr("Number:"), m_number);
    m_title = new QLineEdit(cue.title, this);
    m_title->setPlaceholderText(tr("The postman enters"));
    form->addRow(tr("Title:"), m_title);
    m_script = new QLineEdit(cue.script, this);
    m_script->setPlaceholderText(tr("page 14, line 3"));
    form->addRow(tr("Script:"), m_script);
    m_line = new QLineEdit(cue.line, this);
    m_line->setPlaceholderText(tr("“Who can that be at this hour?”"));
    m_line->setToolTip(tr("The words, or what happens on stage, that the cue waits for. Shown in large type in the "
                          "full-screen view."));
    form->addRow(tr("Cue line:"), m_line);
    m_note = new QPlainTextEdit(cue.note, this);
    m_note->setFixedHeight(56);
    m_note->setPlaceholderText(tr("Note for the operator"));
    form->addRow(tr("Note:"), m_note);
    layout->addLayout(form);

    // The buttons that can be chosen.
    auto collect = [this](const Palette &palette, const QString &name, bool hot) {
        for (int slot = 0; slot < palette.size(); ++slot) {
            const Jingle &jingle = palette.jingles[slot];
            if (jingle.isEmpty())
                continue;
            const QString place = hot ? tr("H%1").arg(slot + 1) : QString::number(slot + 1);
            m_choices.append({palette.id, slot, jingle.uid, QStringLiteral("%1 — %2: %3").arg(name, place, jingle.caption())});
        }
    };
    for (const Palette &palette : std::as_const(library.palettes))
        collect(palette, palette.name, false);
    collect(library.hot, tr("Hot jingles"), true);

    m_target = new QComboBox(this);
    m_target->addItem(tr("A list of actions on buttons"), QString());
    for (const Group &group : std::as_const(library.groups))
        m_target->addItem(tr("The group “%1”").arg(group.name), group.id);
    const int groupIndex = m_target->findData(cue.groupId);
    m_target->setCurrentIndex(groupIndex >= 0 && !cue.groupId.isEmpty() ? groupIndex : 0);
    auto *targetForm = new QFormLayout;
    targetForm->addRow(tr("The cue starts:"), m_target);
    if (outputs.size() > 1 || cue.outputs != 0) {
        m_outputs = new OutputPicker(cue.outputs, outputs, tr("Those of the buttons or of the group"), this);
        targetForm->addRow(tr("Outputs:"), m_outputs);
    }
    layout->addLayout(targetForm);

    m_stepsPanel = new QWidget(this);
    auto *stepsLayout = new QVBoxLayout(m_stepsPanel);
    stepsLayout->setContentsMargins(0, 0, 0, 0);
    m_steps = new QTableWidget(0, ColCount, m_stepsPanel);
    m_steps->setHorizontalHeaderLabels({tr("Button"), tr("Action"), tr("Delay"), tr("Level / volume"), tr("Fade")});
    m_steps->horizontalHeader()->setSectionResizeMode(ColButton, QHeaderView::Stretch);
    m_steps->verticalHeader()->hide();
    m_steps->setMinimumHeight(140);
    stepsLayout->addWidget(m_steps);
    auto *stepButtons = new QHBoxLayout;
    auto *add = new QPushButton(tr("Add an action"), m_stepsPanel);
    auto *remove = new QPushButton(tr("Remove"), m_stepsPanel);
    stepButtons->addWidget(add);
    stepButtons->addWidget(remove);
    stepButtons->addStretch(1);
    stepsLayout->addLayout(stepButtons);
    layout->addWidget(m_stepsPanel);
    connect(add, &QPushButton::clicked, this, [this] { addStep(CueStep()); });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (m_steps->currentRow() >= 0)
            m_steps->removeRow(m_steps->currentRow());
    });
    for (const CueStep &step : cue.steps)
        addStep(step);

    auto *followForm = new QFormLayout;
    m_follow = new QComboBox(this);
    m_follow->addItem(tr("Only when I press GO"), static_cast<int>(CueFollow::None));
    m_follow->addItem(tr("After the previous cue starts"), static_cast<int>(CueFollow::AfterStart));
    m_follow->addItem(tr("After the previous cue ends"), static_cast<int>(CueFollow::AfterEnd));
    m_follow->setCurrentIndex(m_follow->findData(static_cast<int>(cue.follow)));
    followForm->addRow(tr("Starts:"), m_follow);
    m_followDelay = spin(0.0, 3600.0, cue.followDelay, tr(" s"), this);
    followForm->addRow(tr("Wait:"), m_followDelay);
    layout->addLayout(followForm);
    connect(m_follow, &QComboBox::currentIndexChanged, this,
            [this] { m_followDelay->setEnabled(m_follow->currentData().toInt() != static_cast<int>(CueFollow::None)); });
    m_followDelay->setEnabled(cue.follow != CueFollow::None);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_target, &QComboBox::currentIndexChanged, this, &CueDialog::updateTarget);
    updateTarget();
    resize(640, 520);
}

void CueDialog::updateTarget()
{
    m_stepsPanel->setVisible(m_target->currentData().toString().isEmpty());
}

void CueDialog::addStep(const CueStep &step)
{
    const int row = m_steps->rowCount();
    m_steps->insertRow(row);
    auto *button = new QComboBox(m_steps);
    for (const Choice &choice : std::as_const(m_choices))
        button->addItem(choice.text);
    // A step whose button is gone, or a new one, shows the first button.
    const Library::Location where = m_library.locate(step.uid);
    for (int i = 0; i < m_choices.size(); ++i) {
        if (where.valid() && m_choices[i].paletteId == where.paletteId && m_choices[i].slot == where.slot)
            button->setCurrentIndex(i);
    }
    m_steps->setCellWidget(row, ColButton, button);

    auto *action = new QComboBox(m_steps);
    action->addItem(tr("Play"), static_cast<int>(GroupAction::Play));
    action->addItem(tr("Stop"), static_cast<int>(GroupAction::Stop));
    action->addItem(tr("Fade to a level"), static_cast<int>(GroupAction::FadeTo));
    action->addItem(tr("Fade out and stop"), static_cast<int>(GroupAction::FadeOut));
    action->addItem(tr("Restart"), static_cast<int>(GroupAction::Restart));
    action->addItem(tr("Finish the repeated part"), static_cast<int>(GroupAction::Devamp));
    action->setCurrentIndex(action->findData(static_cast<int>(step.action)));
    m_steps->setCellWidget(row, ColAction, action);
    m_steps->setCellWidget(row, ColDelay, spin(0.0, 3600.0, step.delay, tr(" s"), m_steps));
    m_steps->setCellWidget(row, ColLevel, spin(-60.0, 24.0, step.gainDb, tr(" dB"), m_steps));
    m_steps->setCellWidget(row, ColFade, spin(0.0, 60.0, step.fade, tr(" s"), m_steps));
    m_steps->setColumnWidth(ColAction, 140);
    for (int c : {ColDelay, ColLevel, ColFade})
        m_steps->setColumnWidth(c, 90);
}

Cue CueDialog::result()
{
    Cue cue = m_cue;
    cue.number = m_number->text().trimmed();
    cue.title = m_title->text().trimmed();
    cue.script = m_script->text().trimmed();
    cue.line = m_line->text().trimmed();
    cue.note = m_note->toPlainText().trimmed();
    cue.groupId = m_target->currentData().toString();
    if (m_outputs)
        cue.outputs = m_outputs->mask();
    cue.steps.clear();
    if (cue.groupId.isEmpty()) {
        for (int row = 0; row < m_steps->rowCount(); ++row) {
            const int index = qobject_cast<QComboBox *>(m_steps->cellWidget(row, ColButton))->currentIndex();
            if (index < 0 || index >= m_choices.size())
                continue;
            CueStep step;
            step.uid = m_library.ensureUid(m_choices[index].paletteId, m_choices[index].slot);
            step.action = static_cast<GroupAction>(
                qobject_cast<QComboBox *>(m_steps->cellWidget(row, ColAction))->currentData().toInt());
            step.delay = qobject_cast<QDoubleSpinBox *>(m_steps->cellWidget(row, ColDelay))->value();
            step.gainDb = qobject_cast<QDoubleSpinBox *>(m_steps->cellWidget(row, ColLevel))->value();
            step.fade = qobject_cast<QDoubleSpinBox *>(m_steps->cellWidget(row, ColFade))->value();
            if (step.action != GroupAction::Play && step.action != GroupAction::FadeTo)
                step.gainDb = 0.0;
            if (step.action != GroupAction::FadeTo && step.action != GroupAction::FadeOut)
                step.fade = 0.0;
            cue.steps.append(step);
        }
    }
    cue.follow = static_cast<CueFollow>(m_follow->currentData().toInt());
    cue.followDelay = cue.follow == CueFollow::None ? 0.0 : m_followDelay->value();
    return cue;
}

} // namespace ojp
