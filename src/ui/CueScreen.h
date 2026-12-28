// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

class QPushButton;

namespace ojp {

// The cue list in large type, over the whole window: what plays, the next cue with the line it
// waits for and its notes, and the cues after it. Readable from a step back, in the dark.
class CueScreen : public QWidget {
    Q_OBJECT
public:
    struct View {
        QString now;       // the cue played last
        QString sound;     // the sound being counted down, and its time left
        QString countdown;
        bool warning = false; // the sound is about to end
        QString clock;
        QString next;      // the cue GO fires, with its number
        QString line;      // the line it waits for
        QString note;
        QString script;
        QString follow;    // it starts by itself
        QStringList after; // the cues that come next
        QString message;   // from the status bar
        bool canGo = false;
        bool operator==(const View &o) const
        {
            return now == o.now && sound == o.sound && countdown == o.countdown && warning == o.warning
                   && clock == o.clock && next == o.next && line == o.line && note == o.note && script == o.script
                   && follow == o.follow && after == o.after && message == o.message && canGo == o.canGo;
        }
    };

    explicit CueScreen(QWidget *parent = nullptr);
    void setView(const View &view);
    const View &view() const { return m_view; }

signals:
    void goPressed();
    void closed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    View m_view;
    QPushButton *m_go = nullptr;
    QPushButton *m_close = nullptr;
};

} // namespace ojp
