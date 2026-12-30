// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

// The main window driven from the outside, as a person would: buttons clicked, menus used,
// dialogs answered, files read back. It runs on the offscreen platform with a silent audio
// output and its own data and settings folders, so it never touches the real ones.

#include "TestUtils.h"
#include "model/Palette.h"
#include "ui/AboutDialog.h"
#include "ui/JingleButton.h"
#include "ui/Features.h"
#include "ui/FeaturesDialog.h"
#include "ui/CueScreen.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"
#include "ui/Theme.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTabWidget>
#include <QScopeGuard>
#include <QTest>
#include <QTimer>
#include <QTranslator>

#include <algorithm>
#include <functional>
#include <memory>

using namespace ojp;

namespace {

QTemporaryDir *g_home = nullptr;

QString soundPath(const QString &name = QStringLiteral("long.wav"))
{
    const QString path = g_home->filePath(name);
    if (!QFile::exists(path))
        test::writeSineWav(path, 4.0);
    return path;
}

// Answers the next message box that opens (Yes / No / Ok...), whatever its text, and
// remembers that text so that a test can check it.
struct Answer {
    QString text;
    bool seen = false;
};

using AnswerPtr = std::shared_ptr<Answer>;

AnswerPtr newAnswer()
{
    return std::make_shared<Answer>();
}

void answerDialog(const AnswerPtr &answer, QMessageBox::StandardButton button, int triesLeft = 60)
{
    QTimer::singleShot(50, [answer, button, triesLeft] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            answer->text = box->text();
            answer->seen = true;
            if (QAbstractButton *b = box->button(button))
                b->click();
            else
                box->close();
        } else if (triesLeft > 0) {
            answerDialog(answer, button, triesLeft - 1);
        }
    });
}

// Chooses an entry of the context menu that is about to open: a path of titles, for example
// {"Row 1", "Insert a row above"}. Titles match from their start (shortcuts follow a tab).
void chooseInMenu(const QStringList &path, int triesLeft = 60)
{
    QTimer::singleShot(50, [path, triesLeft] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (!menu) {
            if (triesLeft > 0)
                chooseInMenu(path, triesLeft - 1);
            return;
        }
        QMenu *current = menu;
        QAction *chosen = nullptr;
        for (const QString &title : path) {
            chosen = nullptr;
            for (QAction *action : current->actions()) {
                if (action->text().startsWith(title)) {
                    chosen = action;
                    break;
                }
            }
            if (!chosen)
                break;
            if (chosen->menu())
                current = chosen->menu();
        }
        const bool usable = chosen && chosen->isEnabled();
        if (usable && !chosen->menu())
            chosen->trigger();
        menu->close();
    });
}

} // namespace

class TestWindow : public QObject {
    Q_OBJECT

    // A test library: one palette, as many buttons as the grid has, the listed slots filled.
    static void writeLibrary(int rows, int columns, const QVector<int> &filled)
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Test"));
        palette.setGrid(rows, columns);
        for (int slot : filled) {
            palette.jingles[slot].path = soundPath();
            palette.jingles[slot].label = QStringLiteral("S%1").arg(slot + 1);
        }
        library.palettes.append(palette);
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));
    }

    static Library readLibrary()
    {
        Library library;
        QString error;
        if (!library.load(Settings::libraryFile(), &error))
            qWarning("%s", qPrintable(error));
        return library;
    }

    // Settings and palettes are written 0.4 s after a change.
    static void waitForSave() { QTest::qWait(900); }

    static QPushButton *pushButton(QWidget *window, const QString &text)
    {
        for (QPushButton *b : window->findChildren<QPushButton *>()) {
            if (b->text() == text)
                return b;
        }
        return nullptr;
    }

    static QString gridText(QWidget *window)
    {
        for (QLabel *label : window->findChildren<QLabel *>()) {
            if (label->text().contains(QStringLiteral(" rows × ")))
                return label->text();
        }
        return QString();
    }

    static JingleButton *gridButton(QWidget *window, int slot)
    {
        // Buttons removed from the grid are deleted at the next turn of the event loop.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        for (JingleButton *b : window->findChildren<JingleButton *>()) {
            if (b->slot() == slot)
                return b;
        }
        return nullptr;
    }

    static void click(QPushButton *button)
    {
        QVERIFY(button);
        QTest::mouseClick(button, Qt::LeftButton);
    }

    static void show(QWidget *window)
    {
        window->show();
        if (!QTest::qWaitForWindowExposed(window))
            qWarning("The window was not exposed");
        window->activateWindow();
        (void)QTest::qWaitForWindowActive(window);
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

    // A library of one palette with a sound on the first two buttons and two cues:
    // the first plays button 1, the second plays button 2.
    static void writeLibraryWithCues()
    {
        Library library;
        Palette palette = Palette::create(QStringLiteral("Test"));
        palette.setGrid(2, 3);
        for (int slot : {0, 1}) {
            palette.jingles[slot].path = soundPath();
            palette.jingles[slot].label = QStringLiteral("S%1").arg(slot + 1);
        }
        library.palettes.append(palette);
        const QString id = library.palettes[0].id;
        Cue first;
        first.number = QStringLiteral("Q1");
        first.steps = {CueStep{library.ensureUid(id, 0)}};
        Cue second;
        second.number = QStringLiteral("Q2");
        second.steps = {CueStep{library.ensureUid(id, 1)}};
        library.cues = {first, second};
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));
    }

