// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "TestUtils.h"
#include "ui/CueDialog.h"
#include "ui/CueExport.h"
#include "ui/JingleButton.h"
#include "ui/SoundListDialog.h"
#include "ui/Theme.h"
#include "ui/WaveformDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QWheelEvent>

using namespace ojp;

class TestUi : public QObject {
    Q_OBJECT
private:
    static JingleButton::View readyView()
    {
        JingleButton::View view;
        view.caption = QStringLiteral("Test");
        view.state = Player::SlotState::Ready;
        return view;
    }
    // A point inside the volume slider's track, at a fraction of its height (0 = top).
    static QPoint onTrack(const JingleButton &button, double fraction)
    {
        const double width = std::clamp((button.width() - 5.0) * 0.09, 12.0, 20.0);
        const double x = button.width() - 2.5 - width - 2.0 + width / 2.0;
        const double top = 2.5 + 3.0 + width + 3.0 + 4.0;
        const double bottom = button.height() - 2.5 - 3.0 - 4.0;
        return QPoint(static_cast<int>(x), static_cast<int>(top + fraction * (bottom - top)));
    }
    static void wheel(JingleButton &button, const QPoint &at, int delta)
    {
        QWheelEvent event(QPointF(at), QPointF(button.mapToGlobal(at)), QPoint(), QPoint(0, delta), Qt::NoButton,
                          Qt::NoModifier, Qt::NoScrollPhase, false);
        QApplication::sendEvent(&button, &event);
    }

    // A 10 s "sound" whose waveform is a steady block.
    static AnalysisQueue::Result tenSeconds()
    {
        auto analysis = std::make_shared<Analysis>();
        analysis->ok = true;
        analysis->duration = 10.0;
        const size_t buckets = static_cast<size_t>(10.0 * analysis->sampleRate / analysis->bucketFrames);
        analysis->minimum.assign(buckets, -0.5f);
        analysis->maximum.assign(buckets, 0.5f);
        return analysis;
    }

    static Library showLibrary()
    {
        Library library;
        library.palettes.append(Palette::create(QStringLiteral("Act 1")));
        library.palettes[0].jingles[0] = Jingle::fromPath(QStringLiteral("/rain.wav"));
        library.palettes[0].jingles[1] = Jingle::fromPath(QStringLiteral("/door.wav"));
        library.ensureUid(library.palettes[0].id, 0);
        return library;
    }

private slots:
    void theSoundsOfAButtonAreEdited()
    {
        Jingle jingle = Jingle::fromPath(QStringLiteral("/a.wav"));
        jingle.startSeconds = 1.0;
        SoundListDialog dialog(jingle);
        auto *list = dialog.findChild<QListWidget *>();
        QVERIFY(dialog.result() == jingle);
        dialog.addFiles({QStringLiteral("/b.wav"), QStringLiteral("/c.wav")});
        QCOMPARE(list->count(), 3);
        QVERIFY(dialog.result().isPlaylist());
        QCOMPARE(dialog.result().startSeconds, 1.0);
        QVERIFY(!dialog.grab().isNull());
        auto click = [&](const QString &text) {
            for (QPushButton *button : dialog.findChildren<QPushButton *>()) {
                if (button->text() == text)
                    button->click();
            }
        };
        list->setCurrentRow(0);
        click(QStringLiteral("Move down"));
        dialog.findChild<QComboBox *>()->setCurrentIndex(1);
        const Jingle moved = dialog.result();
        QCOMPARE(moved.paths(), (QStringList{QStringLiteral("/b.wav"), QStringLiteral("/a.wav"), QStringLiteral("/c.wav")}));
        QCOMPARE(moved.startSeconds, 0.0); // it belonged to the other sound
        QCOMPARE(moved.listMode, Jingle::ListMode::Random);
        click(QStringLiteral("Remove"));
        click(QStringLiteral("Remove"));
        click(QStringLiteral("Remove")); // one always stays
        QCOMPARE(list->count(), 1);
        QVERIFY(!dialog.result().hasList());
    }

