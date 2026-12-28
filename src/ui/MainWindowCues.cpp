// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/Log.h"
#include "CueDialog.h"
#include "CueExport.h"
#include "CueScreen.h"
#include "DisplayPanel.h"
#include "Features.h"
#include "model/CueCsv.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIODevice>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QLocale>
#include <QTabWidget>
#include <QTime>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace ojp {

QWidget *MainWindow::buildCuesTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    m_cueCurrent = new QLabel(page);
    m_cueCurrent->setWordWrap(true);
    m_cueCurrent->setStyleSheet(QStringLiteral("color: #8a919c;"));
    layout->addWidget(m_cueCurrent);
    m_cueNext = new QLabel(page);
    m_cueNext->setWordWrap(true);
    QFont big = m_cueNext->font();
    big.setBold(true);
    big.setPointSizeF(big.pointSizeF() * 1.15);
    m_cueNext->setFont(big);
    layout->addWidget(m_cueNext);

    m_goButton = new QPushButton(tr("GO"), page);
    m_goButton->setMinimumHeight(84);
    m_goButton->setFocusPolicy(Qt::NoFocus);
    m_goButton->setStyleSheet(QStringLiteral(
        "QPushButton { background: #2e9e47; color: white; font-size: 30px; font-weight: bold; border-radius: 8px; }"
        "QPushButton:pressed { background: #23773a; } QPushButton:disabled { background: #2a2e35; color: #5b616b; }"));
    connect(m_goButton, &QPushButton::clicked, this, &MainWindow::cueGo);
    layout->addWidget(m_goButton);

    m_undoGoButton = new QPushButton(tr("Undo GO"), page);
    m_undoGoButton->setToolTip(tr("Take back the last GO: stops what that cue started and puts the cursor back on it"));
    m_undoGoButton->setFocusPolicy(Qt::NoFocus);
    connect(m_undoGoButton, &QPushButton::clicked, this, &MainWindow::cueUndo);
    layout->addWidget(m_undoGoButton);

    auto *move = new QHBoxLayout;
    auto *back = new QPushButton(tr("◀ Back"), page);
    back->setToolTip(tr("Move the cursor to the previous cue without playing"));
    auto *forward = new QPushButton(tr("Skip ▶"), page);
    forward->setToolTip(tr("Move the cursor to the next cue without playing"));
    auto *fadeAll = new QPushButton(tr("Fade all"), page);
    fadeAll->setToolTip(tr("Bring every sound down (blackout, interval); the duration is set in the settings"));
    for (QPushButton *b : {back, forward, fadeAll}) {
        b->setFocusPolicy(Qt::NoFocus);
        move->addWidget(b);
    }
    connect(back, &QPushButton::clicked, this, [this] { cueMove(-1); });
    connect(forward, &QPushButton::clicked, this, [this] { cueMove(1); });
    connect(fadeAll, &QPushButton::clicked, this, [this] { m_player.fadeAll(m_settings.fadeAllSeconds()); });
    layout->addLayout(move);

    auto *screenRow = new QHBoxLayout;
    auto *resume = new QPushButton(tr("Resume here"), page);
    resume->setToolTip(tr("For rehearsals: stop everything, go to the selected cue and start the ambiences that "
                          "should be heard at that point"));
    auto *screen = new QPushButton(tr("Full screen"), page);
    screen->setToolTip(tr("The cue list in large type, with the cue line and the notes (F11)"));
    for (QPushButton *b : {resume, screen}) {
        b->setFocusPolicy(Qt::NoFocus);
        screenRow->addWidget(b);
    }
    connect(resume, &QPushButton::clicked, this, &MainWindow::resumeAtCue);
    connect(screen, &QPushButton::clicked, this, [this] { showCueScreen(true); });
    layout->addLayout(screenRow);

    m_cueList = new QListWidget(page);
    m_cueList->setFocusPolicy(Qt::NoFocus);
    m_cueList->setToolTip(tr("Double-click a cue to put the cursor on it (for rehearsals)"));
    connect(m_cueList, &QListWidget::itemDoubleClicked, this,
            [this] { m_player.setCueCursor(m_cueList->currentRow()); });
    layout->addWidget(m_cueList, 1);

    auto *edit = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, std::function<void()> action) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, std::move(action));
        edit->addWidget(button, row, column);
    };
    add(tr("Add"), tr("Add a cue after the selected one"), 0, 0, [this] { addCue(); });
    add(tr("Edit"), tr("Edit the selected cue"), 0, 1, [this] { editCue(); });
    add(tr("Delete"), tr("Delete the selected cue"), 0, 2, [this] { deleteCue(); });
    add(tr("Up"), tr("Move the selected cue up"), 1, 0, [this] { moveCue(-1); });
    add(tr("Down"), tr("Move the selected cue down"), 1, 1, [this] { moveCue(1); });
    add(tr("PDF…"), tr("Export the cue list as a PDF for the stage manager"), 1, 2, [this] { exportCues(); });
    layout->addLayout(edit);
    auto *csv = new QHBoxLayout;
    auto *importCsv = new QPushButton(tr("Import CSV…"), page);
    importCsv->setToolTip(tr("Add the cues of a spreadsheet (CSV): number, title, script, note"));
    auto *exportCsv = new QPushButton(tr("Export CSV…"), page);
    exportCsv->setToolTip(tr("Save the cue list as a spreadsheet (CSV) file"));
    for (QPushButton *b : {importCsv, exportCsv}) {
        b->setFocusPolicy(Qt::NoFocus);
        csv->addWidget(b);
    }
    connect(importCsv, &QPushButton::clicked, this, [this] { importCuesCsv(); });
    connect(exportCsv, &QPushButton::clicked, this, [this] { exportCuesCsv(); });
    layout->addLayout(csv);
    refreshCues();
    return page;
}

