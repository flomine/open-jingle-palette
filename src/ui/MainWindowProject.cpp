// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MainWindow.h"

#include "app/DataFolder.h"
#include "app/Log.h"
#include "app/ShowCheck.h"
#include "DisplayPanel.h"
#include "model/Collect.h"
#include "RelinkDialog.h"
#include "Settings.h"
#include "VuMeter.h"

#ifdef OJP_HAVE_MIDI
#include "app/MidiInput.h"
#endif

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QLocale>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QSpinBox>
#include <QStorageInfo>
#include <QTabWidget>
#include <QTimeEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace ojp {

namespace {

// Asks for the file of a project, with the right extension.
QString askProjectFile(QWidget *parent, const QString &title, const QString &folder, const QString &name)
{
    QString file = QFileDialog::getSaveFileName(
        parent, title, QDir(folder).filePath(name + QLatin1Char('.') + Project::fileExtension()),
        QCoreApplication::translate("ojp::MainWindow", "Projects")
            + QStringLiteral(" (*.%1)").arg(Project::fileExtension()));
    if (!file.isEmpty() && QFileInfo(file).suffix().compare(Project::fileExtension(), Qt::CaseInsensitive) != 0)
        file += QLatin1Char('.') + Project::fileExtension();
    return file;
}

} // namespace

QWidget *MainWindow::buildProjectTab()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);

    m_projectName = new QLabel(page);
    QFont bold = m_projectName->font();
    bold.setBold(true);
    m_projectName->setFont(bold);
    m_projectName->setWordWrap(true);
    layout->addWidget(m_projectName);
    m_projectFile = new QLabel(page);
    m_projectFile->setWordWrap(true);
    m_projectFile->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_projectFile);

    auto *actions = new QGridLayout;
    auto add = [&](const QString &text, const QString &tip, int row, int column, void (MainWindow::*slot)()) {
        auto *button = new QPushButton(text, page);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QPushButton::clicked, this, slot);
        actions->addWidget(button, row, column);
        return button;
    };
    add(tr("New…"), tr("Create an empty project"), 0, 0, &MainWindow::newProject);
    add(tr("Open…"), tr("Open a project file"), 0, 1, &MainWindow::openProjectDialog);
    add(tr("Save as…"),
        tr("Save the palettes shown as a project file; later changes are saved in that file"), 1, 0,
        &MainWindow::saveProjectAs);
    m_closeProject = add(tr("Close"), tr("Go back to the default palettes"), 1, 1, &MainWindow::closeProject);
    layout->addLayout(actions);

    auto *root = new QGroupBox(tr("Sound folder"), page);
    auto *rootLayout = new QVBoxLayout(root);
    m_soundRootLabel = new QLabel(root);
    m_soundRootLabel->setWordWrap(true);
    m_soundRootLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_soundRootLabel->setToolTip(tr("Sounds inside this folder are saved with a path relative to it, "
                                    "so the project can move with its sounds."));
    rootLayout->addWidget(m_soundRootLabel);
    auto *rootButtons = new QHBoxLayout;
    auto *choose = new QPushButton(tr("Choose…"), root);
    choose->setFocusPolicy(Qt::NoFocus);
    connect(choose, &QPushButton::clicked, this, [this] { chooseSoundRoot(false); });
    m_noSoundRoot = new QPushButton(tr("None"), root);
    m_noSoundRoot->setFocusPolicy(Qt::NoFocus);
    connect(m_noSoundRoot, &QPushButton::clicked, this, [this] { chooseSoundRoot(true); });
    rootButtons->addWidget(choose);
    rootButtons->addWidget(m_noSoundRoot);
    rootLayout->addLayout(rootButtons);
    layout->addWidget(root);

    auto *missing = new QPushButton(tr("Missing sounds…"), page);
    missing->setToolTip(tr("List the sounds that cannot be found and find them again"));
    missing->setFocusPolicy(Qt::NoFocus);
    connect(missing, &QPushButton::clicked, this, &MainWindow::relinkMissing);
    layout->addWidget(missing);
    auto *collect = new QPushButton(tr("Collect sounds…"), page);
    collect->setToolTip(tr("Copy every sound of the project into a Sounds folder next to the project file"));
    collect->setFocusPolicy(Qt::NoFocus);
    connect(collect, &QPushButton::clicked, this, &MainWindow::collectSounds);
    layout->addWidget(collect);
    auto *check = new QPushButton(tr("Pre-show check…"), page);
    check->setToolTip(tr("Check that every sound exists and plays, and that the audio output answers"));
    check->setFocusPolicy(Qt::NoFocus);
    connect(check, &QPushButton::clicked, this, &MainWindow::preShowCheck);
    layout->addWidget(check);

    layout->addWidget(new QLabel(tr("Recent projects"), page));
    m_recentProjects = new QListWidget(page);
    m_recentProjects->setFocusPolicy(Qt::NoFocus);
    m_recentProjects->setToolTip(tr("Double-click to open"));
    connect(m_recentProjects, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        openProject(item->data(Qt::UserRole).toString());
    });
    layout->addWidget(m_recentProjects, 1);
    return page;
}

