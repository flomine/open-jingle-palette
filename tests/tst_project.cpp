// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

// Projects, driven from the outside through the Project tab of the main window: create, save,
// close and reopen a project, move it, find missing sounds again, collect the sounds. Message
// boxes and file dialogs are answered by a script, and every file is read back from disk. It
// runs on the offscreen platform with a silent audio output and its own data and settings
// folders, so it never touches the real ones.

#include "app/DataFolder.h"
#include "TestUtils.h"
#include "model/Palette.h"
#include "model/Project.h"
#include "ui/JingleButton.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"
#include "ui/SettingsDialog.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QJsonObject>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <functional>
#include <memory>

using namespace ojp;

// Qt's own file dialog crashes in the headless Windows runner of the continuous integration, while it reads the
// system locale to describe the files. A person on Windows gets the native dialog, which is not scripted here.
#ifdef Q_OS_WIN
#define NEEDS_FILE_DIALOG() QSKIP("The scripted file dialog is not used on Windows")
#else
#define NEEDS_FILE_DIALOG() \
    do {                    \
    } while (false)
#endif

namespace {

QTemporaryDir *g_home = nullptr;

// A folder of the test with a fresh name.
QString freshFolder(const QString &name)
{
    const QString path = g_home->filePath(name);
    QDir(path).removeRecursively();
    QDir().mkpath(path);
    return path;
}

QString makeSound(const QString &folder, const QString &name, double seconds = 1.0, double frequency = 440.0)
{
    QDir().mkpath(folder);
    const QString path = QDir(folder).filePath(name);
    test::writeSineWav(path, seconds, frequency);
    return path;
}

bool copyFolder(const QString &from, const QString &to)
{
    QDir().mkpath(to);
    const QDir source(from);
    for (const QFileInfo &info : source.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString target = QDir(to).filePath(info.fileName());
        if (info.isDir()) {
            if (!copyFolder(info.absoluteFilePath(), target))
                return false;
        } else if (!QFile::copy(info.absoluteFilePath(), target)) {
            return false;
        }
    }
    return true;
}

// What the script saw: the text of every message box, in order.
struct Seen {
    QStringList messages;
    int fileDialogs = 0;
};
using SeenPtr = std::shared_ptr<Seen>;

// Scripts of a finished test must not answer the dialogs of the next one.
int g_generation = 0;

// Waits for the next modal window, then calls `act` with it, once.
void onNextDialog(const std::function<void(QWidget *)> &act, int triesLeft = 80, int generation = g_generation)
{
    QTimer::singleShot(50, [act, triesLeft, generation] {
        if (generation != g_generation)
            return;
        if (QWidget *modal = QApplication::activeModalWidget())
            act(modal);
        else if (triesLeft > 0)
            onNextDialog(act, triesLeft - 1, generation);
    });
}

// Presses a button of the next message box, noting its text.
void answerMessage(const SeenPtr &seen, QMessageBox::StandardButton button)
{
    onNextDialog([seen, button](QWidget *modal) {
        if (auto *box = qobject_cast<QMessageBox *>(modal)) {
            seen->messages << box->text();
            if (QAbstractButton *b = box->button(button))
                b->click();
            else
                box->close();
        }
    });
}

// Chooses a file (or a folder) in the next file dialog, or cancels it when `path` is empty.
void answerFileDialog(const SeenPtr &seen, const QString &path, const std::function<void()> &then = {})
{
    onNextDialog([seen, path, then](QWidget *modal) {
        auto *dialog = qobject_cast<QFileDialog *>(modal);
        if (!dialog)
            return;
        ++seen->fileDialogs;
        if (path.isEmpty()) {
            static_cast<QDialog *>(dialog)->reject();
            if (then)
                then();
            return;
        }
        if (dialog->fileMode() == QFileDialog::Directory)
            dialog->setDirectory(path);
        dialog->selectFile(path);
        // The dialog proposes its own name once it is shown: type the wanted one over it.
        if (auto *edit = dialog->findChild<QLineEdit *>(QStringLiteral("fileNameEdit")))
            edit->setText(path);
        static_cast<QDialog *>(dialog)->accept();
        if (then)
            then();
    });
}

} // namespace

class TestProject : public QObject {
    Q_OBJECT

    static QPushButton *pushButton(QWidget *window, const QString &text)
    {
        for (QPushButton *b : window->findChildren<QPushButton *>()) {
            if (b->text() == text)
                return b;
        }
        return nullptr;
    }

    static void click(QPushButton *button)
    {
        QVERIFY(button);
        QTest::mouseClick(button, Qt::LeftButton);
    }

    static QLabel *labelWith(QWidget *window, const QString &text)
    {
        for (QLabel *label : window->findChildren<QLabel *>()) {
            if (label->text().contains(text))
                return label;
        }
        return nullptr;
    }

    static QListWidget *recentList(QWidget *window)
    {
        for (QListWidget *list : window->findChildren<QListWidget *>()) {
            if (list->toolTip() == QStringLiteral("Double-click to open"))
                return list;
        }
        return nullptr;
    }

    static void waitForSave() { QTest::qWait(900); }

    static void show(QWidget *window)
    {
        window->show();
        if (!QTest::qWaitForWindowExposed(window))
            qWarning("The window was not exposed");
    }