void MainWindow::refreshCues()
{
    if (!m_cueList)
        return;
    const int row = m_cueList->currentRow();
    const int cursor = m_player.cueCursor();
    const int last = m_player.lastCue();
    const QVector<Cue> &cues = m_library.cues;
    {
        const QSignalBlocker blocker(m_cueList);
        m_cueList->clear();
        for (int i = 0; i < cues.size(); ++i) {
            QString text = cues[i].label();
            if (text.isEmpty())
                text = tr("(no title)");
            if (cues[i].follow != CueFollow::None)
                text += QStringLiteral("  ↪");
            auto *item = new QListWidgetItem((i == cursor ? QStringLiteral("▶ ") : QStringLiteral("    ")) + text,
                                             m_cueList);
            if (i == cursor) {
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
            }
            if (i == last)
                item->setForeground(QColor(0x7c, 0xf0, 0x9a));
        }
        m_cueList->setCurrentRow(std::clamp(row, 0, std::max(0, static_cast<int>(cues.size()) - 1)));
    }
    m_cueCurrent->setText(last >= 0 && last < cues.size() ? tr("Now: %1").arg(cues[last].label()) : tr("Nothing played yet"));
    if (cursor < cues.size()) {
        const Cue &next = cues[cursor];
        QString text = tr("Next: %1").arg(next.label());
        if (!next.script.isEmpty())
            text += QStringLiteral("\n") + tr("Script: %1").arg(next.script);
        if (!next.line.isEmpty())
            text += QStringLiteral("\n") + next.line;
        if (!next.note.isEmpty())
            text += QStringLiteral("\n") + next.note;
        if (m_player.isFollowPending())
            text += QStringLiteral("\n") + tr("It starts by itself.");
        m_cueNext->setText(text);
    } else {
        m_cueNext->setText(cues.isEmpty() ? tr("No cue yet: use Add.") : tr("End of the cue list"));
    }
    m_goButton->setEnabled(cursor < cues.size());
    m_undoGoButton->setEnabled(m_player.canUndoGo());
    if (m_goShortcut)
        m_goShortcut->setEnabled(cuesAvailable());
    if (m_undoShortcut)
        m_undoShortcut->setEnabled(cuesAvailable());
    updateCueScreen();
}

void MainWindow::resumeAtCue()
{
    const int row = m_cueList->currentRow();
    if (row < 0 || row >= m_library.cues.size()) {
        showMessage(tr("Select a cue first."));
        return;
    }
    // In a show this would silence the house.
    if (refuseIfLocked())
        return;
    const int started = m_player.resumeAt(row);
    showMessage(tr("Ready for %1. Sounds started: %2").arg(m_library.cues[row].label()).arg(started));
}

