// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "OutputMenu.h"

#include <QAction>
#include <QCoreApplication>
#include <QMenu>
#include <QStringList>

#include <algorithm>

namespace ojp {

namespace {

struct MenuText {
    Q_DECLARE_TR_FUNCTIONS(OutputMenu)
};

} // namespace

QString outputNumbers(OutputMask mask)
{
    QStringList numbers;
    for (int i = 0; i < kOutputCount; ++i) {
        if (mask & (1u << i))
            numbers << QString::number(i + 1);
    }
    return numbers.join(QStringLiteral(", "));
}

void fillOutputMenu(QMenu *menu, OutputMask mask, OutputChoices choices, const QString &none,
                    const std::function<void(OutputMask)> &changed)
{
    for (int i = 0; i < kOutputCount; ++i) {
        const bool known = std::any_of(choices.cbegin(), choices.cend(), [i](const auto &choice) { return choice.first == i; });
        if (!known && (mask & (1u << i)))
            choices.append({i, MenuText::tr("Output %1 (not set up on this computer)").arg(i + 1)});
    }
    QAction *nothing = menu->addAction(none, menu, [changed] { changed(0); });
    nothing->setCheckable(true);
    nothing->setChecked(mask == 0);
    menu->addSeparator();
    for (const auto &[output, name] : std::as_const(choices)) {
        const OutputMask bit = 1u << output;
        QAction *action = menu->addAction(QStringLiteral("%1 — %2").arg(output + 1).arg(name), menu,
                                          [changed, mask, bit] { changed(mask ^ bit); });
        action->setCheckable(true);
        action->setChecked(mask & bit);
    }
}

OutputPicker::OutputPicker(OutputMask mask, const OutputChoices &choices, const QString &none, QWidget *parent)
    : QToolButton(parent)
    , m_mask(mask)
    , m_choices(choices)
    , m_none(none)
{
    setPopupMode(QToolButton::InstantPopup);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *menu = new QMenu(this);
    setMenu(menu);
    connect(menu, &QMenu::aboutToShow, this, [this, menu] {
        menu->clear();
        fillOutputMenu(menu, m_mask, m_choices, m_none, [this](OutputMask chosen) {
            m_mask = chosen;
            refresh();
        });
    });
    refresh();
}

void OutputPicker::refresh()
{
    QStringList names;
    for (const auto &[output, name] : std::as_const(m_choices)) {
        if (m_mask & (1u << output))
            names << name;
    }
    if (m_mask == 0)
        setText(m_none);
    else
        setText(names.isEmpty() ? outputNumbers(m_mask) : names.join(QStringLiteral(", ")));
}

} // namespace ojp