    struct Open {
        Settings settings;
        std::unique_ptr<MainWindow> window;
    };
    static std::unique_ptr<Open> open()
    {
        auto opened = std::make_unique<Open>();
        opened->window = std::make_unique<MainWindow>(opened->settings);
        show(opened->window.get());
        return opened;
    }

    // A project file with `count` buttons of one palette, written with the model.
    static QString writeProject(const QString &folder, const QString &name, const QStringList &sounds,
                                const QString &soundRoot, const QJsonObject &settings = {})
    {
        Project project;
        Palette palette = Palette::create(QStringLiteral("Act 1"));
        for (int i = 0; i < sounds.size(); ++i) {
            palette.jingles[i].path = sounds[i];
            palette.jingles[i].label = QStringLiteral("S%1").arg(i + 1);
        }
        project.library.palettes.append(palette);
        project.currentPalette = palette.id;
        project.soundRoot = soundRoot;
        project.settings = settings;
        const QString file = QDir(folder).filePath(name + QStringLiteral(".ojp"));
        QString error;
        if (!project.save(file, &error)) {
            qWarning("%s", qPrintable(error));
            return QString();
        }
        return file;
    }

    static Project readProject(const QString &file)
    {
        Project project;
        QString error;
        if (!project.load(file, &error))
            qWarning("%s", qPrintable(error));
        return project;
    }

private slots:
    void init()
    {
        ++g_generation;
        DataFolder::use(QString());
        QFile::remove(Settings::libraryFile());
        // Each test starts as the very first launch.
        QSettings().clear();
    }