private slots:
    void init()
    {
        QFile::remove(Settings::libraryFile());
    }

    void startsOnTheDefaultGridAndOpensOldFiles()
    {
        {
            auto app = open();
            QCOMPARE(gridText(app->window.get()), QStringLiteral("5 rows × 6 columns"));
        }
        // A file of the first version has no grid: 5 rows of 6, sounds where they were.
        QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath());
        QFile file(Settings::libraryFile());
        QVERIFY(file.open(QIODevice::WriteOnly));
        const QByteArray head = "{\"format\":\"open-jingle-palette\",\"version\":1,\"palettes\":[{\"id\":\"a\","
                                "\"name\":\"Old\",\"jingles\":[{\"slot\":29,\"path\":\"";
        file.write(head + soundPath().toUtf8() + "\"}]}]}");
        file.close();
        auto app = open();
        QCOMPARE(gridText(app->window.get()), QStringLiteral("5 rows × 6 columns"));
        QVERIFY(gridButton(app->window.get(), 29));
        QVERIFY(!gridButton(app->window.get(), 30));
        waitForSave();
    }

    void gridButtonsFollowTheLimitsAndTheSizeIsKept()
    {
        writeLibrary(5, 6, {});
        {
            auto app = open();
            QWidget *w = app->window.get();
            QPushButton *addRow = pushButton(w, QStringLiteral("+ row"));
            QPushButton *removeRow = pushButton(w, QStringLiteral("− row"));
            QPushButton *addColumn = pushButton(w, QStringLiteral("+ column"));
            QPushButton *removeColumn = pushButton(w, QStringLiteral("− column"));
            QVERIFY(addRow && removeRow && addColumn && removeColumn);
            for (int i = 0; i < 7; ++i)
                click(addRow);
            QCOMPARE(gridText(w), QStringLiteral("12 rows × 6 columns"));
            QVERIFY(!addRow->isEnabled());
            QVERIFY(removeRow->isEnabled());
            QVERIFY(gridButton(w, 71));
            QVERIFY(!gridButton(w, 72));
            for (int i = 0; i < 11; ++i)
                click(removeRow);
            QCOMPARE(gridText(w), QStringLiteral("1 rows × 6 columns"));
            QVERIFY(!removeRow->isEnabled());
            for (int i = 0; i < 4; ++i)
                click(addColumn);
            QCOMPARE(gridText(w), QStringLiteral("1 rows × 10 columns"));
            QVERIFY(!addColumn->isEnabled());
            for (int i = 0; i < 7; ++i)
                click(removeColumn);
            QCOMPARE(gridText(w), QStringLiteral("1 rows × 3 columns"));
            QVERIFY(!removeColumn->isEnabled());
            click(addRow);
            click(addRow);
            click(addColumn);
            QCOMPARE(gridText(w), QStringLiteral("3 rows × 4 columns"));
            // The 12 buttons of a 3 × 4 grid, no phantom button.
            QVERIFY(gridButton(w, 11));
            QVERIFY(!gridButton(w, 12));
            waitForSave();
        }
        // After a restart, the size is the one that was left.
        auto app = open();
        QCOMPARE(gridText(app->window.get()), QStringLiteral("3 rows × 4 columns"));
        QCOMPARE(readLibrary().palettes[0].size(), 12);
    }

    void insertingARowFromTheMenuMovesTheFollowingSounds()
    {
        writeLibrary(3, 4, {4, 11}); // the first button of row 2, the last of row 3
        auto app = open();
        QWidget *w = app->window.get();
        chooseInMenu({QStringLiteral("Row 2"), QStringLiteral("Insert a row above")});
        emit gridButton(w, 5)->contextMenuRequested(5, gridButton(w, 5)->mapToGlobal(QPoint(10, 10)));
        QCOMPARE(gridText(w), QStringLiteral("4 rows × 4 columns"));
        waitForSave();
        const Palette palette = readLibrary().palettes[0];
        QVERIFY(palette.jingles[4].isEmpty()); // an empty row now sits above
        QCOMPARE(palette.jingles[8].label, QStringLiteral("S5"));
        QCOMPARE(palette.jingles[15].label, QStringLiteral("S12"));
    }

    void deletingARowWithSoundsAsksAndMovesThem()
    {
        writeLibrary(3, 4, {9}); // in the last row
        auto app = open();
        QWidget *w = app->window.get();
        QPushButton *removeRow = pushButton(w, QStringLiteral("− row"));

        // No: nothing changes.
        auto no = newAnswer();
        answerDialog(no, QMessageBox::No);
        click(removeRow);
        QVERIFY(no->seen);
        QVERIFY(no->text.contains(QStringLiteral("Row 3")));
        QVERIFY(no->text.contains(QStringLiteral("1 sound")));
        QCOMPARE(gridText(w), QStringLiteral("3 rows × 4 columns"));

        // Yes: the sound goes to a free button and the row disappears.
        auto yes = newAnswer();
        answerDialog(yes, QMessageBox::Yes);
        click(removeRow);
        QVERIFY(yes->seen);
        QCOMPARE(gridText(w), QStringLiteral("2 rows × 4 columns"));
        waitForSave();
        const Palette palette = readLibrary().palettes[0];
        QCOMPARE(palette.size(), 8);
        int found = 0;
        for (const Jingle &jingle : palette.jingles)
            found += jingle.label == QStringLiteral("S10") ? 1 : 0;
        QCOMPARE(found, 1);
    }

    void deletingIsRefusedWhenThereIsNoRoomToMoveTheSounds()
    {
        writeLibrary(1, 4, {0, 1, 2, 3}); // every button has a sound
        auto app = open();
        QWidget *w = app->window.get();
        auto info = newAnswer();
        answerDialog(info, QMessageBox::Ok);
        click(pushButton(w, QStringLiteral("− column")));
        QVERIFY(info->seen);
        QVERIFY(info->text.contains(QStringLiteral("cannot be deleted")));
        QCOMPARE(gridText(w), QStringLiteral("1 rows × 4 columns"));
        // A palette keeps at least one row.
        click(pushButton(w, QStringLiteral("− row")));
        QCOMPARE(gridText(w), QStringLiteral("1 rows × 4 columns"));
    }

    void theGridDoesNotChangeWhileASoundIsOnAir()
    {
        writeLibrary(3, 4, {0});
        auto app = open();
        QWidget *w = app->window.get();
        QTest::mousePress(gridButton(w, 0), Qt::LeftButton);
        QTest::mouseRelease(gridButton(w, 0), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().isSlotActive(0), 3000);
        auto info = newAnswer();
        answerDialog(info, QMessageBox::Ok);
        click(pushButton(w, QStringLiteral("+ row")));
        QVERIFY(info->seen);
        QVERIFY(info->text.contains(QStringLiteral("on air")));
        QCOMPARE(gridText(w), QStringLiteral("3 rows × 4 columns"));
        app->window->player().stopAll();
    }

    // Long words must not make the window wider than the screen of a small laptop. The limit
    // leaves room for the wider fonts of some systems.
    void theWindowFitsASmallScreenInEveryLanguage()
    {
        writeLibrary(5, 6, {0});
        const QString style = qApp->styleSheet();
        const auto restore = qScopeGuard([&style] { qApp->setStyleSheet(style); });
        theme::apply(*qApp, theme::schemeFromName(QStringLiteral("dark")));
        for (const char *language : {"fr", "es", "pt_BR", "it", "de", "el", "hu"}) {
            QTranslator translator;
            QVERIFY(translator.load(QStringLiteral(":/i18n/openjp_%1.qm").arg(QLatin1String(language))));
            qApp->installTranslator(&translator);
            Settings settings;
            settings.setFeaturesAsked(true);
            MainWindow window(settings);
            window.show();
            const int width = window.minimumSizeHint().width();
            qApp->removeTranslator(&translator);
            QVERIFY2(width <= 1366, qPrintable(QStringLiteral("%1: %2 pixels").arg(QLatin1String(language)).arg(width)));
        }
    }

    // The text of the About window wraps: the window must be tall enough to show it to the end.
    void theAboutWindowShowsAllItsTextInEveryLanguage()
    {
        for (const char *language : {"en", "fr", "es", "pt_BR", "it", "de", "el", "hu"}) {
            QTranslator translator;
            if (qstrcmp(language, "en") != 0) {
                QVERIFY(translator.load(QStringLiteral(":/i18n/openjp_%1.qm").arg(QLatin1String(language))));
                qApp->installTranslator(&translator);
            }
            AboutDialog dialog;
            dialog.show();
            QCoreApplication::processEvents();
            qApp->removeTranslator(&translator);
            const auto labels = dialog.findChildren<QLabel *>();
            for (const QLabel *label : labels) {
                if (label->wordWrap() && !label->text().isEmpty())
                    QVERIFY2(label->height() >= label->heightForWidth(label->width()), language);
            }
        }
    }

    void theSidePanelCanBeOnEitherSide()
    {
        writeLibrary(2, 3, {0});
        auto sidePanelIsLeft = [](MainWindow *window) {
            auto *panel = window->findChild<QTabWidget *>(QStringLiteral("sidePanel"));
            auto *button = gridButton(window, 0);
            return panel && button && panel->mapToGlobal(QPoint(0, 0)).x() < button->mapToGlobal(QPoint(0, 0)).x();
        };
        {
            Settings settings;
            settings.setSidePanelLeft(false);
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            QVERIFY(!sidePanelIsLeft(window.get()));
        }
        Settings settings;
        settings.setSidePanelLeft(true);
        {
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            QVERIFY(sidePanelIsLeft(window.get()));
        }
        settings.setSidePanelLeft(false);
    }

    void copyAndPasteFromTheMenu()
    {
        writeLibrary(2, 3, {0});
        {
            Settings settings;
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            chooseInMenu({QStringLiteral("Copy")});
            emit gridButton(window.get(), 0)->contextMenuRequested(0, gridButton(window.get(), 0)->mapToGlobal(QPoint(10, 10)));
            chooseInMenu({QStringLiteral("Paste")});
            emit gridButton(window.get(), 4)->contextMenuRequested(4, gridButton(window.get(), 4)->mapToGlobal(QPoint(10, 10)));
            waitForSave();
        }
        const Palette palette = readLibrary().palettes[0];
        QCOMPARE(palette.jingles[4].label, QStringLiteral("S1"));
        QCOMPARE(palette.jingles[4].path, palette.jingles[0].path);
        QCOMPARE(palette.jingles[0].label, QStringLiteral("S1")); // the source is still there
    }

    void draggingMovesSwapsAndCopies()
    {
        writeLibrary(2, 3, {0, 1});
        {
            Settings settings;
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            // Move onto an empty button: it takes the place of the moved one.
            emit gridButton(window.get(), 0)->buttonDropped(0, 5, false);
            // Swap with a button that has a sound.
            emit gridButton(window.get(), 1)->buttonDropped(1, 5, false);
            // Copy onto a button that has a sound: asked first. No keeps it, Yes replaces it.
            auto no = newAnswer();
            answerDialog(no, QMessageBox::No);
            emit gridButton(window.get(), 1)->buttonDropped(5, 1, true);
            QVERIFY(no->seen);
            waitForSave();
            const Palette kept = readLibrary().palettes[0];
            QCOMPARE(kept.jingles[5].label, QStringLiteral("S2"));
            QCOMPARE(kept.jingles[1].label, QStringLiteral("S1"));
            auto yes = newAnswer();
            answerDialog(yes, QMessageBox::Yes);
            emit gridButton(window.get(), 1)->buttonDropped(5, 1, true);
            QVERIFY(yes->seen);
            waitForSave();
        }
        const Palette palette = readLibrary().palettes[0];
        QVERIFY(palette.jingles[0].isEmpty());
        QCOMPARE(palette.jingles[1].label, QStringLiteral("S2"));
        QCOMPARE(palette.jingles[5].label, QStringLiteral("S2"));
    }

    void aSoundOnAirCannotBeMovedByDragging()
    {
        writeLibrary(2, 3, {0});
        auto app = open();
        QWidget *w = app->window.get();
        QTest::mouseClick(gridButton(w, 0), Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(app->window->player().isSlotActive(0), 3000);
        auto info = newAnswer();
        answerDialog(info, QMessageBox::Ok, 10);
        emit gridButton(w, 0)->buttonDropped(0, 3, false);
        app->window->player().stopAll();
        waitForSave();
        const Palette palette = readLibrary().palettes[0];
        QVERIFY(!palette.jingles[0].isEmpty());
        QVERIFY(palette.jingles[3].isEmpty());
    }

    void theOutputOfAButtonIsChosenInItsMenu()
    {
        writeLibrary(2, 3, {0});
        {
            // With the main output alone there is nothing to choose.
            auto app = open();
            QVERIFY(!app->window->findChild<QSlider *>(QStringLiteral("outputVolume2")));
            chooseInMenu({QStringLiteral("Output"), QStringLiteral("2 ")});
            emit gridButton(app->window.get(), 0)->contextMenuRequested(0, QPoint(10, 10));
            QCOMPARE(app->window->player().jingleAt(0).outputs, OutputMask(0));
        }
        Settings settings;
        OutputSetups outputs = settings.outputs();
        outputs[1].name = QStringLiteral("Backstage");
        outputs[1].device = QStringLiteral("USB card");
        outputs[1].firstChannel = 2;
        outputs[1].volume = 50;
        settings.setOutputs(outputs);
        const auto cleanUp = qScopeGuard([] { Settings().setOutputs(OutputSetups()); });
        auto app = open();
        QCOMPARE(app->settings.outputs()[1].firstChannel, 2);
        auto *slider = app->window->findChild<QSlider *>(QStringLiteral("outputVolume2"));
        QVERIFY(slider);
        QCOMPARE(slider->value(), 50);
        slider->setValue(80);
        QCOMPARE(app->settings.outputs()[1].volume, 80);
        chooseInMenu({QStringLiteral("Output"), QStringLiteral("2 — Backstage")});
        emit gridButton(app->window.get(), 0)->contextMenuRequested(0, QPoint(10, 10));
        QCOMPARE(app->window->player().jingleAt(0).outputs, OutputMask(0b10));
        waitForSave();
        QCOMPARE(readLibrary().palettes[0].jingles[0].outputs, OutputMask(0b10));
    }

    void preListenNeedsHeadphonesAndNeverGoesOnAir()
    {
        writeLibrary(2, 3, {0});
        const auto cleanUp = qScopeGuard([] { Settings().setOutputs(OutputSetups()); });
        {
            auto app = open();
            QPushButton *toggle = pushButton(app->window.get(), QStringLiteral("Pre-listen"));
            click(toggle);
            QVERIFY(!toggle->isChecked()); // refused: no headphones
            QVERIFY(app->window->statusBar()->currentMessage().contains(QStringLiteral("headphones")));
        }
        Settings settings;
        OutputSetups outputs = settings.outputs();
        outputs[Engine::kPreListen].device = QStringLiteral("Headphones");
        settings.setOutputs(outputs);
        auto app = open();
        Player &player = app->window->player();
        QVERIFY(QTest::qWaitFor([&] { return player.slotInfo(0).state == Player::SlotState::Ready; }));
        QPushButton *toggle = pushButton(app->window.get(), QStringLiteral("Pre-listen"));
        click(toggle);
        QVERIFY(toggle->isChecked());
        QTest::mouseClick(gridButton(app->window.get(), 0), Qt::LeftButton);
        QVERIFY(player.isPreListening(0) && !player.isSlotActive(0));
        QTest::keyClick(app->window.get(), Qt::Key_P); // back to normal: the headphones stop
        QVERIFY(!toggle->isChecked() && !player.isPreListening(0));
        QTest::mouseClick(gridButton(app->window.get(), 0), Qt::LeftButton);
        QVERIFY(player.isSlotActive(0));
        player.stopAll();
    }

    void theGoKeyFiresTheCuesOneByOne()
    {
        writeLibraryWithCues();
        QCOMPARE(readLibrary().cues.size(), 2);
        auto app = open();
        MainWindow *w = app->window.get();
        QCOMPARE(w->player().cueCursor(), 0);
        QVERIFY(pushButton(w, QStringLiteral("GO"))->isEnabled());
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(0), 3000);
        QCOMPARE(w->player().cueCursor(), 1);
        // The GO button does the same as the key.
        QPushButton *go = pushButton(w, QStringLiteral("GO"));
        QVERIFY(go);
        click(go);
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(1), 3000);
        QCOMPARE(w->player().cueCursor(), 2);
        QVERIFY(!go->isEnabled()); // end of the list
        w->player().stopAll();
        waitForSave();
    }

    void theCueListCoversTheScreenAndTheKeysStillWork()
    {
        writeLibraryWithCues();
        auto app = open();
        MainWindow *w = app->window.get();
        QVERIFY(!w->findChild<CueScreen *>());
        QTest::keyClick(w, Qt::Key_F11);
        auto *screen = w->findChild<CueScreen *>();
        QVERIFY(screen && screen->isVisible());
        QVERIFY(w->isFullScreen());
        QCOMPARE(screen->size(), w->size());
        QCOMPARE(screen->view().next, QStringLiteral("Q1 — "));
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(0), 3000);
        QTRY_COMPARE(screen->view().sound, QStringLiteral("S1"));
        QVERIFY(screen->view().next.startsWith(QStringLiteral("Q2")));
        screen->grab(); // painting it does not crash
        // Esc stops the sounds, as everywhere, and does not leave the screen.
        QTest::keyClick(w, Qt::Key_Escape);
        QTRY_VERIFY(!w->player().isSlotActive(0));
        QVERIFY(screen->isVisible());
        click(screen->findChild<QPushButton *>(QStringLiteral("screenGo")));
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(1), 3000);
        QVERIFY(!screen->view().canGo);
        QTest::keyClick(w, Qt::Key_F11);
        QVERIFY(!screen->isVisible());
        QVERIFY(!w->isFullScreen());
        w->player().stopAll();
        waitForSave();
    }

    void theUndoKeyAndButtonTakeBackTheLastGo()
    {
        writeLibraryWithCues();
        auto app = open();
        MainWindow *w = app->window.get();
        QPushButton *undo = pushButton(w, QStringLiteral("Undo GO"));
        QVERIFY(undo);
        QVERIFY(!undo->isEnabled());
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(0), 3000);
        QVERIFY(undo->isEnabled());
        QTest::keyClick(w, Qt::Key_Backspace);
        QCOMPARE(w->player().cueCursor(), 0);
        QTRY_VERIFY_WITH_TIMEOUT(!w->player().isSlotActive(0), 3000);
        QVERIFY(!undo->isEnabled());
        QTest::keyClick(w, Qt::Key_Space);
        QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(0), 3000);
        click(undo);
        QCOMPARE(w->player().cueCursor(), 0);
        w->player().stopAll();
        waitForSave();
    }

    void withoutCuesTheGoKeyDoesNothing()
    {
        writeLibrary(2, 3, {0});
        auto app = open();
        MainWindow *w = app->window.get();
        QTest::keyClick(w, Qt::Key_Space);
        QTest::qWait(300);
        QVERIFY(!w->player().isSlotActive(0));
        QCOMPARE(w->player().cueCursor(), 0);
    }

    void hiddenFeaturesDisappearAndTheirKeysDoNothing()
    {
        writeLibraryWithCues();
        Settings settings;
        auto restore = qScopeGuard([&] {
            for (const QString &id : feature::all())
                settings.setFeatureEnabled(id, true);
        });
        for (const QString &id : feature::all())
            settings.setFeatureEnabled(id, false);
        {
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            auto *panel = window->findChild<QTabWidget *>(QStringLiteral("sidePanel"));
            QVERIFY(panel);
            QVERIFY(panel->isTabVisible(0)); // palettes
            QVERIFY(panel->isTabVisible(3)); // project
            for (int hidden : {1, 2, 4, 5}) // time, stream, groups, cues
                QVERIFY2(!panel->isTabVisible(hidden), qPrintable(QString::number(hidden)));
            QVERIFY(!window->findChild<QWidget *>(QStringLiteral("hotPanel"))->isVisible());
            if (auto *midi = window->findChild<QPushButton *>(QStringLiteral("midi")))
                QVERIFY(!midi->isVisible());
            // The GO key does nothing although the project holds cues, and they are kept.
            QTest::keyClick(window.get(), Qt::Key_Space);
            QTest::qWait(300);
            QVERIFY(!window->player().isSlotActive(0));
            QCOMPARE(window->player().cueCursor(), 0);
        }
        // Everything comes back, with the cues untouched.
        for (const QString &id : feature::all())
            settings.setFeatureEnabled(id, true);
        auto window = std::make_unique<MainWindow>(settings);
        show(window.get());
        auto *panel = window->findChild<QTabWidget *>(QStringLiteral("sidePanel"));
        for (int tab = 0; tab < panel->count(); ++tab)
            QVERIFY(panel->isTabVisible(tab));
        QVERIFY(window->findChild<QWidget *>(QStringLiteral("hotPanel"))->isVisible());
        QTest::keyClick(window.get(), Qt::Key_Space);
        QTRY_VERIFY_WITH_TIMEOUT(window->player().isSlotActive(0), 3000);
        window->player().stopAll();
        waitForSave();
    }

    void hidingShowModeUnlocksTheEditing()
    {
        Settings settings;
        auto restore = qScopeGuard([&] {
            settings.setFeatureEnabled(feature::kShow, true);
            settings.setShowMode(false);
        });
        settings.setShowMode(true); // the last session ended locked
        {
            auto window = std::make_unique<MainWindow>(settings);
            show(window.get());
            QVERIFY(settings.showMode());
            QVERIFY(window->findChild<QPushButton *>(QStringLiteral("showmode"))->isVisible());
        }
        settings.setFeatureEnabled(feature::kShow, false);
        auto window = std::make_unique<MainWindow>(settings);
        show(window.get());
        QVERIFY(!settings.showMode());
        QVERIFY(!window->findChild<QPushButton *>(QStringLiteral("showmode"))->isVisible());
        waitForSave();
    }

    void theFeaturesWindowShowsEverythingAndNotesWhatIsKept()
    {
        QMap<QString, bool> off;
        for (const QString &id : feature::all())
            off.insert(id, false);
        FeaturesDialog dialog(off, {{feature::kCues, QStringLiteral("3 cues are kept")}});
        dialog.show();
        for (bool shown : dialog.values())
            QVERIFY(!shown);
        // The note of a hidden part is visible, and goes away when the part is shown again.
        QLabel *note = nullptr;
        for (QLabel *label : dialog.findChildren<QLabel *>()) {
            if (label->text() == QLatin1String("3 cues are kept"))
                note = label;
        }
        QVERIFY(note);
        QVERIFY(note->isVisible());
        click(pushButton(&dialog, QStringLiteral("Show everything")));
        for (bool shown : dialog.values())
            QVERIFY(shown);
        QVERIFY(!note->isVisible());
    }

    void aCueKeepsItsButtonWhenTheButtonIsMoved()
    {
        writeLibraryWithCues();
        {
            auto app = open();
            MainWindow *w = app->window.get();
            emit gridButton(w, 0)->buttonDropped(0, 5, false); // move button 1 to the last place
            QTest::keyClick(w, Qt::Key_Space);
            QTRY_VERIFY_WITH_TIMEOUT(w->player().isSlotActive(5), 3000);
            QVERIFY(!w->player().isSlotActive(0));
            w->player().stopAll();
            waitForSave();
        }
        // After a restart the cue still points at the moved button.
        const Library library = readLibrary();
        QCOMPARE(library.cues.size(), 2);
        QCOMPARE(library.locate(library.cues[0].steps[0].uid).slot, 5);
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
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    TestWindow test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_window.moc"
