// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Palette.h"

#include <QToolButton>

#include <functional>
#include <utility>

class QMenu;

namespace ojp {

// The outputs that can be chosen, with their names.
using OutputChoices = QVector<std::pair<int, QString>>;

// Fills a menu with a choice of outputs: `none` (nothing chosen), then one entry for each output.
// Outputs of `mask` that are not set up on this computer are listed too.
void fillOutputMenu(QMenu *menu, OutputMask mask, OutputChoices choices, const QString &none,
                    const std::function<void(OutputMask)> &changed);

// "2, 3" for a mask.
QString outputNumbers(OutputMask mask);

// A button that shows the chosen outputs and opens the menu.
class OutputPicker : public QToolButton {
    Q_OBJECT
public:
    OutputPicker(OutputMask mask, const OutputChoices &choices, const QString &none, QWidget *parent = nullptr);
    OutputMask mask() const { return m_mask; }

private:
    void refresh();

    OutputMask m_mask;
    OutputChoices m_choices;
    QString m_none;
};

} // namespace ojp
