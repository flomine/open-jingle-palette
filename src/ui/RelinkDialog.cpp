// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "RelinkDialog.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace ojp {

RelinkDialog::RelinkDialog(const QVector<MissingSound> &missing, const QString &startFolder, QWidget *parent)
    : QDialog(parent)
    , m_missing(missing)
    , m_folder(startFolder)
{
    setWindowTitle(tr("Missing sounds"));
    resize(760, 460);
    auto *layout = new QVBoxLayout(this);

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    layout->addWidget(m_summary);

    m_table = new QTableWidget(static_cast<int>(m_missing.size()), 3, this);
    m_table->setHorizontalHeaderLabels({tr("Sound"), tr("Used by"), tr("New location")});
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnWidth(0, 260);
    m_table->setColumnWidth(1, 150);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { locateSelected(); });
    layout->addWidget(m_table, 1);

    auto *row = new QHBoxLayout;
    auto *search = new QPushButton(tr("Search a folder…"), this);
    search->setToolTip(tr("Look for the sounds in a folder and its subfolders: by name, then by size and content"));
    connect(search, &QPushButton::clicked, this, &RelinkDialog::searchInFolder);
    auto *locate = new QPushButton(tr("Locate…"), this);
    locate->setToolTip(tr("Choose the file of the selected sound. The other sounds of the same folder follow."));
    connect(locate, &QPushButton::clicked, this, &RelinkDialog::locateSelected);
    row->addWidget(search);
    row->addWidget(locate);
    row->addStretch(1);
    layout->addLayout(row);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Relink"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    refresh();
}

void RelinkDialog::refresh()
{
    for (int row = 0; row < m_missing.size(); ++row) {
        const MissingSound &sound = m_missing[row];
        auto *name = new QTableWidgetItem(QDir::toNativeSeparators(sound.path));
        name->setToolTip(sound.path);
        auto *used = new QTableWidgetItem(sound.usedBy.size() > 1
                                              ? tr("%1 and %n other(s)", nullptr, static_cast<int>(sound.usedBy.size()) - 1)
                                                    .arg(sound.usedBy.first())
                                              : sound.usedBy.value(0));
        used->setToolTip(sound.usedBy.join(QLatin1Char('\n')));
        QString text;
        const auto change = m_changes.constFind(sound.path);
        const RelinkCandidate candidate = m_candidates.value(sound.path);
        if (change != m_changes.constEnd()) {
            text = QDir::toNativeSeparators(change.value());
            if (candidate.byContent && candidate.found == change.value())
                text += tr("  (same content, other name)");
        } else if (!candidate.alternatives.isEmpty()) {
            text = tr("%n file(s) with this name: use Locate…", nullptr, static_cast<int>(candidate.alternatives.size()));
        } else {
            text = tr("Not found");
        }
        auto *where = new QTableWidgetItem(text);
        if (change == m_changes.constEnd())
            where->setForeground(QApplication::palette().color(QPalette::Disabled, QPalette::Text));
        m_table->setItem(row, 0, name);
        m_table->setItem(row, 1, used);
        m_table->setItem(row, 2, where);
    }
    m_summary->setText(tr("%n sound(s) cannot be found. %1 will be relinked.", nullptr, static_cast<int>(m_missing.size()))
                           .arg(m_changes.size()));
}

void RelinkDialog::searchInFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(this, tr("Folder to search"), m_folder);
    if (folder.isEmpty())
        return;
    m_folder = folder;
    setCursor(Qt::WaitCursor);
    m_candidates = searchFolder(m_missing, folder);
    for (auto it = m_candidates.cbegin(); it != m_candidates.cend(); ++it) {
        if (!it.value().found.isEmpty())
            m_changes.insert(it.key(), it.value().found);
    }
    // A sound found under the same name shows where its whole folder went.
    for (const MissingSound &sound : std::as_const(m_missing)) {
        const auto change = m_changes.constFind(sound.path);
        if (change != m_changes.constEnd() && nameOf(change.value()) == nameOf(sound.path))
            followMovedFolder(folderOf(sound.path), QFileInfo(change.value()).absolutePath());
    }
    unsetCursor();
    refresh();
}

void RelinkDialog::locateSelected()
{
    const int row = m_table->currentRow();
    if (row < 0 || row >= m_missing.size()) {
        QMessageBox::information(this, windowTitle(), tr("Select a sound first."));
        return;
    }
    const MissingSound &sound = m_missing[row];
    const QString file = QFileDialog::getOpenFileName(this, tr("Where is “%1”?").arg(nameOf(sound.path)), m_folder,
                                                      tr("All files") + QStringLiteral(" (*)"));
    if (file.isEmpty())
        return;
    m_folder = QFileInfo(file).absolutePath();
    m_changes.insert(sound.path, QDir::cleanPath(file));
    // Same file name: the whole folder was moved, so its other sounds follow.
    int others = 0;
    if (nameOf(file).compare(nameOf(sound.path), Qt::CaseInsensitive) == 0)
        others = followMovedFolder(folderOf(sound.path), m_folder);
    refresh();
    if (others > 0)
        m_summary->setText(m_summary->text() + QLatin1Char(' ')
                           + tr("%n other sound(s) of the same folder followed.", nullptr, others));
}

int RelinkDialog::followMovedFolder(const QString &oldFolder, const QString &newFolder)
{
    int count = 0;
    for (const MissingSound &sound : std::as_const(m_missing)) {
        if (m_changes.contains(sound.path))
            continue;
        const QString moved = remapPath(sound.path, oldFolder, newFolder);
        if (!moved.isEmpty() && QFileInfo(moved).isFile()) {
            m_changes.insert(sound.path, moved);
            ++count;
        }
    }
    return count;
}

} // namespace ojp
