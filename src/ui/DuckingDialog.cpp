// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "DuckingDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace ojp {

DuckingDialog::DuckingDialog(const Jingle &jingle, QWidget *parent)
    : QDialog(parent)
    , m_jingle(jingle)
{
    setWindowTitle(tr("Ducking of “%1”").arg(jingle.caption()));
    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel(tr("While this sound plays, the other sounds are lowered, then come back. Use it for "
                                "a voice over a music bed. Sounds that duck are never lowered themselves."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    m_enabled = new QCheckBox(tr("Lower the other sounds while this one plays"), this);
    m_enabled->setChecked(jingle.duck);
    layout->addWidget(m_enabled);

    auto *form = new QFormLayout;
    auto spin = [this](double min, double max, double value, double step, const QString &suffix) {
        auto *box = new QDoubleSpinBox(this);
        box->setRange(min, max);
        box->setDecimals(1);
        box->setSingleStep(step);
        box->setSuffix(suffix);
        box->setValue(value);
        return box;
    };
    m_amount = spin(-60.0, 0.0, jingle.duckDb, 0.5, tr(" dB"));
    m_amount->setToolTip(tr("How far the other sounds go down."));
    form->addRow(tr("Lower by:"), m_amount);
    m_down = spin(0.0, 30.0, jingle.duckDown, 0.1, tr(" s"));
    m_down->setToolTip(tr("Time the other sounds take to go down when this one starts."));
    form->addRow(tr("Going down:"), m_down);
    m_up = spin(0.0, 30.0, jingle.duckUp, 0.1, tr(" s"));
    m_up->setToolTip(tr("Time the other sounds take to come back when this one ends."));
    form->addRow(tr("Coming back:"), m_up);
    m_scope = new QComboBox(this);
    m_scope->addItem(tr("All the other sounds"), false);
    m_scope->addItem(tr("The other sounds of this palette"), true);
    m_scope->setCurrentIndex(jingle.duckPaletteOnly ? 1 : 0);
    form->addRow(tr("Lowers:"), m_scope);
    layout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(m_enabled, &QCheckBox::toggled, this, &DuckingDialog::updateFields);
    updateFields();
}

void DuckingDialog::updateFields()
{
    const bool on = m_enabled->isChecked();
    m_amount->setEnabled(on);
    m_down->setEnabled(on);
    m_up->setEnabled(on);
    m_scope->setEnabled(on);
}

Jingle DuckingDialog::result() const
{
    Jingle jingle = m_jingle;
    jingle.duck = m_enabled->isChecked();
    jingle.duckDb = m_amount->value();
    jingle.duckDown = m_down->value();
    jingle.duckUp = m_up->value();
    jingle.duckPaletteOnly = m_scope->currentData().toBool();
    return jingle;
}

} // namespace ojp