void MainWindow::loadLibrary()
{
    // Start with the project that was open last time, if it can still be read.
    const QString last = m_settings.lastProject();
    bool opened = false;
    if (!last.isEmpty()) {
        QString error;
        Project project;
        if (QFileInfo::exists(last) && project.load(last, &error)) {
            m_project = project;
            opened = true;
        } else {
            QMessageBox::warning(this, windowTitle(),
                                 tr("The project %1 could not be opened (%2). The default palettes are shown.")
                                     .arg(QDir::toNativeSeparators(last),
                                          QFileInfo::exists(last) ? error : tr("the file does not exist")));
            m_settings.setLastProject(QString());
        }
    }
    if (!opened)
        loadDefaultWorkspace();
    showProject();
}

void MainWindow::loadDefaultWorkspace()
{
    m_project = Project();
    QString error;
    const QString file = Settings::libraryFile();
    const bool exists = QFileInfo::exists(file);
    if (exists && m_library.load(file, &error)) {
        m_library = DataFolder::resolved(m_library);
    } else if (exists) {
        // Never overwrite a file we could not read: keep a copy aside.
        QFile::copy(file, file + QStringLiteral(".unreadable"));
        log::warning(QStringLiteral("The palettes could not be read: %1 (%2)").arg(error, file));
        QMessageBox::warning(this, windowTitle(),
                             tr("The palettes could not be read (%1). A copy of the file was kept as %2.")
                                 .arg(error, file + QStringLiteral(".unreadable")));
    }
    m_project.currentPalette = m_settings.currentPalette();
}

void MainWindow::showProject()
{
    m_history.reset(m_library.toJson()); // what was loaded is the starting point of undo
    if (m_library.palettes.isEmpty())
        m_library.palettes.append(Palette::create(tr("My palette")));

    applyProjectSettings(m_project.settings);
    refreshPaletteList();
    int index = m_library.indexOfId(m_project.currentPalette);
    if (index < 0)
        index = 0;
    m_paletteList->setCurrentRow(index);
    selectPalette(index);
    updateProjectWidgets();
    m_player.setCueCursor(0);
    refreshCues();
}

bool MainWindow::refuseIfAnyOnAir()
{
    bool onAir = false;
    for (int slot = 0; slot < currentPalette().size(); ++slot)
        onAir = onAir || m_player.isSlotActive(slot);
    for (int i = 0; i < Player::kHotSlots; ++i)
        onAir = onAir || m_player.isSlotActive(Player::kFirstHotSlot + i);
    if (onAir)
        QMessageBox::information(this, windowTitle(), tr("Stop the sounds that are on air first."));
    return onAir;
}

QJsonObject MainWindow::projectSettings() const
{
    QJsonObject settings;
    settings.insert(QStringLiteral("autoMix"), m_autoMix->isChecked());
    settings.insert(QStringLiteral("autoRepeat"), m_autoRepeat->isChecked());
    settings.insert(QStringLiteral("touchPlay"), m_touch->isChecked());
    settings.insert(QStringLiteral("hotRows"), m_settings.hotRows());
    return settings;
}

void MainWindow::applyProjectSettings(const QJsonObject &settings)
{
    // A setting missing from the project leaves the current one alone.
    if (settings.contains(QStringLiteral("autoRepeat")))
        m_autoRepeat->setChecked(settings.value(QStringLiteral("autoRepeat")).toBool());
    if (settings.contains(QStringLiteral("touchPlay")))
        m_touch->setChecked(settings.value(QStringLiteral("touchPlay")).toBool() && !m_autoRepeat->isChecked());
    if (settings.contains(QStringLiteral("autoMix")))
        m_autoMix->setChecked(settings.value(QStringLiteral("autoMix")).toBool());
    if (settings.contains(QStringLiteral("hotRows"))) {
        m_settings.setHotRows(std::clamp(settings.value(QStringLiteral("hotRows")).toInt(), 0, 2));
        applyHotRows();
    }
}