void MainWindow::showCueScreen(bool on)
{
    if (on == (m_cueScreen && m_cueScreen->isVisible()))
        return;
    if (!on) {
        m_cueScreen->hide();
        setWindowState(m_stateBefore);
        return;
    }
    if (!featureOn(feature::kCues))
        return;
    if (!m_cueScreen) {
        m_cueScreen = new CueScreen(this);
        connect(m_cueScreen, &CueScreen::goPressed, this, &MainWindow::cueGo);
        connect(m_cueScreen, &CueScreen::closed, this, [this] { showCueScreen(false); });
        connect(statusBar(), &QStatusBar::messageChanged, m_cueScreen, [this] { updateCueScreen(); });
    }
    m_stateBefore = windowState() & ~Qt::WindowFullScreen;
    setWindowState(windowState() | Qt::WindowFullScreen);
    m_cueScreen->setGeometry(rect());
    m_cueScreen->raise();
    m_cueScreen->show();
    m_cueScreen->setFocus(); // no text field keeps the keys
    updateCueScreen();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_cueScreen)
        m_cueScreen->setGeometry(rect());
}

void MainWindow::updateCueScreen()
{
    if (!m_cueScreen || !m_cueScreen->isVisible())
        return;
    const QVector<Cue> &cues = m_library.cues;
    const int cursor = m_player.cueCursor();
    const int last = m_player.lastCue();
    CueScreen::View view;
    view.now = last >= 0 && last < cues.size() ? tr("Now: %1").arg(cues[last].label()) : tr("Nothing played yet");
    const Player::DisplayInfo info = m_player.displayInfo();
    if (info.active) {
        view.sound = info.title;
        const int tenths = static_cast<int>(info.remaining * 10.0);
        view.countdown = info.looping ? QStringLiteral("⟳")
                                      : QStringLiteral("-%1:%2.%3").arg(tenths / 600).arg(tenths / 10 % 60, 2, 10, QLatin1Char('0')).arg(tenths % 10);
        view.warning = !info.looping && m_warningSeconds > 0 && info.remaining < m_warningSeconds;
    }
    view.clock = QLocale().toString(QTime::currentTime(), m_timeFormat);
    view.canGo = cursor < cues.size();
    if (view.canGo) {
        const Cue &next = cues[cursor];
        view.next = next.label().isEmpty() ? tr("(no title)") : next.label();
        view.line = next.line;
        view.note = next.note;
        view.script = next.script;
        if (m_player.isFollowPending())
            view.follow = tr("It starts by itself.");
        for (int i = cursor + 1; i < std::min(cursor + 4, static_cast<int>(cues.size())); ++i)
            view.after << cues[i].label() + (cues[i].follow != CueFollow::None ? QStringLiteral("  ↪") : QString());
    } else {
        view.next = cues.isEmpty() ? tr("No cue yet: use Add.") : tr("End of the cue list");
    }
    view.message = statusBar()->currentMessage();
    m_cueScreen->setView(view);
}

void MainWindow::cueGo()
{
    if (!featureOn(feature::kCues))
        return;
    m_player.go();
}

void MainWindow::cueUndo()
{
    if (featureOn(feature::kCues) && m_player.undoGo())
        showMessage(tr("GO taken back"), 3000);
}

void MainWindow::cueMove(int step)
{
    if (!featureOn(feature::kCues))
        return;
    m_player.setCueCursor(m_player.cueCursor() + step);
}

