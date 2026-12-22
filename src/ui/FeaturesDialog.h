// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QDialog>
#include <QMap>
#include <QWidget>

class QCheckBox;

namespace ojp {

// One check box per part of the program that can be hidden. It is the first tab of the settings
// and, on the first start, the content of a small window of its own.
class FeaturesPage : public QWidget {
    Q_OBJECT
public:
    // `enabled`: feature id -> shown. `notes`: feature id -> what it still holds (shown under the
    // box when the feature is switched off, so that it is not forgotten).
    FeaturesPage(const QMap<QString, bool> &enabled, const QMap<QString, QString> &notes, QWidget *parent = nullptr);

    QMap<QString, bool> values() const;

signals:
    void toggled(const QString &id, bool shown);

private:
    QMap<QString, QCheckBox *> m_boxes;
};

class FeaturesDialog : public QDialog {
    Q_OBJECT
public:
    FeaturesDialog(const QMap<QString, bool> &enabled, const QMap<QString, QString> &notes, QWidget *parent = nullptr);

    QMap<QString, bool> values() const { return m_page->values(); }

private:
    FeaturesPage *m_page = nullptr;
};

} // namespace ojp
