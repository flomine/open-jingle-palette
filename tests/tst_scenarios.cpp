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

#include <QApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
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