void MainWindow::addCue()
{
    if (refuseIfLocked())
        return;
    Cue cue;
    // The next number: the one of the previous cue, plus one when it is a plain number.
    const int at = m_cueList->currentRow() >= 0 ? m_cueList->currentRow() + 1 : static_cast<int>(m_library.cues.size());
    if (at > 0) {
        const QString previous = m_library.cues[at - 1].number;
        QString digits;
        for (int i = previous.size() - 1; i >= 0 && previous[i].isDigit(); --i)
            digits.prepend(previous[i]);
        if (!digits.isEmpty())
            cue.number = previous.left(previous.size() - digits.size()) + QString::number(digits.toInt() + 1);
    }
    CueDialog dialog(m_library, cue, outputChoices(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_library.cues.insert(at, dialog.result());
    if (at < m_player.cueCursor())
        m_player.setCueCursor(m_player.cueCursor() + 1);
    else
        refreshCues();
    m_cueList->setCurrentRow(at);
    paletteChanged();
}

void MainWindow::editCue()
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    if (row < 0 || row >= m_library.cues.size())
        return;
    CueDialog dialog(m_library, m_library.cues[row], outputChoices(), this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    m_library.cues[row] = dialog.result();
    refreshCues();
    paletteChanged();
}

void MainWindow::deleteCue()
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    if (row < 0 || row >= m_library.cues.size())
        return;
    if (QMessageBox::question(this, windowTitle(), tr("Delete the cue “%1”?").arg(m_library.cues[row].label()))
        != QMessageBox::Yes)
        return;
    m_library.cues.removeAt(row);
    m_library.pruneCues();
    m_player.setCueCursor(m_player.cueCursor() - (row < m_player.cueCursor() ? 1 : 0));
    refreshCues();
    scheduleSave();
}

void MainWindow::moveCue(int step)
{
    if (refuseIfLocked())
        return;
    const int row = m_cueList->currentRow();
    const int target = row + step;
    if (row < 0 || target < 0 || target >= m_library.cues.size())
        return;
    std::swap(m_library.cues[row], m_library.cues[target]);
    refreshCues();
    m_cueList->setCurrentRow(target);
    scheduleSave();
}

void MainWindow::exportCues()
{
    if (m_library.cues.isEmpty()) {
        showMessage(tr("There is no cue to export."));
        return;
    }
    const QString title = m_project.fileName.isEmpty() ? tr("Cue list") : QFileInfo(m_project.fileName).completeBaseName();
    QString file = QFileDialog::getSaveFileName(this, tr("Export the cue list"),
                                                QDir(m_settings.lastFolder()).filePath(title + QStringLiteral(".pdf")),
                                                tr("PDF") + QStringLiteral(" (*.pdf)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
        file += QStringLiteral(".pdf");
    if (exportCueListPdf(m_library, title, file))
        showMessage(tr("Cue list exported to %1").arg(QDir::toNativeSeparators(file)));
    else
        QMessageBox::warning(this, windowTitle(), tr("The cue list could not be exported."));
}

void MainWindow::exportCuesCsv()
{
    if (m_library.cues.isEmpty()) {
        showMessage(tr("There is no cue to export."));
        return;
    }
    const QString title = m_project.fileName.isEmpty() ? tr("Cue list") : QFileInfo(m_project.fileName).completeBaseName();
    QString file = QFileDialog::getSaveFileName(this, tr("Export the cue list"),
                                                QDir(m_settings.lastFolder()).filePath(title + QStringLiteral(".csv")),
                                                tr("Spreadsheet") + QStringLiteral(" (*.csv)"));
    if (file.isEmpty())
        return;
    if (!file.endsWith(QLatin1String(".csv"), Qt::CaseInsensitive))
        file += QStringLiteral(".csv");
    QFile out(file);
    if (!out.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, windowTitle(), tr("The cue list could not be exported."));
        return;
    }
    // UTF-8 with the mark that makes Excel read the accents correctly.
    out.write("\xEF\xBB\xBF" + cuesToCsv(m_library.cues).toUtf8());
    showMessage(tr("Cue list exported to %1").arg(QDir::toNativeSeparators(file)));
}

void MainWindow::importCuesCsv()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Import cues"), m_settings.lastFolder(),
                                                      tr("Spreadsheet") + QStringLiteral(" (*.csv *.txt);;")
                                                          + tr("All files") + QStringLiteral(" (*)"));
    if (file.isEmpty())
        return;
    QFile in(file);
    QVector<Cue> cues;
    if (!in.open(QIODevice::ReadOnly) || !cuesFromCsv(QString::fromUtf8(in.readAll()), cues)) {
        QMessageBox::warning(this, windowTitle(), tr("No cue could be read from this file."));
        return;
    }
    const CueMergeResult result = mergeCues(m_library.cues, cues);
    refreshCues();
    paletteChanged();
    showMessage(tr("%1 cue(s) added, %2 updated").arg(result.added).arg(result.updated));
}

bool MainWindow::cuesAvailable() const
{
    return featureOn(feature::kCues) && !m_library.cues.isEmpty();
}

} // namespace ojp