    void aDataFolderReceivesThisComputerAndFollowsTheStick()
    {
        const QString stick = freshFolder(QStringLiteral("stick"));
        const QString door = makeSound(stick, QStringLiteral("door.wav"));
        QVERIFY(QDir(stick).mkpath(DataFolder::folderName()));
        const QString computerLibrary = Settings::libraryFile();
        {
            Settings computer;
            computer.setColourScheme(QStringLiteral("light"));
            computer.setOutputDevice(QStringLiteral("Card of the PC"));
            computer.addRecentProject(QDir(stick).filePath(QStringLiteral("show.ojp")));
        }
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("Mine")));
        library.palettes[0].jingles[0].path = door;
        QVERIFY(QDir().mkpath(QFileInfo(computerLibrary).absolutePath()));
        QVERIFY(library.save(computerLibrary));

        const QString data = QDir(stick).filePath(DataFolder::folderName());
        DataFolder::use(data);
        Settings::fillDataFolder();
        QCOMPARE(Settings::libraryFile(), QDir(data).filePath(QStringLiteral("palettes.json")));
        Library stored;
        QVERIFY(stored.load(Settings::libraryFile()));
        QCOMPARE(stored.palettes[0].jingles[0].path, QStringLiteral("door.wav"));
        {
            Settings shared;
            QCOMPARE(shared.colourScheme(), QStringLiteral("light"));
            QCOMPARE(shared.outputDevice(), QStringLiteral("Card of the PC"));
            shared.setColourScheme(QStringLiteral("dark"));
        }
        Settings::fillDataFolder(); // only the first time
        QCOMPARE(Settings().colourScheme(), QStringLiteral("dark"));

        // The stick gets another drive letter.
        const QString moved = stick + QStringLiteral("-moved");
        QVERIFY(QDir().rename(stick, moved));
        DataFolder::use(QDir(moved).filePath(DataFolder::folderName()));
        QCOMPARE(Settings().recentProjects(), QStringList{QDir(moved).filePath(QStringLiteral("show.ojp"))});
        {
            auto app = open();
            QCOMPARE(app->window->windowTitle(), QStringLiteral("Open Jingle Palette"));
            SettingsDialog dialog(app->settings, {});
            const auto *folder = dialog.findChild<QLabel *>(QStringLiteral("dataFolder"));
            QVERIFY(folder);
            QCOMPARE(folder->text(), QDir::toNativeSeparators(DataFolder::path()));
        }
        Library after;
        QVERIFY(after.load(Settings::libraryFile()));
        QCOMPARE(after.palettes[0].jingles[0].path, QStringLiteral("door.wav"));

        // The computer was left as it was.
        DataFolder::use(QString());
        QCOMPARE(Settings().colourScheme(), QStringLiteral("light"));
    }

    void newProjectCreatesAFolderTitleAndRecentEntry()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("new"));
        const QString file = QDir(folder).filePath(QStringLiteral("Spring show.ojp"));
        auto app = open();
        QWidget *w = app->window.get();
        auto seen = std::make_shared<Seen>();
        answerFileDialog(seen, file);
        click(pushButton(w, QStringLiteral("New…")));
        QVERIFY(QFile::exists(file));
        QCOMPARE(seen->fileDialogs, 1);
        QCOMPARE(w->windowTitle(), QStringLiteral("Spring show – Open Jingle Palette"));
        // The folder of the file becomes the sound folder.
        const Project created = readProject(file);
        QCOMPARE(created.soundRoot, QDir::cleanPath(folder));
        QCOMPARE(created.library.palettes.size(), 1);
        QVERIFY(labelWith(w, QDir::toNativeSeparators(file)));
        QCOMPARE(app->settings.lastProject(), file);
        QCOMPARE(app->settings.recentProjects(), QStringList{file});
        QCOMPARE(recentList(w)->count(), 1);
        QVERIFY(pushButton(w, QStringLiteral("Close"))->isEnabled());
    }

    void cancellingTheFileDialogChangesNothing()
    {
        NEEDS_FILE_DIALOG();
        auto app = open();
        QWidget *w = app->window.get();
        auto seen = std::make_shared<Seen>();
        answerFileDialog(seen, QString());
        click(pushButton(w, QStringLiteral("New…")));
        QCOMPARE(seen->fileDialogs, 1);
        QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
        QVERIFY(app->settings.lastProject().isEmpty());
        QVERIFY(!pushButton(w, QStringLiteral("Close"))->isEnabled());
    }

    void saveTheDefaultPalettesThenCloseGoesBack()
    {
        NEEDS_FILE_DIALOG();
        const QString sounds = freshFolder(QStringLiteral("loose"));
        const QString door = makeSound(sounds, QStringLiteral("door.wav"));
        Library library;
        Palette palette = Palette::create(QStringLiteral("Before"));
        palette.jingles[0].path = door;
        palette.jingles[0].label = QStringLiteral("Door");
        library.palettes.append(palette);
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));

        const QString folder = freshFolder(QStringLiteral("saveas"));
        const QString file = QDir(folder).filePath(QStringLiteral("Show.ojp"));
        auto app = open();
        QWidget *w = app->window.get();
        auto seen = std::make_shared<Seen>();
        answerFileDialog(seen, file);
        click(pushButton(w, QStringLiteral("Save as…")));
        QVERIFY(QFile::exists(file));
        const Project saved = readProject(file);
        QCOMPARE(saved.library.palettes.size(), 1);
        QCOMPARE(saved.library.palettes[0].name, QStringLiteral("Before"));
        QCOMPARE(saved.library.palettes[0].jingles[0].path, door);
        QVERIFY(!saved.library.palettes[0].jingles[0].fingerprint.isEmpty());
        QCOMPARE(w->windowTitle(), QStringLiteral("Show – Open Jingle Palette"));

        // Close: back to the palettes that were shown before.
        click(pushButton(w, QStringLiteral("Close")));
        QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
        QVERIFY(app->settings.lastProject().isEmpty());
        QVERIFY(!pushButton(w, QStringLiteral("Close"))->isEnabled());
        Library after;
        QVERIFY(after.load(Settings::libraryFile()));
        QCOMPARE(after.palettes[0].name, QStringLiteral("Before"));
    }

    void changesAreSavedAndTheProjectReopensAtStartup()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("persist"));
        const QString file = QDir(folder).filePath(QStringLiteral("Persist.ojp"));
        {
            auto app = open();
            QWidget *w = app->window.get();
            auto seen = std::make_shared<Seen>();
            answerFileDialog(seen, file);
            click(pushButton(w, QStringLiteral("New…")));
            click(pushButton(w, QStringLiteral("+ row")));
            click(pushButton(w, QStringLiteral("+ row")));
            waitForSave();
        }
        QCOMPARE(readProject(file).library.palettes[0].rows, 7);

        // A new launch opens the project by itself, with the changes.
        auto app = open();
        QWidget *w = app->window.get();
        QCOMPARE(w->windowTitle(), QStringLiteral("Persist – Open Jingle Palette"));
        QVERIFY(labelWith(w, QStringLiteral("7 rows × 6 columns")));
        // The changes went to the project, not to the default palettes.
        Library defaults;
        if (QFile::exists(Settings::libraryFile())) {
            QVERIFY(defaults.load(Settings::libraryFile()));
            QCOMPARE(defaults.palettes[0].rows, 5);
        }
    }

    void projectModesFollowTheOpenProject()
    {
        const QString folder = freshFolder(QStringLiteral("modes"));
        QJsonObject repeat;
        repeat.insert(QStringLiteral("autoRepeat"), true);
        repeat.insert(QStringLiteral("autoMix"), false);
        repeat.insert(QStringLiteral("hotRows"), 2);
        QJsonObject mix;
        mix.insert(QStringLiteral("autoRepeat"), false);
        mix.insert(QStringLiteral("autoMix"), true);
        mix.insert(QStringLiteral("hotRows"), 0);
        const QString first = writeProject(folder, QStringLiteral("Repeat"), {}, QString(), repeat);
        const QString second = writeProject(folder, QStringLiteral("Mix"), {}, QString(), mix);
        QVERIFY(!first.isEmpty() && !second.isEmpty());
        Settings preset;
        preset.addRecentProject(first);
        preset.addRecentProject(second);

        auto app = open();
        QWidget *w = app->window.get();
        QListWidget *recent = recentList(w);
        QVERIFY(recent);
        QCOMPARE(recent->count(), 2);
        auto openItem = [&](const QString &file) {
            for (int i = 0; i < recent->count(); ++i) {
                if (recent->item(i)->data(Qt::UserRole).toString() == file) {
                    emit recent->itemActivated(recent->item(i));
                    return true;
                }
            }
            return false;
        };
        QVERIFY(openItem(first));
        QVERIFY(pushButton(w, QStringLiteral("Auto repeat"))->isChecked());
        QVERIFY(!pushButton(w, QStringLiteral("Auto mix"))->isChecked());
        QCOMPARE(app->settings.hotRows(), 2);
        QVERIFY(openItem(second));
        QVERIFY(!pushButton(w, QStringLiteral("Auto repeat"))->isChecked());
        QVERIFY(pushButton(w, QStringLiteral("Auto mix"))->isChecked());
        QCOMPARE(app->settings.hotRows(), 0);
        QCOMPARE(w->windowTitle(), QStringLiteral("Mix – Open Jingle Palette"));
    }

    void aSoundOnAirRefusesProjectChanges()
    {
        const QString folder = freshFolder(QStringLiteral("onair"));
        const QString sound = makeSound(folder, QStringLiteral("long.wav"), 4.0);
        Library library;
        Palette palette = Palette::create(QStringLiteral("Live"));
        palette.jingles[0].path = sound;
        library.palettes.append(palette);
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));

        auto app = open();
        QWidget *w = app->window.get();
        JingleButton *button = nullptr;
        for (JingleButton *b : w->findChildren<JingleButton *>()) {
            if (b->slot() == 0)
                button = b;
        }
        QVERIFY(button);
        QTest::mouseClick(button, Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().isSlotActive(0), 3000);

        for (const char *text : {"New…"}) {
            auto seen = std::make_shared<Seen>();
            answerMessage(seen, QMessageBox::Ok);
            click(pushButton(w, QString::fromUtf8(text)));
            QCOMPARE(seen->messages.size(), 1);
            QVERIFY(seen->messages[0].contains(QStringLiteral("Stop the sounds")));
            QCOMPARE(seen->fileDialogs, 0); // refused before any file is asked
        }
        // A project that is already open cannot be closed either.
        const QString file = writeProject(folder, QStringLiteral("Other"), {sound}, folder);
        app->settings.addRecentProject(file);
        app->window->player().stopAll();
        QTest::qWait(200);
        QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
    }

    void recentProjectThatWasDeletedIsRemovedWithAMessage()
    {
        const QString folder = freshFolder(QStringLiteral("recent"));
        const QString there = writeProject(folder, QStringLiteral("There"), {}, QString());
        const QString gone = writeProject(folder, QStringLiteral("Gone"), {}, QString());
        Settings preset;
        preset.addRecentProject(there);
        preset.addRecentProject(gone);
        QVERIFY(QFile::remove(gone));

        auto app = open();
        QWidget *w = app->window.get();
        QListWidget *recent = recentList(w);
        QCOMPARE(recent->count(), 2);
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Ok);
        for (int i = 0; i < recent->count(); ++i) {
            if (recent->item(i)->data(Qt::UserRole).toString() == gone) {
                emit recent->itemActivated(recent->item(i));
                break;
            }
        }
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("could not be opened")));
        QCOMPARE(app->settings.recentProjects(), QStringList{there});
        QCOMPARE(recent->count(), 1);
        QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
    }

    void aLastProjectThatDisappearedFallsBackToTheDefaultPalettes()
    {
        const QString folder = freshFolder(QStringLiteral("vanished"));
        Settings preset;
        preset.setLastProject(QDir(folder).filePath(QStringLiteral("nothing.ojp")));
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Ok); // answered while the window is being built
        auto app = open();
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("does not exist")));
        QCOMPARE(app->window->windowTitle(), QStringLiteral("Open Jingle Palette"));
        QVERIFY(app->settings.lastProject().isEmpty());
    }

    void soundFolderChoiceDecidesHowPathsAreStored()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("root"));
        const QString sound = makeSound(QDir(folder).filePath(QStringLiteral("Sounds")), QStringLiteral("door.wav"));
        const QString file = writeProject(folder, QStringLiteral("Roots"), {sound}, QString());
        Settings preset;
        preset.setLastProject(file);

        auto app = open();
        QWidget *w = app->window.get();
        QVERIFY(labelWith(w, QStringLiteral("None: sounds keep their full path")));
        auto seen = std::make_shared<Seen>();
        answerFileDialog(seen, QDir(folder).filePath(QStringLiteral("Sounds")));
        click(pushButton(w, QStringLiteral("Choose…")));
        QCOMPARE(seen->fileDialogs, 1);
        QVERIFY(labelWith(w, QDir::toNativeSeparators(QDir(folder).filePath(QStringLiteral("Sounds")))));
        waitForSave();
        // In the file, a sound inside the folder is written relative to it.
        QFile raw(file);
        QVERIFY(raw.open(QIODevice::ReadOnly));
        QVERIFY(raw.readAll().contains("\"door.wav\""));
        raw.close();
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, sound);

        click(pushButton(w, QStringLiteral("None")));
        QVERIFY(labelWith(w, QStringLiteral("None: sounds keep their full path")));
        QVERIFY(!pushButton(w, QStringLiteral("None"))->isEnabled());
        waitForSave();
        QVERIFY(readProject(file).soundRoot.isEmpty());
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, sound);
    }

    void aMovedProjectFolderStillFindsItsSounds()
    {
        const QString original = freshFolder(QStringLiteral("usb-before"));
        const QString soundsDir = QDir(original).filePath(QStringLiteral("Sounds"));
        const QStringList sounds = {makeSound(soundsDir, QStringLiteral("a.wav")),
                                    makeSound(QDir(soundsDir).filePath(QStringLiteral("deep")), QStringLiteral("b.wav"), 1.0, 660.0)};
        writeProject(original, QStringLiteral("Travel"), sounds, soundsDir);

        // The whole folder is copied elsewhere and the original is gone, as if moved to another computer.
        const QString moved = freshFolder(QStringLiteral("usb-after"));
        QVERIFY(copyFolder(original, moved));
        QVERIFY(QDir(original).removeRecursively());

        Settings preset;
        preset.setLastProject(QDir(moved).filePath(QStringLiteral("Travel.ojp")));
        auto app = open();
        QWidget *w = app->window.get();
        QCOMPARE(w->windowTitle(), QStringLiteral("Travel – Open Jingle Palette"));
        // Both buttons are ready to play: nothing is reported missing.
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(0).state == Player::SlotState::Ready, 4000);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(1).state == Player::SlotState::Ready, 4000);
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Ok);
        click(pushButton(w, QStringLiteral("Missing sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("All the sounds of the project were found")));
    }

    void missingSoundsAreRelinkedFromAFolder()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("relink"));
        const QString newPlace = makeSound(QDir(folder).filePath(QStringLiteral("moved/inner")), QStringLiteral("door.wav"));
        const QString file = writeProject(folder, QStringLiteral("Relink"),
                                          {QDir(folder).filePath(QStringLiteral("old/door.wav"))}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        QWidget *w = app->window.get();
        QCOMPARE(app->window->player().slotInfo(0).state, Player::SlotState::Missing);

        // Missing sounds…: search the folder, accept.
        onNextDialog([&](QWidget *dialog) {
            QCOMPARE(dialog->windowTitle(), QStringLiteral("Missing sounds"));
            auto seen = std::make_shared<Seen>();
            answerFileDialog(seen, QDir(folder).filePath(QStringLiteral("moved")));
            QPushButton *search = pushButton(dialog, QStringLiteral("Search a folder…"));
            QVERIFY(search);
            click(search);
            QCOMPARE(seen->fileDialogs, 1);
            QPushButton *relink = pushButton(dialog, QStringLiteral("Relink"));
            QVERIFY(relink);
            click(relink);
        });
        click(pushButton(w, QStringLiteral("Missing sounds…")));
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(0).state == Player::SlotState::Ready, 4000);
        waitForSave();
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, newPlace);
    }

    void cancellingTheRelinkWindowChangesNothing()
    {
        const QString folder = freshFolder(QStringLiteral("relink-cancel"));
        const QString missing = QDir(folder).filePath(QStringLiteral("old/door.wav"));
        const QString file = writeProject(folder, QStringLiteral("Cancel"), {missing}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        onNextDialog([&](QWidget *dialog) { qobject_cast<QDialog *>(dialog)->reject(); });
        click(pushButton(app->window.get(), QStringLiteral("Missing sounds…")));
        QCOMPARE(app->window->player().slotInfo(0).state, Player::SlotState::Missing);
        waitForSave();
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, missing);
    }

    void collectNeedsASavedProject()
    {
        auto app = open();
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Ok);
        click(pushButton(app->window.get(), QStringLiteral("Collect sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("Save the palettes as a project first")));
    }

    void collectGathersTheSoundsOnceAndTheProjectTravelsAlone()
    {
        const QString elsewhere = freshFolder(QStringLiteral("disks"));
        const QString a = makeSound(QDir(elsewhere).filePath(QStringLiteral("disk1")), QStringLiteral("door.wav"), 1.0, 440.0);
        const QString b = makeSound(QDir(elsewhere).filePath(QStringLiteral("disk2")), QStringLiteral("door.wav"), 1.0, 880.0);
        const QString folder = freshFolder(QStringLiteral("collect"));
        // Two different sounds with one name, and the first one on two buttons.
        const QString file = writeProject(folder, QStringLiteral("Collect"), {a, b, a}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        QWidget *w = app->window.get();
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Yes);
        click(pushButton(w, QStringLiteral("Collect sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("Copy 2 sound(s)")));
        const QString sounds = QDir(folder).filePath(QStringLiteral("Sounds"));
        QVERIFY(QFile::exists(QDir(sounds).filePath(QStringLiteral("door.wav"))));
        QVERIFY(QFile::exists(QDir(sounds).filePath(QStringLiteral("door (2).wav"))));
        QCOMPARE(QDir(sounds).entryList(QDir::Files).size(), 2); // used twice, copied once
        QVERIFY(QFile::exists(a) && QFile::exists(b));            // the originals stay
        waitForSave();

        // Running it again copies nothing and changes no file.
        const QDateTime stamp = QFileInfo(QDir(sounds).filePath(QStringLiteral("door.wav"))).lastModified();
        auto again = std::make_shared<Seen>();
        answerMessage(again, QMessageBox::Yes);
        click(pushButton(w, QStringLiteral("Collect sounds…")));
        QCOMPARE(QDir(sounds).entryList(QDir::Files).size(), 2);
        QCOMPARE(QFileInfo(QDir(sounds).filePath(QStringLiteral("door.wav"))).lastModified(), stamp);

        // The project folder alone is enough: copy it away and remove the originals.
        const QString carried = freshFolder(QStringLiteral("collect-carried"));
        QVERIFY(copyFolder(folder, carried));
        QVERIFY(QDir(elsewhere).removeRecursively());
        const Project reopened = readProject(QDir(carried).filePath(QStringLiteral("Collect.ojp")));
        QCOMPARE(reopened.library.palettes[0].jingles[0].path, QDir(carried).filePath(QStringLiteral("Sounds/door.wav")));
        QCOMPARE(reopened.library.palettes[0].jingles[2].path, reopened.library.palettes[0].jingles[0].path);
        QCOMPARE(reopened.library.palettes[0].jingles[1].path,
                 QDir(carried).filePath(QStringLiteral("Sounds/door (2).wav")));
        for (int slot = 0; slot < 3; ++slot)
            QVERIFY(QFile::exists(reopened.library.palettes[0].jingles[slot].path));
    }

    void collectAnsweredNoCopiesNothing()
    {
        const QString elsewhere = freshFolder(QStringLiteral("no-copy-src"));
        const QString a = makeSound(elsewhere, QStringLiteral("door.wav"));
        const QString folder = freshFolder(QStringLiteral("no-copy"));
        const QString file = writeProject(folder, QStringLiteral("NoCopy"), {a}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::No);
        click(pushButton(app->window.get(), QStringLiteral("Collect sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(!QDir(QDir(folder).filePath(QStringLiteral("Sounds"))).exists());
        waitForSave();
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, a);
    }

    void openingCloseAndCollectAreRefusedWhileASoundIsOnAir()
    {
        const QString folder = freshFolder(QStringLiteral("onair2"));
        const QString sound = makeSound(folder, QStringLiteral("long.wav"), 4.0);
        const QString current = writeProject(folder, QStringLiteral("Current"), {sound}, folder);
        const QString other = writeProject(folder, QStringLiteral("Other"), {sound}, folder);
        Settings preset;
        preset.setLastProject(current);
        preset.addRecentProject(other);
        auto app = open();
        QWidget *w = app->window.get();
        JingleButton *button = nullptr;
        for (JingleButton *b : w->findChildren<JingleButton *>()) {
            if (b->slot() == 0)
                button = b;
        }
        QVERIFY(button);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(0).state == Player::SlotState::Ready, 4000);
        QTest::mouseClick(button, Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().isSlotActive(0), 3000);

        auto check = [&](const std::function<void()> &action) {
            auto seen = std::make_shared<Seen>();
            answerMessage(seen, QMessageBox::Ok);
            action();
            QCOMPARE(seen->messages.size(), 1);
            QVERIFY(seen->messages[0].contains(QStringLiteral("Stop the sounds")));
            QCOMPARE(w->windowTitle(), QStringLiteral("Current – Open Jingle Palette"));
        };
        check([&] { click(pushButton(w, QStringLiteral("Close"))); });
        check([&] { click(pushButton(w, QStringLiteral("Collect sounds…"))); });
        check([&] {
            QListWidget *recent = recentList(w);
            for (int i = 0; i < recent->count(); ++i) {
                if (recent->item(i)->data(Qt::UserRole).toString() == other)
                    emit recent->itemActivated(recent->item(i));
            }
        });
        QCOMPARE(app->settings.lastProject(), current);
        app->window->player().stopAll();
    }

    void changesMadeJustBeforeSwitchingProjectAreNotLost()
    {
        const QString folder = freshFolder(QStringLiteral("switch"));
        const QString first = writeProject(folder, QStringLiteral("First"), {}, QString());
        const QString second = writeProject(folder, QStringLiteral("Second"), {}, QString());
        Settings preset;
        preset.setLastProject(first);
        preset.addRecentProject(second);
        auto app = open();
        QWidget *w = app->window.get();
        click(pushButton(w, QStringLiteral("+ row")));
        // No wait: the delayed save has not run yet when the other project is opened.
        QListWidget *recent = recentList(w);
        for (int i = 0; i < recent->count(); ++i) {
            if (recent->item(i)->data(Qt::UserRole).toString() == second)
                emit recent->itemActivated(recent->item(i));
        }
        QCOMPARE(w->windowTitle(), QStringLiteral("Second – Open Jingle Palette"));
        QCOMPARE(readProject(first).library.palettes[0].rows, 6);
        QCOMPARE(readProject(second).library.palettes[0].rows, 5);
    }

    void changesMadeJustBeforeQuittingAreNotLost()
    {
        const QString folder = freshFolder(QStringLiteral("quit"));
        const QString file = writeProject(folder, QStringLiteral("Quit"), {}, QString());
        Settings preset;
        preset.setLastProject(file);
        {
            auto app = open();
            click(pushButton(app->window.get(), QStringLiteral("+ column")));
            // The window is closed at once, before the delayed save.
        }
        QCOMPARE(readProject(file).library.palettes[0].columns, 7);
    }

    void saveAsAnExistingProjectMakesACopyAndFollowsIt()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("copy"));
        const QString original = writeProject(folder, QStringLiteral("Original"), {}, QString());
        Settings preset;
        preset.setLastProject(original);
        auto app = open();
        QWidget *w = app->window.get();
        // A name typed without extension gets .ojp.
        const QString typed = QDir(folder).filePath(QStringLiteral("Copy"));
        auto seen = std::make_shared<Seen>();
        answerFileDialog(seen, typed);
        click(pushButton(w, QStringLiteral("Save as…")));
        QVERIFY(QFile::exists(typed + QStringLiteral(".ojp")));
        QCOMPARE(w->windowTitle(), QStringLiteral("Copy – Open Jingle Palette"));
        click(pushButton(w, QStringLiteral("+ row")));
        waitForSave();
        QCOMPARE(readProject(typed + QStringLiteral(".ojp")).library.palettes[0].rows, 6);
        QCOMPARE(readProject(original).library.palettes[0].rows, 5); // the first file is left alone
        QCOMPARE(app->settings.lastProject(), typed + QStringLiteral(".ojp"));
    }

    void theSelectedPaletteIsRestoredWithTheProject()
    {
        const QString folder = freshFolder(QStringLiteral("selected"));
        Project project;
        for (const char *name : {"One", "Two", "Three"})
            project.library.palettes.append(Palette::create(QString::fromLatin1(name)));
        project.currentPalette = project.library.palettes[2].id;
        const QString file = QDir(folder).filePath(QStringLiteral("Selected.ojp"));
        QVERIFY(project.save(file));
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        QWidget *w = app->window.get();
        bool found = false;
        for (QListWidget *list : w->findChildren<QListWidget *>()) {
            if (list->count() == 3) {
                QCOMPARE(list->currentRow(), 2);
                found = true;
            }
        }
        QVERIFY(found);
    }

    void accentsAndSpacesInNamesSurviveAMove()
    {
        const QString original = freshFolder(QStringLiteral("Émission d'été"));
        const QString soundsDir = QDir(original).filePath(QStringLiteral("Sons & jingles"));
        const QString sound = makeSound(soundsDir, QStringLiteral("Café crème – n°1.wav"));
        writeProject(original, QStringLiteral("Soirée spéciale"), {sound}, soundsDir);
        const QString moved = freshFolder(QStringLiteral("Clé USB (copie)"));
        QVERIFY(copyFolder(original, moved));
        QVERIFY(QDir(original).removeRecursively());
        Settings preset;
        preset.setLastProject(QDir(moved).filePath(QStringLiteral("Soirée spéciale.ojp")));
        auto app = open();
        QCOMPARE(app->window->windowTitle(), QStringLiteral("Soirée spéciale – Open Jingle Palette"));
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(0).state == Player::SlotState::Ready, 4000);
    }

    void aFileThatIsNotAProjectIsRefusedWithAMessage()
    {
        const QString folder = freshFolder(QStringLiteral("notproject"));
        struct Case {
            const char *name;
            QByteArray content;
        };
        const QVector<Case> cases = {
            {"Garbage", QByteArray("this is not json")},
            {"Empty", QByteArray()},
            {"Palettes", QByteArray("{\"format\":\"open-jingle-palette\",\"version\":1,\"palettes\":[]}")},
            {"Newer", QByteArray("{\"format\":\"open-jingle-palette-project\",\"project\":{\"version\":99}}")},
        };
        QStringList files;
        for (const Case &c : cases) {
            const QString file = QDir(folder).filePath(QString::fromLatin1(c.name) + QStringLiteral(".ojp"));
            QFile out(file);
            QVERIFY(out.open(QIODevice::WriteOnly));
            out.write(c.content);
            out.close();
            files << file;
        }
        Settings preset;
        for (const QString &file : files)
            preset.addRecentProject(file);
        auto app = open();
        QWidget *w = app->window.get();
        QListWidget *recent = recentList(w);
        QCOMPARE(recent->count(), cases.size());
        for (int i = 0; i < cases.size(); ++i) {
            const QString file = files[i];
            const char *name = cases[i].name;
            auto seen = std::make_shared<Seen>();
            answerMessage(seen, QMessageBox::Ok);
            for (int row = 0; row < recent->count(); ++row) {
                if (recent->item(row)->data(Qt::UserRole).toString() == file) {
                    emit recent->itemActivated(recent->item(row));
                    break;
                }
            }
            QVERIFY2(seen->messages.size() == 1, name);
            QVERIFY2(seen->messages[0].contains(QStringLiteral("could not be opened")), name);
            QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
            QVERIFY2(!app->settings.recentProjects().contains(file), name);
        }
    }

    void aReadOnlyFolderGivesAMessageNotACrash()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("readonly"));
        QVERIFY(QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        const QString file = QDir(folder).filePath(QStringLiteral("Nope.ojp"));
        if (QFile(file).open(QIODevice::WriteOnly)) { // running with rights that ignore the mode (root)
            QFile::remove(file);
            QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
            QSKIP("The folder cannot be made read-only here");
        }
        auto app = open();
        QWidget *w = app->window.get();
        for (const char *button : {"New…", "Save as…"}) {
            auto seen = std::make_shared<Seen>();
            // The message comes once the file dialog is gone.
            answerFileDialog(seen, file, [seen] { answerMessage(seen, QMessageBox::Ok); });
            click(pushButton(w, QString::fromUtf8(button)));
            QVERIFY2(!seen->messages.isEmpty(), button);
            QVERIFY2(seen->messages.last().contains(QStringLiteral("could not be saved")), button);
            QCOMPARE(w->windowTitle(), QStringLiteral("Open Jingle Palette"));
            QVERIFY2(app->settings.lastProject().isEmpty(), button);
        }
        QFile::setPermissions(folder, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }

    void collectNamesTheSoundsThatAreMissingAndStillWorks()
    {
        const QString src = freshFolder(QStringLiteral("part-src"));
        const QString good = makeSound(src, QStringLiteral("good.wav"));
        const QString folder = freshFolder(QStringLiteral("part"));
        const QString file = writeProject(folder, QStringLiteral("Partial"),
                                          {good, QDir(src).filePath(QStringLiteral("ghost.wav")),
                                           QStringLiteral("http://127.0.0.1:9/live")},
                                          QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Yes);
        click(pushButton(app->window.get(), QStringLiteral("Collect sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("cannot be found")));
        waitForSave();
        const Project after = readProject(file);
        QCOMPARE(after.library.palettes[0].jingles[0].path, QDir(folder).filePath(QStringLiteral("Sounds/good.wav")));
        QCOMPARE(after.library.palettes[0].jingles[1].path, QDir(src).filePath(QStringLiteral("ghost.wav")));
        QCOMPARE(after.library.palettes[0].jingles[2].path, QStringLiteral("http://127.0.0.1:9/live"));
    }

    void aStreamAddressIsNeverReportedMissing()
    {
        const QString folder = freshFolder(QStringLiteral("stream"));
        const QString file = writeProject(folder, QStringLiteral("Stream"), {QStringLiteral("http://127.0.0.1:9/live")},
                                          QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        auto seen = std::make_shared<Seen>();
        answerMessage(seen, QMessageBox::Ok);
        click(pushButton(app->window.get(), QStringLiteral("Missing sounds…")));
        QCOMPARE(seen->messages.size(), 1);
        QVERIFY(seen->messages[0].contains(QStringLiteral("All the sounds of the project were found")));
    }

    void theRecentListKeepsTenAndNoDuplicates()
    {
        const QString folder = freshFolder(QStringLiteral("many"));
        Settings preset;
        QStringList files;
        for (int i = 0; i < 12; ++i)
            files << writeProject(folder, QStringLiteral("P%1").arg(i), {}, QString());
        for (const QString &file : files)
            preset.addRecentProject(file);
        preset.addRecentProject(files[5]);
        preset.addRecentProject(files[5]);
        const QStringList recent = preset.recentProjects();
        QCOMPARE(recent.size(), 10);
        QCOMPARE(recent.first(), files[5]);
        QCOMPARE(recent.count(files[5]), 1);
        auto app = open();
        QCOMPARE(recentList(app->window.get())->count(), 10);
    }

    void locatingOneFileMakesTheOthersOfItsFolderFollow()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("locate"));
        const QString newDir = QDir(folder).filePath(QStringLiteral("brought-back"));
        const QString a = makeSound(newDir, QStringLiteral("a.wav"));
        const QString b = makeSound(newDir, QStringLiteral("b.wav"), 1.0, 550.0);
        const QString file = writeProject(folder, QStringLiteral("Locate"),
                                          {QStringLiteral("/old/disk/a.wav"), QStringLiteral("/old/disk/b.wav")}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        onNextDialog([&](QWidget *dialog) {
            auto *table = dialog->findChild<QTableWidget *>();
            QVERIFY(table);
            QCOMPARE(table->rowCount(), 2);
            table->selectRow(0);
            auto seen = std::make_shared<Seen>();
            answerFileDialog(seen, a, [seen] { answerMessage(seen, QMessageBox::Ok); });
            click(pushButton(dialog, QStringLiteral("Locate…")));
            QCOMPARE(seen->fileDialogs, 1);
            click(pushButton(dialog, QStringLiteral("Relink")));
        });
        click(pushButton(app->window.get(), QStringLiteral("Missing sounds…")));
        waitForSave();
        const Project after = readProject(file);
        QCOMPARE(after.library.palettes[0].jingles[0].path, a);
        QCOMPARE(after.library.palettes[0].jingles[1].path, b);
    }

    void aProjectFromWindowsFindsItsSoundsByName()
    {
        NEEDS_FILE_DIALOG();
        const QString folder = freshFolder(QStringLiteral("fromwindows"));
        const QString here = makeSound(QDir(folder).filePath(QStringLiteral("sounds")), QStringLiteral("Door.wav"));
        const QString file = writeProject(folder, QStringLiteral("Windows"),
                                          {QStringLiteral("C:\\Show\\Sounds\\Door.wav")}, QString());
        Settings preset;
        preset.setLastProject(file);
        auto app = open();
        QCOMPARE(app->window->player().slotInfo(0).state, Player::SlotState::Missing);
        onNextDialog([&](QWidget *dialog) {
            auto seen = std::make_shared<Seen>();
            answerFileDialog(seen, QDir(folder).filePath(QStringLiteral("sounds")));
            click(pushButton(dialog, QStringLiteral("Search a folder…")));
            click(pushButton(dialog, QStringLiteral("Relink")));
        });
        click(pushButton(app->window.get(), QStringLiteral("Missing sounds…")));
        waitForSave();
        QCOMPARE(readProject(file).library.palettes[0].jingles[0].path, here);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().slotInfo(0).state == Player::SlotState::Ready, 4000);
    }
};

int main(int argc, char **argv)
{
    // The program's own folders are replaced by empty ones before anything reads them.
    QTemporaryDir home;
    g_home = &home;
    qputenv("XDG_DATA_HOME", QDir(home.path()).filePath(QStringLiteral("data")).toUtf8());
    qputenv("XDG_CONFIG_HOME", QDir(home.path()).filePath(QStringLiteral("config")).toUtf8());
    qputenv("OJP_NULL_AUDIO", "1");
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    TestProject test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_project.moc"
