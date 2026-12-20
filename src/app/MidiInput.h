// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "model/MidiMap.h"

#include <QObject>
#include <QStringList>

#include <memory>

// RtMidi 6.1 moved its classes into a namespace, so a forward declaration of RtMidiIn would clash.
#include <RtMidi.h>

namespace ojp {

// Receives messages from one MIDI input port (controller, pad, console...).
// Messages arrive on the RtMidi thread and are forwarded to the GUI thread.
class MidiInput : public QObject {
    Q_OBJECT
public:
    explicit MidiInput(QObject *parent = nullptr);
    ~MidiInput() override;

    static QStringList ports();
    // Opens the named port; an empty name closes the input.
    bool open(const QString &portName, QString *error = nullptr);
    void close();
    QString portName() const { return m_portName; }
    bool isOpen() const { return m_input != nullptr; }

signals:
    void messageReceived(const ojp::MidiMessage &message);

private:
    static void callback(double, std::vector<unsigned char> *bytes, void *user);

    std::unique_ptr<RtMidiIn> m_input;
    QString m_portName;
};

} // namespace ojp

Q_DECLARE_METATYPE(ojp::MidiMessage)
