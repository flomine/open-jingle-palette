// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "ui/JingleButton.h"

#include <QSignalSpy>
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

private slots:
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
