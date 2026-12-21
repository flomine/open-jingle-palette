// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QDialog>
#include <QMap>

class QCheckBox;

namespace ojp {

// One check box per part of the program that can be hidden.
class FeaturesDialog : public QDialog {
    Q_OBJECT
public:
    // `enabled`: feature id -> shown. `notes`: feature id -> what it still holds (shown under the
    // box when the feature is switched off, so that it is not forgotten).
    FeaturesDialog(const QMap<QString, bool> &enabled, const QMap<QString, QString> &notes, QWidget *parent = nullptr);

    QMap<QString, bool> values() const;

private:
    QMap<QString, QCheckBox *> m_boxes;
};

} // namespace ojp
