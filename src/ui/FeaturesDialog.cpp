// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "FeaturesDialog.h"

#include "Features.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace ojp {

FeaturesPage::FeaturesPage(const QMap<QString, bool> &enabled, const QMap<QString, QString> &notes, QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    auto *intro = new QLabel(tr("Choose the parts of the program you work with. What you hide disappears from the "
                                "window, with its keys and MIDI actions; nothing is deleted, and you can bring it back "
                                "here at any time."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    for (const feature::Info &part : feature::list()) {
        auto *box = new QCheckBox(tr(part.title), this);
        box->setChecked(enabled.value(part.id, true));
        m_boxes.insert(part.id, box);
        connect(box, &QCheckBox::toggled, this, [this, id = part.id](bool on) { emit toggled(id, on); });
        layout->addWidget(box);
        auto *hint = new QLabel(tr(part.hint), this);
        hint->setWordWrap(true);
        hint->setContentsMargins(24, 0, 0, 0);
        hint->setEnabled(false);
        layout->addWidget(hint);
        if (notes.contains(part.id)) {
            auto *note = new QLabel(notes.value(part.id), this);
            note->setWordWrap(true);
            note->setContentsMargins(24, 0, 0, 0);
            note->setVisible(!box->isChecked());
            connect(box, &QCheckBox::toggled, note, [note](bool on) { note->setVisible(!on); });
            layout->addWidget(note);
        }
    }

    auto *all = new QPushButton(tr("Show everything"), this);
    connect(all, &QPushButton::clicked, this, [this] {
        for (QCheckBox *box : std::as_const(m_boxes))
            box->setChecked(true);
    });
    auto *row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(all);
    layout->addLayout(row);
    layout->addStretch(1);
}

QMap<QString, bool> FeaturesPage::values() const
{
    QMap<QString, bool> result;
    for (auto it = m_boxes.cbegin(); it != m_boxes.cend(); ++it)
        result.insert(it.key(), it.value()->isChecked());
    return result;
}

FeaturesDialog::FeaturesDialog(const QMap<QString, bool> &enabled, const QMap<QString, QString> &notes, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Features"));
    auto *layout = new QVBoxLayout(this);
    m_page = new FeaturesPage(enabled, notes, this);
    layout->addWidget(m_page);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}

} // namespace ojp