void MainWindow::updateProjectWidgets()
{
    const bool isProject = !m_project.fileName.isEmpty();
    setWindowTitle(isProject ? tr("%1 – Open Jingle Palette").arg(QFileInfo(m_project.fileName).completeBaseName())
                             : tr("Open Jingle Palette"));
    m_projectName->setText(isProject ? QFileInfo(m_project.fileName).completeBaseName()
                                     : tr("Default palettes (no project)"));
    m_projectFile->setText(isProject ? QDir::toNativeSeparators(m_project.fileName)
                                     : tr("Use “Save as…” to keep these palettes in a project file."));
    m_closeProject->setEnabled(isProject);
    m_soundRootLabel->setText(m_project.soundRoot.isEmpty() ? tr("None: sounds keep their full path")
                                                            : QDir::toNativeSeparators(m_project.soundRoot));
    m_noSoundRoot->setEnabled(!m_project.soundRoot.isEmpty());

    m_recentProjects->clear();
    for (const QString &file : m_settings.recentProjects()) {
        auto *item = new QListWidgetItem(QFileInfo(file).completeBaseName(), m_recentProjects);
        item->setData(Qt::UserRole, file);
        item->setToolTip(QDir::toNativeSeparators(file));
        if (file == m_project.fileName)
            item->setSelected(true);
    }
}

bool MainWindow::openProject(const QString &file)
{
    if (file.isEmpty() || refuseIfAnyOnAir())
        return false;
    Project project;
    QString error;
    if (!project.load(file, &error)) {
        log::warning(QStringLiteral("The project %1 could not be opened: %2").arg(file, error));
        QMessageBox::warning(this, windowTitle(),
                             tr("The project %1 could not be opened: %2").arg(QDir::toNativeSeparators(file), error));
        m_settings.removeRecentProject(file);
        updateProjectWidgets();
        return false;
    }
    saveLibrary(); // what is shown now goes back to its own file
    m_project = project;
    log::info(QStringLiteral("Project opened: %1 (%2 palettes)").arg(file).arg(m_project.library.palettes.size()));
    m_settings.setLastProject(m_project.fileName);
    m_settings.addRecentProject(m_project.fileName);
    m_settings.setLastFolder(QFileInfo(file).absolutePath());
    Session::update(m_project.fileName);
    EventLog::log(QStringLiteral("Project opened: %1").arg(m_project.fileName));
    showProject();
    const int missing = static_cast<int>(findMissingSounds(m_project).size());
    if (missing > 0)
        showMessage(tr("%n sound(s) of this project cannot be found. See “Missing sounds…” in the Project tab.", nullptr,
                       missing),
                    15000);
    return true;
}

void MainWindow::openProjectDialog()
{
    if (refuseIfLocked())
        return;
    const QString file = QFileDialog::getOpenFileName(
        this, tr("Open a project"), m_settings.lastFolder(),
        tr("Projects") + QStringLiteral(" (*.%1);;").arg(Project::fileExtension()) + tr("All files")
            + QStringLiteral(" (*)"));
    openProject(file);
}

void MainWindow::newProject()
{
    if (refuseIfLocked())
        return;
    if (refuseIfAnyOnAir())
        return;
    const QString file = askProjectFile(this, tr("New project"), m_settings.lastFolder(), tr("My show"));
    if (file.isEmpty())
        return;
    Project project;
    project.library.palettes.append(Palette::create(tr("My palette")));
    project.currentPalette = project.library.palettes[0].id;
    project.soundRoot = QFileInfo(file).absolutePath();
    QString error;
    if (!project.save(file, &error)) {
        log::warning(QStringLiteral("The project could not be saved: %1 (%2)").arg(error, file));
        QMessageBox::warning(this, windowTitle(), tr("The project could not be saved: %1").arg(error));
        return;
    }
    openProject(file);
}

void MainWindow::saveProjectAs()
{
    if (refuseIfLocked())
        return;
    const QString current = m_project.fileName.isEmpty() ? tr("My show")
                                                         : QFileInfo(m_project.fileName).completeBaseName();
    const QString file = askProjectFile(this, tr("Save the project as"), m_settings.lastFolder(), current);
    if (file.isEmpty())
        return;
    // The sounds inside the project folder move with it, unless a sound folder was chosen.
    if (m_project.soundRoot.isEmpty())
        m_project.soundRoot = QFileInfo(file).absolutePath();
    m_project.settings = projectSettings();
    QString error;
    if (!m_project.save(file, &error)) {
        QMessageBox::warning(this, windowTitle(), tr("The project could not be saved: %1").arg(error));
        return;
    }
    m_settings.setLastProject(m_project.fileName);
    m_settings.addRecentProject(m_project.fileName);
    m_settings.setLastFolder(QFileInfo(file).absolutePath());
    updateProjectWidgets();
    log::info(QStringLiteral("Project saved as %1").arg(file));
    showMessage(tr("Project saved as %1").arg(QDir::toNativeSeparators(file)));
}

