// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.
//
// What people do with the program, played from the first click to what comes out of the
// sound card: the whole window, real mouse and keyboard events, and virtual sound cards
// that are listened to. Run before every release (see docs/RELEASING.md). Skipped unless
// run through tools/testing/with-virtual-cards.sh.

#include "TestUtils.h"
#include "VirtualCards.h"
#include "app/DataFolder.h"
#include "model/Palette.h"
#include "ui/JingleButton.h"
#include "ui/MainWindow.h"
#include "ui/Settings.h"
#include "ui/SoundListDialog.h"
#include "ui/WaveformDialog.h"

#include <QApplication>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QTableWidget>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QInputDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>

using namespace ojp;

namespace {

const QString kHall = QStringLiteral("ojp_hall");
const QString kHeadphones = QStringLiteral("ojp_headphones");

// The test sounds, by their frequency in Hz.
constexpr int kRain = 440;
constexpr int kDoor = 700;
constexpr int kBell = 1100;

// Answers "No" to the question that is about to be asked.
void answerNo(bool *asked, int triesLeft = 60)
{
    QTimer::singleShot(50, [asked, triesLeft] {
        if (auto *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            *asked = true;
            box->button(QMessageBox::No)->click();
        } else if (triesLeft > 0) {
            answerNo(asked, triesLeft - 1);
        }
    });
}

// Presses "Yes" or "OK" on every message box that shows up while this object lives.
class SayYes : public QObject {
public:
    SayYes()
    {
        connect(&m_timer, &QTimer::timeout, this, [] {
            QWidget *modal = QApplication::activeModalWidget();
            if (auto *question = qobject_cast<QInputDialog *>(modal))
                question->accept(); // with the name that is proposed
            auto *box = qobject_cast<QMessageBox *>(modal);
            if (!box)
                return;
            QAbstractButton *yes = box->button(QMessageBox::Yes);
            if (yes)
                yes->click();
            else
                box->accept();
        });
        m_timer.start(20);
    }

private:
    QTimer m_timer;
};

} // namespace

class TestScenarios : public QObject {
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> m_home;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    OutputSetups m_outputs; // those of the settings of the next start

    QString sound(int frequency) const
    {
        return m_home->filePath(QStringLiteral("sounds/%1.wav").arg(frequency));
    }

    void start()
    {
        m_settings = std::make_unique<Settings>();
        m_settings->setFeaturesAsked(true);
        m_settings->setOutputs(m_outputs); // first: it includes the main output
        m_settings->setOutputDevice(kHall);
        m_window = std::make_unique<MainWindow>(*m_settings);
        m_window->show();
        (void)QTest::qWaitForWindowExposed(m_window.get());
        m_window->activateWindow();
        (void)QTest::qWaitForWindowActive(m_window.get());
    }

    void quit()
    {
        if (!m_window)
            return;
        m_window->player().stopAll(); // or the window asks first
        QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        m_window->close();
        m_window.reset();
        m_settings.reset();
    }

    // Plugs back a card that a failed scenario left unplugged.
    static void plugBack(const QString &card)
    {
        const auto devices = Engine::playbackDevices();
        if (std::find(devices.begin(), devices.end(), card.toStdString()) == devices.end())
            QVERIFY(test::plug(card));
    }

    // A show already prepared: two palettes, a hot jingle and two cues.
    void prepareShow()
    {
        Library library;
        Palette first = Palette::create(QStringLiteral("Act 1"));
        first.jingles[0].path = sound(kRain);
        first.jingles[0].loop = true;
        first.jingles[1].path = sound(kDoor);
        first.jingles[1].loop = true;
        library.palettes.append(first);
        library.palettes.append(Palette::create(QStringLiteral("Act 2")));
        library.palettes[1].jingles[0].path = sound(kBell);
        library.hot.jingles[0].path = sound(kBell);
        library.hot.jingles[0].loop = true;
        const QString id = library.palettes[0].id;
        Cue rain;
        rain.number = QStringLiteral("Q1");
        rain.steps = {CueStep{library.ensureUid(id, 0)}};
        Cue door;
        door.number = QStringLiteral("Q2");
        door.steps = {CueStep{library.ensureUid(id, 1)}};
        library.cues = {rain, door};
        QVERIFY(QDir().mkpath(QFileInfo(Settings::libraryFile()).absolutePath()));
        QVERIFY(library.save(Settings::libraryFile()));
    }

    JingleButton *button(int slot) const
    {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        for (JingleButton *b : m_window->findChildren<JingleButton *>()) {
            if (b->slot() == slot)
                return b;
        }
        return nullptr;
    }

    // The middle of the upper part of a button, away from its volume slider.
    QPoint middle(int slot) const { return QPoint(button(slot)->width() / 3, button(slot)->height() / 2); }
    void click(int slot) { QTest::mouseClick(button(slot), Qt::LeftButton, Qt::NoModifier, middle(slot)); }
    void key(Qt::Key k) { QTest::keyClick(m_window.get(), k); }

    bool ready(int slot) const { return m_window->player().slotInfo(slot).state == Player::SlotState::Ready; }

