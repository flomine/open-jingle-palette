// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MidiInput.h"

#include <RtMidi.h>

#include <QMetaObject>

namespace ojp {

namespace {

std::unique_ptr<RtMidiIn> createInput()
{
    try {
        auto input = std::make_unique<RtMidiIn>(RtMidi::UNSPECIFIED, "Open Jingle Palette");
        // Errors are reported through exceptions only; keep the console quiet.
        input->setErrorCallback([](RtMidiError::Type, const std::string &, void *) {}, nullptr);
        return input;
    } catch (const RtMidiError &) {
        return nullptr;
    }
}

} // namespace

MidiInput::MidiInput(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<ojp::MidiMessage>();
}

MidiInput::~MidiInput()
{
    close();
}

QStringList MidiInput::ports()
{
    QStringList names;
    auto input = createInput();
    if (!input)
        return names;
    try {
        const unsigned count = input->getPortCount();
        for (unsigned i = 0; i < count; ++i)
            names << QString::fromStdString(input->getPortName(i));
    } catch (const RtMidiError &) {
    }
    return names;
}

bool MidiInput::open(const QString &portName, QString *error)
{
    close();
    if (portName.isEmpty())
        return true;
    auto input = createInput();
    if (!input) {
        if (error)
            *error = tr("MIDI is not available on this computer.");
        return false;
    }
    try {
        const unsigned count = input->getPortCount();
        for (unsigned i = 0; i < count; ++i) {
            if (QString::fromStdString(input->getPortName(i)) != portName)
                continue;
            input->openPort(i, "Open Jingle Palette");
            input->ignoreTypes(true, true, true); // no SysEx, clock or active sensing
            input->setCallback(&MidiInput::callback, this);
            m_input = std::move(input);
            m_portName = portName;
            return true;
        }
    } catch (const RtMidiError &e) {
        if (error)
            *error = QString::fromStdString(e.getMessage());
        return false;
    }
    if (error)
        *error = tr("The MIDI device “%1” is not connected.").arg(portName);
    return false;
}

void MidiInput::close()
{
    if (m_input) {
        try {
            m_input->cancelCallback();
            m_input->closePort();
        } catch (const RtMidiError &) {
        }
    }
    m_input.reset();
    m_portName.clear();
}

void MidiInput::callback(double, std::vector<unsigned char> *bytes, void *user)
{
    if (!bytes)
        return;
    const std::optional<MidiMessage> message = MidiMessage::parse(*bytes);
    if (!message)
        return;
    auto *self = static_cast<MidiInput *>(user);
    QMetaObject::invokeMethod(
        self, [self, m = *message] { emit self->messageReceived(m); }, Qt::QueuedConnection);
}

} // namespace ojp