void MainWindow::closeProject()
{
    if (refuseIfLocked())
        return;
    if (m_project.fileName.isEmpty() || refuseIfAnyOnAir())
        return;
    saveLibrary();
    log::info(QStringLiteral("Project closed: %1").arg(m_project.fileName));
    m_settings.setLastProject(QString());
    loadDefaultWorkspace();
    showProject();
}

void MainWindow::relinkMissing()
{
    if (refuseIfLocked())
        return;
    const QVector<MissingSound> missing = findMissingSounds(m_project);
    if (missing.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("All the sounds of the project were found."));
        return;
    }
    // Start where the project is, or where its sounds are expected.
    const QString start = !m_project.soundRoot.isEmpty() ? m_project.soundRoot
                          : !m_project.fileName.isEmpty() ? QFileInfo(m_project.fileName).absolutePath()
                                                          : m_settings.lastFolder();
    RelinkDialog dialog(missing, start, this);
    if (dialog.exec() != QDialog::Accepted || dialog.changes().isEmpty())
        return;
    const int count = applyRelinks(m_project, dialog.changes());
    paletteChanged();
    showMessage(tr("%n button(s) relinked.", nullptr, count));
}

void MainWindow::collectSounds()
{
    if (refuseIfLocked())
        return;
    if (m_project.fileName.isEmpty()) {
        QMessageBox::information(this, windowTitle(),
                                 tr("Save the palettes as a project first (“Save as…”): the sounds are gathered "
                                    "next to the project file."));
        return;
    }
    if (refuseIfAnyOnAir())
        return;
    const QString projectFolder = QFileInfo(m_project.fileName).absolutePath();
    const CollectPlan plan = planCollect(m_project, projectFolder + QStringLiteral("/Sounds"));
    if (plan.items.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("This project has no sound file to collect."));
        return;
    }
    const QStorageInfo storage(projectFolder);
    if (storage.isValid() && storage.bytesAvailable() >= 0 && storage.bytesAvailable() < plan.bytesToCopy) {
        QMessageBox::warning(this, windowTitle(),
                             tr("There is not enough free space for the %1 to copy (%2 available).")
                                 .arg(QLocale().formattedDataSize(plan.bytesToCopy),
                                      QLocale().formattedDataSize(storage.bytesAvailable())));
        return;
    }
    QString question = tr("Copy %n sound(s) (%1) into %2? The sounds already there are not copied again, and the "
                          "original files are left in place.", nullptr, plan.copyCount())
                           .arg(QLocale().formattedDataSize(plan.bytesToCopy), QDir::toNativeSeparators(plan.folder));
    if (!plan.missing.isEmpty())
        question += QLatin1Char('\n') + tr("%n sound(s) cannot be found and will stay as they are.", nullptr,
                                          static_cast<int>(plan.missing.size()));
    if (QMessageBox::question(this, windowTitle(), question) != QMessageBox::Yes)
        return;

    QProgressDialog progress(tr("Copying the sounds…"), tr("Cancel"), 0, plan.copyCount(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    const CollectResult result = runCollect(plan, [&progress](int done, int) {
        progress.setValue(done);
        QCoreApplication::processEvents();
        return !progress.wasCanceled();
    });
    progress.close();
    if (result.cancelled) {
        showMessage(tr("Collecting stopped: %n file(s) copied, the project was not changed.", nullptr, result.copied));
        return;
    }
    if (!result.errors.isEmpty()) {
        QMessageBox::warning(this, windowTitle(),
                             tr("These files could not be copied, so the project was not changed:") + QLatin1Char('\n')
                                 + result.errors.join(QLatin1Char('\n')));
        return;
    }
    const int count = applyCollect(m_project, plan);
    paletteChanged();
    updateProjectWidgets();
    showMessage(tr("%n button(s) now use the sounds of the project folder.", nullptr, count));
}

void MainWindow::chooseSoundRoot(bool none)
{
    if (refuseIfLocked())
        return;
    QString folder;
    if (!none) {
        folder = QFileDialog::getExistingDirectory(
            this, tr("Sound folder of the project"),
            m_project.soundRoot.isEmpty() ? m_settings.lastFolder() : m_project.soundRoot);
        if (folder.isEmpty())
            return;
        folder = QDir::cleanPath(folder);
    }
    m_project.soundRoot = folder;
    updateProjectWidgets();
    scheduleSave();
}

} // namespace ojp