    void drop(int slot, const QStringList &files)
    {
        QMimeData data;
        QList<QUrl> urls;
        for (const QString &file : files)
            urls << QUrl::fromLocalFile(file);
        data.setUrls(urls);
        JingleButton *target = button(slot);
        QDragEnterEvent enter(middle(slot), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(target, &enter);
        QDropEvent event(middle(slot), Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(target, &event);
    }

    // What is heard on a card: exactly the given sounds, and not the others.
    bool hears(const QList<int> &expected, const QString &card = kHall)
    {
        QTest::qWait(300); // starts, stops and fades take effect
        const QVector<float> recording = test::record(card);
        bool right = !recording.isEmpty();
        QStringList heard;
        for (int frequency : {kRain, kDoor, kBell}) {
            const double amplitude = test::amplitudeAt(recording, frequency);
            heard << QStringLiteral("%1 Hz: %2").arg(frequency).arg(amplitude, 0, 'f', 3);
            right = right && (expected.contains(frequency) ? amplitude > 0.1 : amplitude < 0.02);
        }
        if (!right)
            qWarning("Heard on %s: %s", qPrintable(card), qPrintable(heard.join(QStringLiteral(", "))));
        return right;
    }

    // Right click on a button, then the entries of its menu, submenus included. `inDialog`
    // works in the window the last entry opens. False if an entry is missing or greyed out.
    bool choose(int slot, const QStringList &entries, const std::function<void(QDialog *)> &inDialog = {})
    {
        bool done = false;
        QTimer::singleShot(50, this, [&] {
            auto *top = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            QMenu *menu = top;
            QAction *action = nullptr;
            for (const QString &entry : entries) {
                action = nullptr;
                if (!menu)
                    break;
                for (QAction *candidate : menu->actions()) {
                    // "Copy\tCtrl+C", "Start here (1.2)": the beginning is enough.
                    if (candidate->text().startsWith(entry)) {
                        action = candidate;
                        break;
                    }
                }
                if (!action || !action->isEnabled())
                    break;
                menu = action->menu();
            }
            if (top)
                top->hide();
            if (!action || !action->isEnabled())
                return;
            done = true;
            if (inDialog) {
                QTimer::singleShot(100, this, [&] {
                    auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                    done = dialog != nullptr;
                    if (dialog) {
                        inDialog(dialog);
                        if (dialog->isVisible())
                            dialog->reject(); // never leave the test stuck
                    }
                });
            }
            action->trigger();
        });
        emit button(slot)->contextMenuRequested(slot, button(slot)->mapToGlobal(middle(slot)));
        m_window->activateWindow(); // the menu took the keyboard
        return done;
    }

    static void answer(QDialog *dialog, QDialogButtonBox::StandardButton which)
    {
        dialog->findChild<QDialogButtonBox *>()->button(which)->click();
    }

    // The show as it is written on the disk, once the pending changes are in.
    static Library saved()
    {
        QTest::qWait(900); // saved after 400 ms; changes closer than 800 ms are undone together
        Library library;
        QString error;
        if (!library.load(Settings::libraryFile(), &error))
            qWarning("Cannot read the library: %s", qPrintable(error));
        return library;
    }

    // Every filled button shown can be played: none is lost or broken.
    bool allPlayable(const Palette &palette) const
    {
        for (int slot = 0; slot < palette.size(); ++slot) {
            const Player::SlotState state = m_window->player().slotInfo(slot).state;
            if (!palette.jingles[slot].isEmpty()
                && (state == Player::SlotState::Missing || state == Player::SlotState::Error
                    || state == Player::SlotState::Empty)) {
                qWarning("button %d is in state %d", slot + 1, int(state));
                return false;
            }
        }
        return true;
    }

    void clickText(const QString &text)
    {
        for (QPushButton *b : m_window->findChildren<QPushButton *>()) {
            if (b->isVisible() && b->text() == text) {
                QTest::mouseClick(b, Qt::LeftButton);
                return;
            }
        }
        QFAIL(qPrintable(QStringLiteral("no button “%1”").arg(text)));
    }

    // After a menu or a question, the window has to take the keyboard back.
    void shortcut(Qt::KeyboardModifiers modifiers)
    {
        m_window->activateWindow();
        (void)QTest::qWaitForWindowActive(m_window.get());
        QTest::keyClick(m_window.get(), Qt::Key_Z, modifiers);
    }
    void undo() { shortcut(Qt::ControlModifier); }
    void redo() { shortcut(Qt::ControlModifier | Qt::ShiftModifier); }

private slots:
    void initTestCase()
    {
        if (!test::virtualCardsAvailable())
            QSKIP("Run through tools/testing/with-virtual-cards.sh");
        const auto devices = Engine::playbackDevices();
        // Never go on to play on the cards of the computer.
        for (const QString &card : {kHall, kHeadphones})
            QVERIFY2(std::find(devices.begin(), devices.end(), card.toStdString()) != devices.end(),
                     "the virtual cards are not listed");
    }

    void init()
    {
        m_outputs = OutputSetups();
        m_home = std::make_unique<QTemporaryDir>();
        DataFolder::use(m_home->path());
        QVERIFY(QDir(m_home->path()).mkpath(QStringLiteral("sounds")));
        for (int frequency : {kRain, kDoor, kBell})
            QVERIFY(test::writeSineWav(sound(frequency), 8.0, frequency));
    }

    void cleanup()
    {
        quit();
        plugBack(kHall);
        DataFolder::use(QString());
        m_home.reset();
    }

    void aFirstShowBuiltByDraggingFiles()
    {
        start();
        QVERIFY(hears({}));
        drop(0, {sound(kRain), sound(kDoor)}); // the second file fills the next button
        QTRY_VERIFY(ready(0) && ready(1));
        click(0);
        QVERIFY(hears({kRain}));
        click(0); // a second click stops it
        QVERIFY(hears({}));
        click(1);
        QVERIFY(hears({kDoor}));
        key(Qt::Key_Escape);
        QVERIFY(hears({}));
    }

    void theShowIsStillThereTheNextDay()
    {
        start();
        drop(0, {sound(kRain)});
        QTRY_VERIFY(ready(0));
        quit();
        start();
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(hears({kRain}));
    }

    void soundsAreMixedUnlessAutoMixIsOn()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        click(0);
        click(1);
        QVERIFY(hears({kRain, kDoor}));
        key(Qt::Key_Escape);
        key(Qt::Key_M);
        click(0);
        QVERIFY(hears({kRain}));
        click(1);
        QTest::qWait(3000); // the fade
        QVERIFY(hears({kDoor}));
    }

    void touchPlaySoundsWhileTheButtonIsHeld()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        key(Qt::Key_H);
        QTest::mousePress(button(0), Qt::LeftButton, Qt::NoModifier, middle(0));
        QVERIFY(hears({kRain}));
        QTest::mouseRelease(button(0), Qt::LeftButton, Qt::NoModifier, middle(0));
        QVERIFY(hears({}));
    }

