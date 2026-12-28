// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "GroupRoleDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace ojp {

GroupRoleDialog::GroupRoleDialog(const Jingle &jingle, const QString &groupName, QWidget *parent)
    : QDialog(parent)
    , m_jingle(jingle)
{
    setWindowTitle(tr("Role in the group “%1”").arg(groupName));
    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel(tr("What “%1” does when the group starts.").arg(jingle.caption()), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *form = new QFormLayout;
    m_action = new QComboBox(this);
    m_action->addItem(tr("Play (pressing it starts the group)"), static_cast<int>(GroupAction::Play));
    m_action->addItem(tr("Stop"), static_cast<int>(GroupAction::Stop));
    m_action->addItem(tr("Fade to a level"), static_cast<int>(GroupAction::FadeTo));
    m_action->addItem(tr("Fade out and stop"), static_cast<int>(GroupAction::FadeOut));
    m_action->addItem(tr("Restart"), static_cast<int>(GroupAction::Restart));
    m_action->addItem(tr("Finish the repeated part"), static_cast<int>(GroupAction::Devamp));
    m_action->setCurrentIndex(m_action->findData(static_cast<int>(jingle.groupAction)));
    form->addRow(tr("Action:"), m_action);

    m_delay = new QDoubleSpinBox(this);
    m_delay->setRange(0.0, 600.0);
    m_delay->setDecimals(2);
    m_delay->setSingleStep(0.1);
    m_delay->setSuffix(tr(" s"));
    m_delay->setValue(jingle.groupDelay);
    m_delay->setToolTip(tr("Time between the start of the group and this action."));
    form->addRow(tr("Delay:"), m_delay);

    m_levelLabel = new QLabel(this);
    m_level = new QDoubleSpinBox(this);
    m_level->setRange(-60.0, 24.0);
    m_level->setDecimals(1);
    m_level->setSingleStep(0.5);
    m_level->setSuffix(tr(" dB"));
    m_level->setValue(jingle.groupGainDb);
    form->addRow(m_levelLabel, m_level);

    m_fadeLabel = new QLabel(tr("Fade time:"), this);
    m_fade = new QDoubleSpinBox(this);
    m_fade->setRange(0.0, 60.0);
    m_fade->setDecimals(1);
    m_fade->setSingleStep(0.5);
    m_fade->setSuffix(tr(" s"));
    m_fade->setSpecialValueText(tr("auto mix fade"));
    m_fade->setValue(jingle.groupFade);
    form->addRow(m_fadeLabel, m_fade);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_action, &QComboBox::currentIndexChanged, this, &GroupRoleDialog::updateFields);
    updateFields();
}

void GroupRoleDialog::updateFields()
{
    const auto action = static_cast<GroupAction>(m_action->currentData().toInt());
    const bool level = action == GroupAction::Play || action == GroupAction::FadeTo;
    m_levelLabel->setText(action == GroupAction::FadeTo ? tr("Level reached (compared with its volume):")
                                                        : tr("Volume (added to its own):"));
    m_level->setEnabled(level);
    m_levelLabel->setEnabled(level);
    const bool fade = action == GroupAction::FadeTo || action == GroupAction::FadeOut;
    m_fade->setEnabled(fade);
    m_fadeLabel->setEnabled(fade);
}

Jingle GroupRoleDialog::result() const
{
    Jingle jingle = m_jingle;
    jingle.groupAction = static_cast<GroupAction>(m_action->currentData().toInt());
    jingle.groupDelay = m_delay->value();
    jingle.groupGainDb = m_level->isEnabled() ? m_level->value() : 0.0;
    jingle.groupFade = m_fade->isEnabled() ? m_fade->value() : 0.0;
    return jingle;
}

} // namespace ojp
