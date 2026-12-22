// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "JingleButton.h"
#include "MainWindowSupport.h"
#include "model/LegacyImport.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace ojp {

using namespace window_support;

void MainWindow::refreshPaletteList()
{
    const QSignalBlocker blocker(m_paletteList);
    m_paletteList->clear();
    for (const Palette &palette : m_library.palettes)
        m_paletteList->addItem(palette.name);
    if (m_current >= 0 && m_current < m_paletteList->count())
        m_paletteList->setCurrentRow(m_current);
}

Palette &MainWindow::currentPalette()
{
    return m_library.palettes[m_current];
}

Jingle &MainWindow::jingleAt(int slot)
{
    if (Player::isHotSlot(slot))
        return m_library.hot.jingles[slot - Player::kFirstHotSlot];
    return currentPalette().jingles[slot];
}

JingleButton *MainWindow::buttonAt(int slot)
{
    if (Player::isHotSlot(slot))
        return m_hotButtons[slot - Player::kFirstHotSlot];
    return m_buttons[slot];
}

void MainWindow::wireButton(JingleButton *button)
{
    button->setEditingLocked(m_showMode);
    connect(button, &JingleButton::pressed, this, &MainWindow::onButtonPressed);
    connect(button, &JingleButton::released, this, &MainWindow::onButtonReleased);
    connect(button, &JingleButton::contextMenuRequested, this, &MainWindow::showButtonMenu);
    connect(button, &JingleButton::filesDropped, this, &MainWindow::assignFiles);
    connect(button, &JingleButton::gainEdited, this, [this](int slot, double db) {
        Jingle &jingle = jingleAt(slot);
        if (jingle.isEmpty() || jingle.gainDb == db)
            return;
        jingle.gainDb = db;
        paletteChanged();
    });
    connect(button, &JingleButton::buttonDropped, this, &MainWindow::dropButton);
}

void MainWindow::buildGrid(int rows, int columns)
{
    if (m_buttons.size() == rows * columns && m_gridColumns == columns)
        return;
    for (JingleButton *button : m_buttons) {
        m_grid->removeWidget(button);
        button->hide();
        button->deleteLater();
    }
    m_buttons.clear();
    const JingleButton::Appearance appearance = m_settings.buttonAppearance();
    for (int slot = 0; slot < rows * columns; ++slot) {
        auto *button = new JingleButton(slot, centralWidget());
        button->setAppearance(appearance);
        wireButton(button);
        m_grid->addWidget(button, slot / columns, slot % columns);
        m_buttons.append(button);
    }
    // Every row and column shares the space equally.
    for (int row = 0; row < rows; ++row)
        m_grid->setRowStretch(row, 1);
    for (int column = 0; column < columns; ++column)
        m_grid->setColumnStretch(column, 1);
    for (int row = rows; row < Palette::kMaxRows; ++row)
        m_grid->setRowStretch(row, 0);
    for (int column = columns; column < Palette::kMaxColumns; ++column)
        m_grid->setColumnStretch(column, 0);
    m_gridColumns = columns;
}

void MainWindow::applyHotRows()
{
    m_hotRows = featureOn(feature::kHot) ? std::clamp(m_settings.hotRows(), 0, Player::kHotSlots / kHotColumns) : 0;
    m_hotPanel->setVisible(m_hotRows > 0);
    // Hot rows get the same height as the palette rows.
    m_buttonsColumn->setStretch(0, std::max(1, m_hotRows));
    for (int i = 0; i < m_hotButtons.size(); ++i)
        m_hotButtons[i]->setVisible(i < visibleHotSlots());
}

void MainWindow::selectPalette(int index)
{
    if (index < 0 || index >= m_library.palettes.size())
        return;
    m_current = index;
    if (m_paletteList->currentRow() != index) {
        const QSignalBlocker blocker(m_paletteList);
        m_paletteList->setCurrentRow(index);
    }
    if (m_project.fileName.isEmpty())
        m_settings.setCurrentPalette(currentPalette().id);
    m_project.currentPalette = currentPalette().id;
    buildGrid(currentPalette().rows, currentPalette().columns);
    m_player.setHotJingles(m_library.hot);
    m_player.setPalette(currentPalette());
    updateGridInfo();
    onTick();
}

void MainWindow::stepPalette(int delta)
{
    if (m_library.palettes.isEmpty())
        return;
    const int count = m_library.palettes.size();
    selectPalette(((m_current + delta) % count + count) % count);
}

void MainWindow::paletteChanged()
{
    m_player.setHotJingles(m_library.hot);
    m_player.setPalette(currentPalette());
    requestLoudness();
    startPreload();
    refreshGroupList();
    updateGridInfo();
    scheduleSave();
    onTick();
}

void MainWindow::newPalette()
{
    if (refuseIfLocked())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("New palette"), tr("Name of the new palette:"),
                                               QLineEdit::Normal, m_library.uniqueName(tr("New palette")), &ok);
    if (!ok)
        return;
    m_library.palettes.append(Palette::create(m_library.uniqueName(name)));
    refreshPaletteList();
    selectPalette(m_library.palettes.size() - 1);
    scheduleSave();
}