    void changingPaletteDoesNotCutTheSoundOnAir()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(Player::kFirstHotSlot));
        click(0);
        key(Qt::Key_PageDown);
        QVERIFY(hears({kRain}));
        click(Player::kFirstHotSlot); // the hot jingles stay on every palette
        QVERIFY(hears({kRain, kBell}));
    }

    void quittingAsksFirstWhileAnythingIsOnAir()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(Player::kFirstHotSlot));
        // A hot jingle, or a sound of a palette that is not shown.
        for (int slot : {int(Player::kFirstHotSlot), 0}) {
            click(slot);
            if (slot == 0)
                key(Qt::Key_PageDown);
            bool asked = false;
            answerNo(&asked);
            QVERIFY(!m_window->close());
            QVERIFY(asked);
            QVERIFY(m_window->isVisible());
            QVERIFY(hears({slot == 0 ? kRain : kBell}));
            m_window->activateWindow(); // the question took the keyboard
            QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
            key(Qt::Key_Escape);
            QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        }
        QVERIFY(m_window->close());
    }

    void theMasterVolumeSilencesAndRestores()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        auto *volume = m_window->findChild<QSlider *>(QStringLiteral("volume"));
        QVERIFY(volume);
        click(0);
        volume->setValue(0);
        QVERIFY(hears({}));
        volume->setValue(100);
        QVERIFY(hears({kRain}));
    }

    void aPlayIsRunFromTheCueList()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        key(Qt::Key_Space);
        QVERIFY(hears({kRain}));
        key(Qt::Key_Space);
        QVERIFY(hears({kRain, kDoor}));
        key(Qt::Key_Backspace); // "too early": the last GO is taken back
        QTest::qWait(1000);
        QVERIFY(hears({kRain}));
    }

    void showModePlaysButDoesNotLetTheShowBeChanged()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        auto *showMode = m_window->findChild<QPushButton *>(QStringLiteral("showmode"));
        QVERIFY(showMode);
        QTest::mouseClick(showMode, Qt::LeftButton);
        QVERIFY(m_settings->showMode());
        drop(2, {sound(kBell)}); // refused
        click(0);
        QVERIFY(hears({kRain}));
        QTest::qWait(900); // changes would be saved by now
        Library saved;
        QString error;
        QVERIFY2(saved.load(Settings::libraryFile(), &error), qPrintable(error));
        QVERIFY(saved.palettes[0].jingles[2].isEmpty());
    }

    void aMissingFileDoesNotStopTheShow()
    {
        prepareShow();
        QVERIFY(QFile::remove(sound(kRain)));
        start();
        QTRY_VERIFY(ready(1));
        click(0);
        QVERIFY(hears({}));
        click(1);
        QVERIFY(hears({kDoor}));
    }

    void noButtonSaysItsFileIsLostWhileTheSoundsLoad()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        drop(2, {sound(kBell)});
        drop(3, {sound(kDoor)}); // a changed palette loads its sounds into memory again
        // Watched all along: even a short flash of "file not found" frightens during a show.
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < 2000) {
            QTest::qWait(5);
            for (int slot : {0, 1, 2, 3, int(Player::kFirstHotSlot)})
                QVERIFY2(m_window->player().slotInfo(slot).state != Player::SlotState::Missing,
                         qPrintable(QStringLiteral("button %1").arg(slot + 1)));
        }
    }

    void aSoundIsCheckedInTheHeadphonesBeforeGoingOnAir()
    {
        m_outputs[Engine::kPreListen].device = kHeadphones;
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        click(0); // on air
        QTRY_VERIFY(m_window->player().isOutputReady(Engine::kPreListen));
        key(Qt::Key_P);
        click(1); // in the headphones only
        QVERIFY(hears({kRain}));
        QVERIFY(hears({kDoor}, kHeadphones));
        key(Qt::Key_P);
        QVERIFY(hears({}, kHeadphones));
        QVERIFY(hears({kRain}));
    }

    void playStopInTheEditorStopsTheSoundThatIsOnAir()
    {
        m_outputs[Engine::kPreListen].device = kHeadphones;
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        QTRY_VERIFY(m_window->player().isOutputReady(Engine::kPreListen));
        click(0);
        QVERIFY(hears({kRain}));
        QVERIFY(choose(0, {QStringLiteral("Waveform")}, [this](QDialog *dialog) {
            QPushButton *play = nullptr;
            for (QPushButton *b : dialog->findChildren<QPushButton *>()) {
                if (b->text() == QStringLiteral("Play / Stop"))
                    play = b;
            }
            QVERIFY(play);
            play->click(); // on air: stopped, not started again in the headphones
            QTRY_VERIFY(!m_window->player().isAnythingOnAir());
            QVERIFY(!m_window->player().isPreListening(0));
            QVERIFY(hears({}, kHeadphones));
            play->click(); // silent: now heard in the headphones only
            QVERIFY(hears({kRain}, kHeadphones));
            QVERIFY(hears({}));
            play->click();
            QVERIFY(hears({}, kHeadphones));
        }));
    }

    // Changes the prepared show before the program opens it.
    static void editShow(const std::function<void(Library &)> &edit)
    {
        Library library;
        QString error;
        QVERIFY2(library.load(Settings::libraryFile(), &error), qPrintable(error));
        edit(library);
        QVERIFY(library.save(Settings::libraryFile()));
    }

    void oneButtonPlaysItsListOfSoundsInTurn()
    {
        QVERIFY(test::writeSineWav(sound(kRain), 2.0, kRain));
        prepareShow();
        editShow([this](Library &library) {
            Jingle &jingle = library.palettes[0].jingles[0];
            jingle.loop = false;
            jingle.tracks = {Jingle::Track{sound(kDoor)}};
        });
        start();
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(hears({kRain}));
        QTest::qWait(1500); // the first sound is over
        QVERIFY(hears({kDoor}));
    }

    void musicRepeatsUntilTheCueThatLetsItEnd()
    {
        QVERIFY(test::writeSineWav(sound(kRain), 3.0, kRain));
        prepareShow();
        editShow([](Library &library) {
            Jingle &jingle = library.palettes[0].jingles[0];
            jingle.loop = false;
            jingle.loopFrom = 0.5;
            jingle.loopTo = 1.5;
            library.cues[1].steps = {CueStep{library.cues[0].steps[0].uid, GroupAction::Devamp}};
        });
        start();
        QTRY_VERIFY(ready(0));
        key(Qt::Key_Space);
        QTest::qWait(4000); // longer than the file: the part is repeating
        QVERIFY(hears({kRain}));
        key(Qt::Key_Space);
        QTest::qWait(3000);
        QVERIFY(hears({}));
    }

    void aMarkerInASoundFiresTheNextCue()
    {
        prepareShow();
        editShow([](Library &library) {
            library.cues[1].id = QStringLiteral("door");
            library.palettes[0].jingles[0].markers = {Marker{1.5, QStringLiteral("knock"), QStringLiteral("door")}};
        });
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        key(Qt::Key_Space);
        QVERIFY(hears({kRain}));
        QTest::qWait(1000);
        QVERIFY(hears({kRain, kDoor}));
        QCOMPARE(m_window->player().cueCursor(), 2);
    }

    void aRehearsalResumesFromTheSelectedCue()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        QListWidget *cues = nullptr;
        for (QListWidget *list : m_window->findChildren<QListWidget *>()) {
            if (list->count() > 0 && list->item(0)->text().contains(QStringLiteral("Q1")))
                cues = list;
        }
        QVERIFY(cues);
        cues->setCurrentRow(1); // before the second cue, the rain is already falling
        QPushButton *resume = nullptr;
        for (QPushButton *b : m_window->findChildren<QPushButton *>()) {
            if (b->text() == QStringLiteral("Resume here"))
                resume = b;
        }
        QVERIFY(resume);
        resume->click(); // its tab may not be the one shown
        QVERIFY(hears({kRain}));
        key(Qt::Key_Space);
        QVERIFY(hears({kRain, kDoor}));
    }

    void thePlayIsRunFromTheFullScreenCueList()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        key(Qt::Key_F11);
        QTRY_VERIFY(m_window->isFullScreen());
        key(Qt::Key_Space);
        QVERIFY(hears({kRain}));
        key(Qt::Key_F11);
        QTRY_VERIFY(!m_window->isFullScreen());
        key(Qt::Key_Space);
        QVERIFY(hears({kRain, kDoor}));
    }

    void theSoundCardIsUnpluggedDuringTheShow()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(hears({kRain}));
        QVERIFY(test::unplug(kHall));
        // The show goes on through another card.
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().deviceName() != kHall, 8000);
        QVERIFY(!m_window->player().isSilentOutput());
        QVERIFY(test::plug(kHall));
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().deviceName() == kHall && !m_window->player().audioDeviceLost(),
                                 10000);
        key(Qt::Key_Escape);
        click(0);
        QVERIFY(hears({kRain}));
    }

    void aButtonIsChangedFromItsMenuAndUndoTakesItBack()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        QVERIFY(choose(0, {QStringLiteral("Colour"), QStringLiteral("Red")}));
        QCOMPARE(saved().palettes[0].jingles[0].color, QStringLiteral("#c62828"));
        QVERIFY(choose(0, {QStringLiteral("Loop")}));
        QCOMPARE(saved().palettes[0].jingles[0].loop, false);
        QVERIFY(choose(0, {QStringLiteral("Label")}, [](QDialog *dialog) {
            dialog->findChild<QLineEdit *>()->setText(QStringLiteral("Storm"));
            dialog->accept();
        }));
        QCOMPARE(saved().palettes[0].jingles[0].label, QStringLiteral("Storm"));
        QVERIFY(choose(0, {QStringLiteral("Copy")}));
        QVERIFY(choose(5, {QStringLiteral("Paste")}));
        QCOMPARE(saved().palettes[0].jingles[5].label, QStringLiteral("Storm"));
        QVERIFY(choose(5, {QStringLiteral("Clear")}));
        QVERIFY(saved().palettes[0].jingles[5].isEmpty());
        undo();
        QCOMPARE(saved().palettes[0].jingles[5].label, QStringLiteral("Storm"));
        redo();
        QVERIFY(saved().palettes[0].jingles[5].isEmpty());
        QTRY_VERIFY(allPlayable(saved().palettes[0]));
        click(0);
        QVERIFY(hears({kRain}));
    }

    void effectsAreKeptWithOkAndForgottenWithCancel()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        const QStringList entry{QStringLiteral("Volume and effects")};
        auto change = [](QDialog *dialog) {
            auto *presets = dialog->findChild<QComboBox *>();
            emit presets->activated(presets->findText(QStringLiteral("Cathedral")));
        };
        QVERIFY(choose(0, entry, [&](QDialog *dialog) {
            change(dialog);
            answer(dialog, QDialogButtonBox::Cancel);
        }));
        QCOMPARE(saved().palettes[0].jingles[0].effects.reverbMix, 0.0);
        QVERIFY(choose(0, entry, [&](QDialog *dialog) {
            change(dialog);
            answer(dialog, QDialogButtonBox::Ok);
        }));
        QVERIFY(saved().palettes[0].jingles[0].effects.reverbMix > 0.0);
        QTRY_VERIFY(ready(0));
        click(0); // still the same sound, with its effect
        QVERIFY(hears({kRain}));
    }

    void theWaveformEditorChoosesWhatIsPlayed()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(1));
        QVERIFY(choose(1, {QStringLiteral("Waveform")}, [](QDialog *dialog) {
            auto *view = dialog->findChild<WaveformView *>();
            QTRY_VERIFY(view->duration() > 0.0); // read in the background
            view->moveHandle(WaveformView::Handle::Start, 2.0);
            view->moveHandle(WaveformView::Handle::End, 6.0);
            emit view->jingleEdited();
            answer(dialog, QDialogButtonBox::Ok);
        }));
        const Jingle jingle = saved().palettes[0].jingles[1];
        QCOMPARE(jingle.startSeconds, 2.0);
        QCOMPARE(jingle.endSeconds, 6.0);
        QTRY_VERIFY(qAbs(m_window->player().slotInfo(1).length - 4.0) < 0.05);
        click(1);
        QVERIFY(hears({kDoor}));
    }

    void theGridChangesOnlyWhileNothingIsOnAir()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        const Palette before = saved().palettes[0];
        const QStringList row{QStringLiteral("Row 1"), QStringLiteral("Insert a row above")};
        const QStringList column{QStringLiteral("Column 1"), QStringLiteral("Insert a column on the left")};
        const SayYes yes;
        click(1);
        QVERIFY(choose(0, row)); // refused, with an explanation
        QCOMPARE(saved().palettes[0].rows, before.rows);
        QVERIFY(hears({kDoor}));
        key(Qt::Key_Escape);
        QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        QVERIFY(choose(0, row));
        QCOMPARE(saved().palettes[0].rows, before.rows + 1);
        QVERIFY(choose(0, column));
        QCOMPARE(saved().palettes[0].columns, before.columns + 1);
        QTRY_VERIFY(allPlayable(saved().palettes[0]));
        undo();
        undo();
        const Palette after = saved().palettes[0];
        QCOMPARE(after.rows, before.rows);
        QCOMPARE(after.columns, before.columns);
        // Written relative to the data folder by the program.
        QCOMPARE(QFileInfo(after.jingles[0].path).fileName(), QFileInfo(before.jingles[0].path).fileName());
    }

    void palettesAreAddedCopiedAndDeleted()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        const SayYes yes;
        clickText(QStringLiteral("Duplicate"));
        QCOMPARE(saved().palettes.size(), 3);
        QTRY_VERIFY(ready(0) && ready(1));
        click(0);
        QVERIFY(hears({kRain}));
        key(Qt::Key_Escape);
        QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        clickText(QStringLiteral("Delete"));
        QCOMPARE(saved().palettes.size(), 2);
        clickText(QStringLiteral("New"));
        QCOMPARE(saved().palettes.size(), 3);
        undo();
        QCOMPARE(saved().palettes.size(), 2);
    }

    void aSoundOnAirCannotBeRemovedOrReplaced()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(!choose(0, {QStringLiteral("Clear")}));
        QVERIFY(!choose(0, {QStringLiteral("Assign a file")}));
        drop(0, {sound(kBell)});
        QCOMPARE(saved().palettes[0].jingles[0].path, sound(kRain));
        QVERIFY(hears({kRain}));
    }

    void aLongSessionOfEditingNeverLosesASound()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        const SayYes yes;
        QRandomGenerator random(1958); // the same session every time
        const QList<QStringList> entries = {
            {QStringLiteral("Colour"), QStringLiteral("Blue")},
            {QStringLiteral("Loop")},
            {QStringLiteral("Normalise level")},
            {QStringLiteral("Copy")},
            {QStringLiteral("Paste")},
            {QStringLiteral("Paste settings only")},
            {QStringLiteral("Clear")},
            {QStringLiteral("Play mode"), QStringLiteral("Play while held down")},
            {QStringLiteral("Row 1"), QStringLiteral("Insert a row below")},
            {QStringLiteral("Row 2"), QStringLiteral("Delete this row")},
            {QStringLiteral("Column 1"), QStringLiteral("Insert a column on the right")},
            {QStringLiteral("Column 2"), QStringLiteral("Delete this column")},
        };
        for (int action = 0; action < 250; ++action) {
            const int choice = random.bounded(int(entries.size()) + 7);
            const int slot = random.bounded(6);
            if (choice < entries.size())
                choose(slot, entries[choice]); // greyed out at times: that is fine
            else if (choice == entries.size())
                undo();
            else if (choice == entries.size() + 1)
                redo();
            else if (choice == entries.size() + 2)
                key(Qt::Key_PageDown);
            else if (choice == entries.size() + 3)
                key(Qt::Key_Escape);
            else
                click(slot);
            QTest::qWait(random.bounded(30));
            const Player::SlotState state = m_window->player().slotInfo(slot).state;
            QVERIFY2(state != Player::SlotState::Missing && state != Player::SlotState::Error,
                     qPrintable(QStringLiteral("action %1, button %2").arg(action).arg(slot + 1)));
        }
        key(Qt::Key_Escape);
        QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        // What is on the disk can be read again and still plays.
        const Library library = saved();
        QVERIFY(!library.palettes.isEmpty());
        quit();
        start();
        QTRY_VERIFY(ready(Player::kFirstHotSlot));
        click(Player::kFirstHotSlot);
        QVERIFY(hears({kBell}));
    }

    void severalSoundsArePutOnAButtonFromItsMenu()
    {
        prepareShow();
        editShow([](Library &library) { library.palettes[0].jingles[0].loop = false; });
        start();
        QTRY_VERIFY(ready(0));
        const QStringList entry{QStringLiteral("Several sounds")};
        auto addBell = [this](QDialog *dialog) { qobject_cast<SoundListDialog *>(dialog)->addFiles({sound(kBell)}); };
        QVERIFY(choose(0, entry, [&](QDialog *dialog) {
            addBell(dialog);
            answer(dialog, QDialogButtonBox::Cancel);
        }));
        QVERIFY(saved().palettes[0].jingles[0].tracks.isEmpty());
        QVERIFY(choose(0, entry, [&](QDialog *dialog) {
            addBell(dialog);
            answer(dialog, QDialogButtonBox::Ok);
        }));
        QCOMPARE(saved().palettes[0].jingles[0].tracks.size(), 1);
        undo();
        QVERIFY(saved().palettes[0].jingles[0].tracks.isEmpty());
        redo();
        QCOMPARE(saved().palettes[0].jingles[0].tracks.size(), 1);
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(hears({kRain}));
        QVERIFY(!choose(0, entry)); // not while it plays
        // The second sound follows by itself (the first lasts 8 s).
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().slotInfo(0).track == 1, 10000);
        QVERIFY(hears({kBell}));
        click(0);
        QVERIFY(hears({}));
    }

    void aRepeatedPartAndAMarkerAreSetInTheWaveformEditor()
    {
        prepareShow();
        editShow([](Library &library) { library.palettes[0].jingles[0].loop = false; });
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        auto edit = [](QDialog *dialog, QDialogButtonBox::StandardButton end) {
            auto *view = dialog->findChild<WaveformView *>();
            QTRY_VERIFY(view->duration() > 0.0); // read in the background
            for (QCheckBox *box : dialog->findChildren<QCheckBox *>())
                box->setChecked(true);
            for (QPushButton *b : dialog->findChildren<QPushButton *>()) {
                if (b->text() == QStringLiteral("Add a marker"))
                    b->click();
            }
            auto *table = dialog->findChild<QTableWidget *>();
            QCOMPARE(table->rowCount(), 1);
            qobject_cast<QDoubleSpinBox *>(table->cellWidget(0, 0))->setValue(1.0);
            auto *cue = qobject_cast<QComboBox *>(table->cellWidget(0, 2));
            cue->setCurrentIndex(2); // "None", then the two cues of the show
            emit cue->activated(2);
            answer(dialog, end);
        };
        const QStringList entry{QStringLiteral("Waveform")};
        QVERIFY(choose(0, entry, [&](QDialog *dialog) { edit(dialog, QDialogButtonBox::Cancel); }));
        QVERIFY(saved().palettes[0].jingles[0].markers.isEmpty());
        QVERIFY(!saved().palettes[0].jingles[0].hasLoopPart());
        QVERIFY(choose(0, entry, [&](QDialog *dialog) { edit(dialog, QDialogButtonBox::Ok); }));
        const Library library = saved();
        const Jingle &jingle = library.palettes[0].jingles[0];
        QVERIFY(jingle.hasLoopPart());
        QCOMPARE(jingle.markers.size(), 1);
        QCOMPARE(library.indexOfCue(jingle.markers[0].cueId), 1);
        QTRY_VERIFY(ready(0));
        click(0);
        // The marker calls the second cue, and the sound goes on far past its own length.
        QTRY_COMPARE(m_window->player().cueCursor(), 2);
        QVERIFY(hears({kRain, kDoor}));
        QTest::qWait(8500);
        QVERIFY(hears({kRain, kDoor}));
        QVERIFY(choose(0, {QStringLiteral("Finish the repeated part")}));
        QTRY_VERIFY_WITH_TIMEOUT(ready(0), 10000);
        QVERIFY(hears({kDoor}));
    }

    void preListeningToASoundWithAMarkerCallsNoCue()
    {
        m_outputs[Engine::kPreListen].device = kHeadphones;
        prepareShow();
        editShow([](Library &library) {
            library.cues[1].id = QStringLiteral("door");
            library.palettes[0].jingles[0].markers = {Marker{0.5, QStringLiteral("knock"), QStringLiteral("door")}};
        });
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        QTRY_VERIFY(m_window->player().isOutputReady(Engine::kPreListen));
        key(Qt::Key_P);
        click(0);
        QTest::qWait(1500);
        QVERIFY(hears({}));
        QVERIFY(hears({kRain}, kHeadphones));
        QCOMPARE(m_window->player().cueCursor(), 0);
    }

    // What a user really has on the disk: telephone quality, broadcast files, studio masters.
    void soundFilesOfEveryQualityPlayAtTheRightPitch()
    {
        prepareShow();
        start();
        const QList<int> rates{8000, 11025, 22050, 32000, 48000, 88200, 96000, 192000};
        QStringList files;
        for (int rate : rates) {
            files << m_home->filePath(QStringLiteral("sounds/r%1.wav").arg(rate));
            QVERIFY(test::writeSineWav(files.last(), 3.0, kBell, rate));
        }
        key(Qt::Key_PageDown); // the empty second palette, but for its first button
        drop(1, files);
        for (int i = 0; i < rates.size(); ++i) {
            QTRY_VERIFY(ready(1 + i));
            QVERIFY2(qAbs(m_window->player().slotInfo(1 + i).duration - 3.0) < 0.05,
                     qPrintable(QString::number(rates[i])));
            click(1 + i);
            QVERIFY2(hears({kBell}), qPrintable(QString::number(rates[i])));
            key(Qt::Key_Escape);
            QTRY_VERIFY(!m_window->player().isAnythingOnAir());
        }
    }

    // A damaged or unexpected file in the middle of a list must not stop the music.
    void aListWithABrokenFileGoesOnToTheNextSound()
    {
        prepareShow();
        QFile broken(m_home->filePath(QStringLiteral("sounds/broken.wav")));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("this is not a sound file");
        broken.close();
        editShow([this, &broken](Library &library) {
            Jingle &jingle = library.palettes[0].jingles[2];
            jingle.path = broken.fileName();
            jingle.tracks = {{sound(kDoor), 0.0, QString(), QString()},
                             {m_home->filePath(QStringLiteral("sounds/gone.wav")), 0.0, QString(), QString()},
                             {sound(kBell), 0.0, QString(), QString()}};
        });
        start();
        QTRY_VERIFY(ready(2));
        click(2);
        QVERIFY(hears({kDoor}));
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().slotInfo(2).track == 3, 10000);
        QVERIFY(hears({kBell}));
    }

    void theSoundCardIsUnpluggedWhileAListPlays()
    {
        prepareShow();
        editShow([this](Library &library) {
            Jingle &jingle = library.palettes[0].jingles[0];
            jingle.loop = true;
            jingle.tracks = {{sound(kDoor), 0.0, QString(), QString()}};
            jingle.crossfade = 2.0;
        });
        start();
        QTRY_VERIFY(ready(0));
        click(0);
        QVERIFY(hears({kRain}));
        QTest::qWait(5500); // in the middle of the crossfade
        QVERIFY(test::unplug(kHall));
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().deviceName() != kHall, 8000);
        QVERIFY(test::plug(kHall));
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().deviceName() == kHall && !m_window->player().audioDeviceLost(),
                                 10000);
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().slotInfo(0).track == 1, 10000);
        QTest::qWait(1800);
        QVERIFY(hears({kDoor}));
        key(Qt::Key_Escape);
        QVERIFY(hears({}));
    }

    // Lists, repeated parts, markers and cues, pressed in any order, with a card pulled out now
    // and then: whatever happens, silence comes on demand and the show still works after.
    void anEveningWithEveryKindOfButton()
    {
        m_outputs[Engine::kPreListen].device = kHeadphones;
        prepareShow();
        editShow([this](Library &library) {
            library.cues[1].id = QStringLiteral("door");
            QVector<Jingle> &jingles = library.palettes[0].jingles;
            jingles[0].markers = {Marker{0.1, QString(), QStringLiteral("door")}};
            jingles[2].path = sound(kRain);
            jingles[2].tracks = {{sound(kDoor), 0.0, QString(), QString()}, {sound(kBell), 0.0, QString(), QString()}};
            jingles[2].crossfade = 0.5;
            jingles[2].loop = true;
            jingles[3] = jingles[2];
            jingles[3].listMode = Jingle::ListMode::Random;
            jingles[4].path = sound(kBell);
            jingles[4].loopFrom = 0.1;
            jingles[4].loopTo = 0.3;
            jingles[5] = jingles[4];
            jingles[5].loopCount = 3;
            jingles[5].endSeconds = 0.5;
        });
        start();
        QTRY_VERIFY(ready(0) && ready(2) && ready(3) && ready(4));
        QRandomGenerator random(1110); // the same evening every time
        const Qt::Key keys[] = {Qt::Key_Escape, Qt::Key_Space, Qt::Key_Backspace, Qt::Key_M,
                                Qt::Key_R,      Qt::Key_H,     Qt::Key_P,         Qt::Key_F11};
        for (int action = 0; action < 500; ++action) {
            const int choice = random.bounded(18);
            if (choice < 6)
                click(choice);
            else if (choice < 14)
                key(keys[choice - 6]);
            else if (choice == 14)
                choose(random.bounded(6), {QStringLiteral("Finish the repeated part")});
            else if (choice == 15)
                choose(random.bounded(6), {QStringLiteral("Pause")});
            else if (choice == 16 && action % 5 == 0) {
                QVERIFY(test::unplug(kHall));
                QTest::qWait(random.bounded(400));
                QVERIFY(test::plug(kHall));
            } else {
                click(random.bounded(6));
            }
            QTest::qWait(random.bounded(40));
        }
        quit();
        start();
        QTRY_VERIFY(ready(0));
        QVERIFY(hears({}));
        QTRY_VERIFY_WITH_TIMEOUT(m_window->player().deviceName() == kHall, 10000);
        click(1);
        QVERIFY(hears({kDoor}));
        key(Qt::Key_Escape);
        QVERIFY(hears({}));
    }

    void anEveningOfHastyClicksAndKeys()
    {
        prepareShow();
        start();
        QTRY_VERIFY(ready(0) && ready(1));
        QRandomGenerator random(2024); // the same evening every time
        const Qt::Key keys[] = {Qt::Key_Escape, Qt::Key_Space, Qt::Key_Backspace, Qt::Key_M, Qt::Key_R,
                                Qt::Key_H, Qt::Key_PageUp, Qt::Key_PageDown};
        for (int action = 0; action < 600; ++action) {
            const int choice = random.bounded(14);
            if (choice < 5)
                click(choice);
            else if (choice == 5)
                click(Player::kFirstHotSlot);
            else
                key(keys[choice - 6]);
            QTest::qWait(random.bounded(25));
        }
        // And the program still does what it is asked.
        quit();
        prepareShow();
        start();
        QTRY_VERIFY(ready(0));
        QVERIFY(hears({}));
        key(Qt::Key_Escape);
        click(0);
        QVERIFY(hears({kRain}));
    }
};

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("OpenJinglePalette"));
    QApplication::setApplicationName(QStringLiteral("OpenJinglePalette"));
    TestScenarios test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_scenarios.moc"
