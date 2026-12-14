// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/Relink.h"

#include <QDialog>
#include <QHash>

class QLabel;
class QTableWidget;

namespace ojp {

// Lists the sounds of the project that cannot be found and helps to find them
// again: by searching a folder, or by pointing to one file, which then also
// relinks the other sounds of the same moved folder.
class RelinkDialog : public QDialog {
    Q_OBJECT
public:
    explicit RelinkDialog(const QVector<MissingSound> &missing, const QString &startFolder, QWidget *parent = nullptr);

    // Old path -> new path, for the sounds that were found.
    const QHash<QString, QString> &changes() const { return m_changes; }

private:
    void refresh();
    void searchInFolder();
    void locateSelected();
    // Relinks the other missing sounds that sat in `oldFolder` to `newFolder`,
    // when the files are there. Returns how many were relinked.
    int followMovedFolder(const QString &oldFolder, const QString &newFolder);

    QVector<MissingSound> m_missing;
    QHash<QString, QString> m_changes;
    QHash<QString, RelinkCandidate> m_candidates;
    QString m_folder;
    QTableWidget *m_table = nullptr;
    QLabel *m_summary = nullptr;
};

} // namespace ojp