void MainWindow::renamePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename palette"), tr("New name:"), QLineEdit::Normal,
                                               currentPalette().name, &ok)
                             .trimmed();
    if (!ok || name.isEmpty() || name == currentPalette().name)
        return;
    const int existing = m_library.indexOfName(name);
    if (existing >= 0 && existing != m_current) {
        QMessageBox::information(this, windowTitle(), tr("Another palette is already named “%1”.").arg(name));
        return;
    }
    currentPalette().name = name;
    refreshPaletteList();
    paletteChanged();
}

void MainWindow::duplicatePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    Palette copy = currentPalette();
    copy.id = Palette::create(QString()).id;
    copy.name = m_library.uniqueName(tr("%1 (copy)").arg(currentPalette().name));
    for (Jingle &jingle : copy.jingles)
        jingle.forgetIdentity(); // the copy is not part of the groups of the original
    m_library.palettes.insert(m_current + 1, copy);
    refreshPaletteList();
    selectPalette(m_current + 1);
    scheduleSave();
}

void MainWindow::deletePalette()
{
    if (refuseIfLocked())
        return;
    if (m_current < 0)
        return;
    for (int slot = 0; slot < currentPalette().size(); ++slot) {
        if (m_player.isSlotActive(slot)) {
            QMessageBox::information(this, windowTitle(), tr("This palette has jingles on air."));
            return;
        }
    }
    if (QMessageBox::question(this, windowTitle(), tr("Delete the palette “%1”?").arg(currentPalette().name))
        != QMessageBox::Yes)
        return;
    m_library.palettes.removeAt(m_current);
    if (m_library.palettes.isEmpty())
        m_library.palettes.append(Palette::create(tr("My palette")));
    m_current = std::min(m_current, static_cast<int>(m_library.palettes.size()) - 1);
    refreshPaletteList();
    selectPalette(m_current);
    scheduleSave();
}

void MainWindow::importPalettes()
{
    if (refuseIfLocked())
        return;
    const QString file = QFileDialog::getOpenFileName(
        this, tr("Import palettes"), m_settings.lastFolder(),
        tr("Palettes") + QStringLiteral(" (*.ini *.json);;") + tr("All files") + QStringLiteral(" (*)"));
    if (file.isEmpty())
        return;
    m_settings.setLastFolder(QFileInfo(file).absolutePath());

    QVector<Palette> imported;
    QString summary;
    if (file.endsWith(QLatin1String(".json"), Qt::CaseInsensitive)) {
        Library backup;
        QString error;
        if (!backup.load(file, &error)) {
            QMessageBox::warning(this, windowTitle(), tr("This file cannot be imported: %1").arg(error));
            return;
        }
        imported = backup.palettes;
    } else {
        const LegacyImportResult result = importLegacyPalettes(file);
        if (!result.error.isEmpty()) {
            QMessageBox::warning(this, windowTitle(), tr("This file cannot be imported: %1").arg(result.error));
            return;
        }
        imported = result.palettes;
        if (result.missingCount > 0)
            summary = tr("%n audio file(s) could not be found. Use “Assign” to locate them.", nullptr,
                         result.missingCount);
    }

    for (Palette palette : imported) {
        palette.name = m_library.uniqueName(palette.name);
        for (Jingle &jingle : palette.jingles)
            jingle.forgetIdentity(); // the groups of another library do not exist here
        if (m_library.indexOfId(palette.id) >= 0)
            palette.id = Palette::create(QString()).id;
        m_library.palettes.append(palette);
    }
    refreshPaletteList();
    selectPalette(m_library.palettes.size() - imported.size());
    scheduleSave();
    QMessageBox::information(this, windowTitle(),
                             (tr("%n palette(s) imported.", nullptr, imported.size()) + QLatin1Char(' ') + summary)
                                 .trimmed());
}

