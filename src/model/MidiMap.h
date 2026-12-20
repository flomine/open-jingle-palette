// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include <optional>
#include <vector>

namespace ojp {

// A decoded MIDI channel message.
struct MidiMessage {
    enum class Kind { Note, Control, Program };
    Kind kind = Kind::Note;
    int channel = 0;   // 0..15
    int number = 0;    // note, controller or program number
    int value = 0;     // velocity or controller value
    bool pressed = false; // note on / controller at or above 64

    // Parses raw bytes; returns nothing for messages that are not used.
    static std::optional<MidiMessage> parse(const std::vector<unsigned char> &bytes);
    // Readable description, for example "Note C4, channel 1".
    QString describe() const;
};

// Links MIDI notes and controllers to actions of the application.
//
// Actions are strings: "button:1".."button:120", "hot:1".."hot:12",
// "stop-all", "next-palette", "previous-palette", "auto-mix",
// "auto-repeat", "touch-play", "assign", "time-announce", and for the cue list
// "cue-go", "cue-undo", "cue-back", "cue-forward", "fade-all".
class MidiMap {
public:
    struct Binding {
        MidiMessage::Kind kind = MidiMessage::Kind::Note;
        int channel = 0;
        int number = 0;
        QString action;
    };

    // `buttonCount` is the number of "button:N" actions to list.
    static QStringList allActions(int buttonCount = 30);

    const QVector<Binding> &bindings() const { return m_bindings; }
    // Links a message to an action, replacing earlier links of either.
    void bind(const MidiMessage &message, const QString &action);
    void unbind(const QString &action);
    void clear() { m_bindings.clear(); }
    const Binding *bindingFor(const QString &action) const;
    // The action triggered by a message, or an empty string.
    QString actionFor(const MidiMessage &message) const;

    QString toJson() const;
    void fromJson(const QString &json);

    static QString describe(const Binding &binding);

private:
    QVector<Binding> m_bindings;
};

} // namespace ojp