    void cueListExportsToHtmlAndPdf()
    {
        Library library = showLibrary();
        Cue cue;
        cue.number = QStringLiteral("Q12");
        cue.title = QStringLiteral("The <postman> enters");
        cue.note = QStringLiteral("Wait\nfor the line");
        CueStep step;
        step.uid = library.palettes[0].jingles[0].uid;
        step.delay = 2.0;
        cue.steps = {step};
        library.cues = {cue};
        const QString html = cueListHtml(library, QStringLiteral("My show"));
        QVERIFY(html.contains(QStringLiteral("Q12")));
        QVERIFY(html.contains(QStringLiteral("The &lt;postman&gt; enters"))); // escaped
        QVERIFY(html.contains(QStringLiteral("rain")));
        QVERIFY(html.contains(QStringLiteral("Wait<br>for the line")));

        QTemporaryDir dir;
        const QString pdf = dir.filePath(QStringLiteral("cues.pdf"));
        QVERIFY(exportCueListPdf(library, QStringLiteral("My show"), pdf));
        QFile file(pdf);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.read(5).startsWith("%PDF"));
    }

    void cueDialogReturnsWhatWasLoaded()
    {
        Library library = showLibrary();
        Cue cue;
        cue.number = QStringLiteral("3A");
        cue.title = QStringLiteral("Rain");
        cue.script = QStringLiteral("p. 4");
        cue.note = QStringLiteral("soft");
        CueStep step;
        step.uid = library.palettes[0].jingles[0].uid;
        step.action = GroupAction::FadeTo;
        step.gainDb = -9.0;
        step.fade = 2.0;
        step.delay = 1.0;
        cue.steps = {step};
        cue.follow = CueFollow::AfterEnd;
        cue.followDelay = 1.5;
        CueDialog dialog(library, cue);
        QCOMPARE(dialog.result(), cue);

        // A button without identity gets one when it is chosen.
        Cue empty;
        CueDialog second(library, empty);
        QVERIFY(second.result().steps.isEmpty());
    }

    void waveformMarkersMoveAndStayConsistent()
    {
        WaveformView view;
        view.resize(1000, 200);
        view.setAnalysis(tenSeconds());
        view.setJingle(Jingle::fromPath(QStringLiteral("/a.wav")));
        QSignalSpy edited(&view, &WaveformView::jingleEdited);
        using H = WaveformView::Handle;

        QCOMPARE(view.duration(), 10.0);
        QCOMPARE(view.timeAt(500.0), 5.0);
        QCOMPARE(view.xAt(2.0), 200.0);

        view.moveHandle(H::Start, 2.0);
        QCOMPARE(view.jingle().startSeconds, 2.0);
        view.moveHandle(H::End, 8.0);
        QCOMPARE(view.jingle().endSeconds, 8.0);
        // The end cannot go before the start, and at the end of the file it means "to the end".
        view.moveHandle(H::End, 1.0);
        QVERIFY(view.jingle().endSeconds > 2.0);
        view.moveHandle(H::End, 12.0);
        QCOMPARE(view.jingle().endSeconds, 0.0);
        view.moveHandle(H::Start, 9.99);
        QVERIFY(view.jingle().startSeconds < 10.0 - 0.04);

        view.moveHandle(H::Start, 2.0);
        view.moveHandle(H::Offset, 3.0); // measured from the start position
        QCOMPARE(view.jingle().offsetSeconds, 1.0);
        view.moveHandle(H::FadeIn, 2.5);
        QCOMPARE(view.jingle().effects.fadeIn, 0.5);
        view.moveHandle(H::FadeOut, 9.0);
        QCOMPARE(view.jingle().effects.fadeOut, 1.0);
        view.moveHandle(H::FadeIn, 0.0); // before the start: no fade
        QCOMPARE(view.jingle().effects.fadeIn, 0.0);
        QVERIFY(edited.count() > 0);
    }

    void waveformRepeatMarkersStayInOrder()
    {
        WaveformView view;
        view.resize(800, 200);
        view.setAnalysis(tenSeconds());
        Jingle jingle = Jingle::fromPath(QStringLiteral("/a.wav"));
        view.setJingle(jingle);
        QCOMPARE(view.handleAt(QPoint(320, 150)), WaveformView::Handle::None);
        jingle.loopFrom = 4.0;
        jingle.loopTo = 6.0;
        view.setJingle(jingle);
        QCOMPARE(view.handleAt(QPoint(320, 150)), WaveformView::Handle::LoopFrom);
        QCOMPARE(view.handleAt(QPoint(480, 150)), WaveformView::Handle::LoopTo);
        view.moveHandle(WaveformView::Handle::LoopFrom, 9.0); // stops just before the other one
        QCOMPARE(view.jingle().loopFrom, 5.9);
        view.moveHandle(WaveformView::Handle::LoopTo, 20.0); // not past the end
        QCOMPARE(view.jingle().loopTo, 10.0);
    }

    void waveformMouseAndZoom()
    {
        WaveformView view;
        view.resize(1000, 200);
        view.setAnalysis(tenSeconds());
        Jingle jingle = Jingle::fromPath(QStringLiteral("/a.wav"));
        jingle.startSeconds = 2.0;
        jingle.endSeconds = 8.0;
        view.setJingle(jingle);
        using H = WaveformView::Handle;

        QCOMPARE(view.handleAt(QPoint(203, 150)), H::Start);
        QCOMPARE(view.handleAt(QPoint(798, 150)), H::End);
        QCOMPARE(view.handleAt(QPoint(500, 150)), H::None);
        // Dragging a marker with the mouse.
        QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(200, 150));
        QTest::mouseMove(&view, QPoint(300, 150));
        QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(300, 150));
        QCOMPARE(view.jingle().startSeconds, 3.0);

        // Zoom keeps the point under the mouse, and the view stays inside the sound.
        view.zoom(0.5, 5.0);
        QCOMPARE(view.viewLength(), 5.0);
        QCOMPARE(view.viewStart(), 2.5);
        view.setView(-3.0, 5.0);
        QCOMPARE(view.viewStart(), 0.0);
        view.setView(9.0, 5.0);
        QCOMPARE(view.viewStart(), 5.0);
        view.zoomToFit();
        QCOMPARE(view.viewLength(), 10.0);
        view.zoomToRegion();
        QVERIFY(view.viewLength() < 10.0 && view.viewStart() < 3.0);
    }

    void waveformDialogLoadsASoundPaintsAndCancelsCleanly()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString file = dir.filePath(QStringLiteral("a.wav"));
        QVERIFY(test::writeSineWav(file, 3.0));
        Jingle jingle = Jingle::fromPath(file);
        jingle.startSeconds = 0.5;
        jingle.effects.fadeIn = 0.4;
        jingle.offsetSeconds = 0.2;

        AnalysisQueue analysis;
        QList<Jingle> previews;
        WaveformDialog dialog(jingle, analysis, [&](const Jingle &j) { previews.append(j); }, {}, [] { return 1.0; });
        dialog.show();
        QVERIFY(QTest::qWaitFor([&] { return analysis.cached(file) != nullptr; }, 10000));
        QTest::qWait(100); // lets the dialog take the result
        QVERIFY(!dialog.grab().isNull());

        auto *view = dialog.findChild<WaveformView *>();
        QVERIFY(view);
        QVERIFY(std::abs(view->duration() - 3.0) < 0.05);
        view->moveHandle(WaveformView::Handle::End, 2.0);
        QCOMPARE(previews.size(), 1); // heard at once
        QCOMPARE(dialog.jingle().endSeconds, 2.0);

        dialog.reject();
        QCOMPARE(previews.size(), 2);
        QCOMPARE(previews.last().endSeconds, 0.0); // the original values are back
        QCOMPARE(dialog.result(), static_cast<int>(QDialog::Rejected));
    }

    void waveformDialogAddsMarkersAndARepeatedPart()
    {
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("a.wav"));
        QVERIFY(test::writeSineWav(file, 3.0));
        AnalysisQueue analysis;
        const CueChoices cues = {{QStringLiteral("id1"), QStringLiteral("Q1 — One")},
                                 {QStringLiteral("id2"), QStringLiteral("Q2 — Two")}};
        double playing = 2.0;
        WaveformDialog dialog(Jingle::fromPath(file), analysis, {}, {}, [&] { return playing; }, cues);
        dialog.show();
        auto *view = dialog.findChild<WaveformView *>();
        QTRY_VERIFY(view->duration() > 2.9);
        auto button = [&](const QString &text) {
            for (QPushButton *b : dialog.findChildren<QPushButton *>()) {
                if (b->text() == text)
                    return b;
            }
            return static_cast<QPushButton *>(nullptr);
        };
        button(QStringLiteral("Add a marker"))->click();
        playing = 1.0;
        button(QStringLiteral("Add a marker"))->click();
        QCOMPARE(dialog.jingle().markers.size(), 2);
        QCOMPARE(dialog.jingle().markers[0].seconds, 1.0); // in order of time
        auto *table = dialog.findChild<QTableWidget *>();
        auto *cue = qobject_cast<QComboBox *>(table->cellWidget(1, 2));
        cue->setCurrentIndex(2);
        emit cue->activated(2);
        QCOMPARE(dialog.jingle().markers[1].cueId, QStringLiteral("id2"));
        // Dragged past the other one: they change places, each with its cue.
        const int y = 150 < view->height() ? 100 : view->height() / 2;
        const QPoint from(static_cast<int>(view->xAt(2.0)), y);
        const QPoint to(static_cast<int>(view->xAt(0.5)), y);
        QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, from);
        QTest::mouseMove(view, to);
        QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, to);
        QCOMPARE(dialog.jingle().markers[0].cueId, QStringLiteral("id2"));
        QCOMPARE(qobject_cast<QComboBox *>(table->cellWidget(0, 2))->currentIndex(), 2);
        table->setCurrentCell(0, 0);
        button(QStringLiteral("Remove"))->click();
        QCOMPARE(dialog.jingle().markers.size(), 1);

        auto *repeat = dialog.findChild<QCheckBox *>();
        repeat->setChecked(true);
        QCOMPARE(dialog.jingle().loopFrom, 1.0);
        QCOMPARE(dialog.jingle().loopTo, 2.0);
        dialog.grab(); // painting them does not crash
        repeat->setChecked(false);
        QVERIFY(!dialog.jingle().hasLoopPart());
    }

    void sliderIsLockedAtFirstAndIgnoresMouseAndWheel()
    {
        JingleButton button(0);
        button.resize(200, 100);
        button.setView(readyView());
        QSignalSpy gain(&button, &JingleButton::gainEdited);
        QSignalSpy pressed(&button, &JingleButton::pressed);
        QVERIFY(button.sliderLocked());

        // A press on a locked slider plays the button, like anywhere else.
        QTest::mouseClick(&button, Qt::LeftButton, Qt::NoModifier, onTrack(button, 0.5));
        QCOMPARE(pressed.count(), 1);
        wheel(button, onTrack(button, 0.5), 120);
        QCOMPARE(gain.count(), 0);
    }

    void rightClickUnlocksThenTheSliderWorks()
    {
        JingleButton button(0);
        button.resize(200, 100);
        button.setView(readyView());
        QSignalSpy gain(&button, &JingleButton::gainEdited);
        QSignalSpy pressed(&button, &JingleButton::pressed);
        QSignalSpy menu(&button, &JingleButton::contextMenuRequested);

        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QVERIFY(!button.sliderLocked());
        QCOMPARE(menu.count(), 0); // it only locks/unlocks

        QTest::mouseClick(&button, Qt::LeftButton, Qt::NoModifier, onTrack(button, 0.0));
        QCOMPARE(pressed.count(), 0); // the slider took the click
        QCOMPARE(gain.count(), 1);
        QVERIFY(gain.last().at(1).toDouble() > 8.0); // top of the track: near the maximum
        QTest::mouseClick(&button, Qt::LeftButton, Qt::NoModifier, onTrack(button, 1.0));
        QVERIFY(gain.last().at(1).toDouble() < JingleButton::kSliderMinDb + 1.0);

        // The wheel moves it by half a decibel per notch.
        JingleButton::View view = readyView();
        view.gainDb = -3.0;
        button.setView(view);
        wheel(button, onTrack(button, 0.5), 120);
        QCOMPARE(gain.last().at(1).toDouble(), -2.5);

        // Right-click again locks it.
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QVERIFY(button.sliderLocked());
        const int before = gain.count();
        wheel(button, onTrack(button, 0.5), 120);
        QCOMPARE(gain.count(), before);
    }

    void inkIsReadableOnEveryButtonColour()
    {
        // The ten colours of the menu, the states of a button and the two schemes.
        QList<QColor> fills;
        for (const char *name : {"#c62828", "#ef6c00", "#f9a825", "#2e7d32", "#00838f", "#1565c0", "#6a1b9a", "#ad1457",
                                 "#6d4c41", "#cfd8dc"})
            fills << QColor(QString::fromLatin1(name));
        fills << theme::kButtonReady << theme::kButtonPlaying << theme::kButtonPaused << theme::kButtonFading
              << QColor(Qt::black) << QColor(Qt::white) << QColor(0x77, 0x77, 0x77);
        for (const QColor &fill : fills) {
            const QColor ink = theme::prefersDarkInk(fill) ? theme::kInkDark : QColor(0xe8, 0xea, 0xed);
            QVERIFY2(theme::contrastRatio(ink, fill) >= 3.5, qPrintable(fill.name()));
        }
    }

    void iconIndicatorsReplaceTheLetters()
    {
        JingleButton button(0);
        button.resize(200, 100);
        JingleButton::View view = readyView();
        view.loop = true;
        view.noStop = true;
        view.effects = true;
        view.mode = PlayMode::AutoRepeat;
        view.modeBadge = QStringLiteral("REP");
        button.setView(view);
        const QImage letters = button.grab().toImage();
        JingleButton::Appearance appearance;
        appearance.iconBadges = true;
        button.setAppearance(appearance);
        const QImage icons = button.grab().toImage();
        QVERIFY(letters != icons);
        // The icons sit on dark discs: some pixels of the corner are close to black.
        bool disc = false;
        for (int y = 0; y < 24 && !disc; ++y)
            for (int x = 120; x < 196; ++x)
                if (qGray(icons.pixel(x, y)) < 35) {
                    disc = true;
                    break;
                }
        QVERIFY(disc);
        // Switching back restores the letters.
        appearance.iconBadges = false;
        button.setAppearance(appearance);
        QCOMPARE(button.grab().toImage(), letters);
    }

    void aSoundThatDucksIsMarkedWhateverTheStyleOfIndicators()
    {
        JingleButton button(0);
        button.resize(200, 100);
        JingleButton::View view = readyView();
        button.setView(view);
        const QImage plainLetters = button.grab().toImage();
        JingleButton::Appearance appearance;
        appearance.iconBadges = true;
        button.setAppearance(appearance);
        const QImage plainIcons = button.grab().toImage();
        view.duck = true;
        button.setView(view);
        QVERIFY(button.grab().toImage() != plainIcons);
        appearance.iconBadges = false;
        button.setAppearance(appearance);
        QVERIFY(button.grab().toImage() != plainLetters);
    }

    void showModeKeepsTheSliderLocked()
    {
        JingleButton button(0);
        button.resize(200, 100);
        button.setView(readyView());
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QVERIFY(!button.sliderLocked());
        button.setEditingLocked(true); // show mode locks it again
        QVERIFY(button.sliderLocked());
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QVERIFY(button.sliderLocked()); // and cannot be unlocked
        button.setEditingLocked(false);
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QVERIFY(!button.sliderLocked());
    }

    void emptyButtonsAndTheSettingHaveNoSlider()
    {
        JingleButton button(0);
        button.resize(200, 100);
        QSignalSpy menu(&button, &JingleButton::contextMenuRequested);
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QCOMPARE(menu.count(), 1); // no slider on an empty button: the usual menu
        QVERIFY(button.sliderLocked());

        button.setView(readyView());
        JingleButton::Appearance appearance;
        appearance.volumeSlider = false;
        button.setAppearance(appearance);
        QTest::mouseClick(&button, Qt::RightButton, Qt::NoModifier, onTrack(button, 0.5));
        QCOMPARE(menu.count(), 2);
        QVERIFY(button.sliderLocked());
    }
};

QTEST_MAIN(TestUi)
#include "tst_ui.moc"