void MainWindow::exportPalettes()
{
    QString file = QFileDialog::getSaveFileName(this, tr("Export palettes"),
                                                QDir(m_settings.lastFolder()).filePath(QStringLiteral("palettes.json")),
                                                tr("Palettes") + QStringLiteral(" (*.json)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".json"), Qt::CaseInsensitive))
        file += QStringLiteral(".json");
    QString error;
    if (!m_library.save(file, &error))
        QMessageBox::warning(this, windowTitle(), tr("The palettes could not be saved: %1").arg(error));
    else
        showMessage(tr("Palettes exported to %1").arg(QDir::toNativeSeparators(file)));
}

bool MainWindow::gridChangeAllowed()
{
    for (int slot = 0; slot < currentPalette().size(); ++slot) {
        if (m_player.isSlotActive(slot)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("The grid cannot change while jingles of this palette are on air."));
            return false;
        }
    }
    return true;
}

void MainWindow::updateGridInfo()
{
    if (m_current < 0)
        return;
    const Palette &palette = currentPalette();
    m_gridInfo->setText(tr("%1 rows × %2 columns").arg(palette.rows).arg(palette.columns));
    m_addRow->setEnabled(palette.rows < Palette::kMaxRows);
    m_removeRow->setEnabled(palette.rows > Palette::kMinRows);
    m_addColumn->setEnabled(palette.columns < Palette::kMaxColumns);
    m_removeColumn->setEnabled(palette.columns > Palette::kMinColumns);
}

void MainWindow::insertRow(int at)
{
    if (refuseIfLocked())
        return;
    if (currentPalette().rows >= Palette::kMaxRows) {
        showMessage(tr("A palette has at most %1 rows.").arg(Palette::kMaxRows));
        return;
    }
    if (!gridChangeAllowed())
        return;
    currentPalette().insertRow(at);
    buildGrid(currentPalette().rows, currentPalette().columns);
    paletteChanged();
}

void MainWindow::deleteRow(int row)
{
    if (refuseIfLocked())
        return;
    Palette &palette = currentPalette();
    if (palette.rows <= Palette::kMinRows) {
        showMessage(tr("A palette has at least one row."));
        return;
    }
    if (!gridChangeAllowed())
        return;
    // A row holding sounds is never deleted before its sounds have been moved.
    const QVector<int> assigned = palette.assignedInRow(row);
    if (!assigned.isEmpty()) {
        const int count = static_cast<int>(assigned.size());
        Palette moved = palette;
        if (!moved.freeRow(row)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("Row %1 cannot be deleted: %n button(s) assigned (%2), and there are not "
                                        "enough free buttons to move them.", nullptr, count)
                                         .arg(row + 1)
                                         .arg(buttonNumbers(assigned)));
            return;
        }
        if (QMessageBox::question(this, windowTitle(),
                                  tr("Row %1 holds %n sound(s) (button(s) %2). Move them to free buttons and "
                                     "delete the row?", nullptr, count)
                                      .arg(row + 1)
                                      .arg(buttonNumbers(assigned)))
            != QMessageBox::Yes)
            return;
        palette = moved;
    }
    palette.removeRow(row);
    buildGrid(palette.rows, palette.columns);
    paletteChanged();
}

void MainWindow::insertColumn(int at)
{
    if (refuseIfLocked())
        return;
    if (currentPalette().columns >= Palette::kMaxColumns) {
        showMessage(tr("A palette has at most %1 columns.").arg(Palette::kMaxColumns));
        return;
    }
    if (!gridChangeAllowed())
        return;
    currentPalette().insertColumn(at);
    buildGrid(currentPalette().rows, currentPalette().columns);
    paletteChanged();
}

void MainWindow::deleteColumn(int column)
{
    if (refuseIfLocked())
        return;
    Palette &palette = currentPalette();
    if (palette.columns <= Palette::kMinColumns) {
        showMessage(tr("A palette has at least %1 columns.").arg(Palette::kMinColumns));
        return;
    }
    if (!gridChangeAllowed())
        return;
    const QVector<int> assigned = palette.assignedInColumn(column);
    if (!assigned.isEmpty()) {
        const int count = static_cast<int>(assigned.size());
        Palette moved = palette;
        if (!moved.freeColumn(column)) {
            QMessageBox::information(this, windowTitle(),
                                     tr("Column %1 cannot be deleted: %n button(s) assigned (%2), and there are "
                                        "not enough free buttons to move them.", nullptr, count)
                                         .arg(column + 1)
                                         .arg(buttonNumbers(assigned)));
            return;
        }
        if (QMessageBox::question(this, windowTitle(),
                                  tr("Column %1 holds %n sound(s) (button(s) %2). Move them to free buttons and "
                                     "delete the column?", nullptr, count)
                                      .arg(column + 1)
                                      .arg(buttonNumbers(assigned)))
            != QMessageBox::Yes)
            return;
        palette = moved;
    }
    palette.removeColumn(column);
    buildGrid(palette.rows, palette.columns);
    paletteChanged();
}

void MainWindow::dropButton(int from, int to, bool copy)
{
    if (refuseIfLocked())
        return;
    if (from == to || !(Player::isHotSlot(from) || (from >= 0 && from < currentPalette().size())))
        return;
    if (refuseIfOnAir(to) || (!copy && refuseIfOnAir(from)))
        return;
    Jingle &source = jingleAt(from);
    Jingle &target = jingleAt(to);
    if (copy) {
        if (source == target)
            return;
        if (!target.isEmpty()
            && QMessageBox::question(this, windowTitle(),
                                     tr("Replace “%1” on this button with “%2”?").arg(target.caption(),
                                                                                    source.caption()))
                   != QMessageBox::Yes)
            return;
        target = source;
        target.forgetIdentity();
    } else {
        // The target takes the place of the moved button.
        std::swap(source, target);
    }
    paletteChanged();
}

int MainWindow::slotUnderCursor() const
{
    for (const JingleButton *button : m_buttons) {
        if (button->underMouse())
            return button->slot();
    }
    for (const JingleButton *button : m_hotButtons) {
        if (button->isVisible() && button->underMouse())
            return button->slot();
    }
    return -1;
}

} // namespace ojp
