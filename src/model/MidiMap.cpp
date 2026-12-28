// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "MidiMap.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace ojp {

namespace {

QString kindName(MidiMessage::Kind kind)
{
    switch (kind) {
    case MidiMessage::Kind::Control:
        return QStringLiteral("cc");
    case MidiMessage::Kind::Program:
        return QStringLiteral("program");
    case MidiMessage::Kind::Note:
        break;
    }
    return QStringLiteral("note");
}

QString noteName(int note)
{
    static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return QStringLiteral("%1%2").arg(QLatin1String(names[note % 12])).arg(note / 12 - 1);
}

QString describeParts(MidiMessage::Kind kind, int channel, int number)
{
    const char *context = "ojp::MidiMap";
    QString what;
    switch (kind) {
    case MidiMessage::Kind::Note:
        what = QCoreApplication::translate(context, "Note %1").arg(noteName(number));
        break;
    case MidiMessage::Kind::Control:
        what = QCoreApplication::translate(context, "Controller %1").arg(number);
        break;
    case MidiMessage::Kind::Program:
        what = QCoreApplication::translate(context, "Program %1").arg(number + 1);
        break;
    }
    return QCoreApplication::translate(context, "%1, channel %2").arg(what).arg(channel + 1);
}

} // namespace

std::optional<MidiMessage> MidiMessage::parse(const std::vector<unsigned char> &bytes)
{
    if (bytes.empty() || bytes[0] < 0x80 || bytes[0] >= 0xF0)
        return std::nullopt;
    MidiMessage message;
    const int status = bytes[0] & 0xF0;
    message.channel = bytes[0] & 0x0F;
    const int data1 = bytes.size() > 1 ? bytes[1] & 0x7F : 0;
    const int data2 = bytes.size() > 2 ? bytes[2] & 0x7F : 0;
    switch (status) {
    case 0x90: // note on; velocity 0 means note off
        message.kind = Kind::Note;
        message.number = data1;
        message.value = data2;
        message.pressed = data2 > 0;
        return message;
    case 0x80:
        message.kind = Kind::Note;
        message.number = data1;
        message.pressed = false;
        return message;
    case 0xB0:
        message.kind = Kind::Control;
        message.number = data1;
        message.value = data2;
        message.pressed = data2 >= 64;
        return message;
    case 0xC0:
        message.kind = Kind::Program;
        message.number = data1;
        message.pressed = true;
        return message;
    default:
        return std::nullopt;
    }
}

QString MidiMessage::describe() const
{
    return describeParts(kind, channel, number);
}

QStringList MidiMap::allActions(int buttonCount)
{
    QStringList actions;
    for (int i = 1; i <= buttonCount; ++i)
        actions << QStringLiteral("button:%1").arg(i);
    for (int i = 1; i <= 12; ++i)
        actions << QStringLiteral("hot:%1").arg(i);
    actions << QStringLiteral("stop-all") << QStringLiteral("next-palette") << QStringLiteral("previous-palette")
            << QStringLiteral("auto-mix") << QStringLiteral("auto-repeat") << QStringLiteral("touch-play")
            << QStringLiteral("assign") << QStringLiteral("time-announce") << QStringLiteral("cue-go") << QStringLiteral("cue-undo") << QStringLiteral("cue-back")
            << QStringLiteral("cue-forward") << QStringLiteral("fade-all")
            << QStringLiteral("player-pause");
    return actions;
}

void MidiMap::bind(const MidiMessage &message, const QString &action)
{
    m_bindings.erase(std::remove_if(m_bindings.begin(), m_bindings.end(),
                                    [&](const Binding &b) {
                                        return b.action == action
                                               || (b.kind == message.kind && b.channel == message.channel
                                                   && b.number == message.number);
                                    }),
                     m_bindings.end());
    m_bindings.append({message.kind, message.channel, message.number, action});
}

void MidiMap::unbind(const QString &action)
{
    m_bindings.erase(std::remove_if(m_bindings.begin(), m_bindings.end(),
                                    [&](const Binding &b) { return b.action == action; }),
                     m_bindings.end());
}

const MidiMap::Binding *MidiMap::bindingFor(const QString &action) const
{
    for (const Binding &binding : m_bindings) {
        if (binding.action == action)
            return &binding;
    }
    return nullptr;
}

QString MidiMap::actionFor(const MidiMessage &message) const
{
    for (const Binding &binding : m_bindings) {
        if (binding.kind == message.kind && binding.channel == message.channel && binding.number == message.number)
            return binding.action;
    }
    return {};
}

QString MidiMap::toJson() const
{
    QJsonArray list;
    for (const Binding &binding : m_bindings) {
        QJsonObject object;
        object.insert(QStringLiteral("type"), kindName(binding.kind));
        object.insert(QStringLiteral("channel"), binding.channel + 1);
        object.insert(QStringLiteral("number"), binding.number);
        object.insert(QStringLiteral("action"), binding.action);
        list.append(object);
    }
    return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
}

void MidiMap::fromJson(const QString &json)
{
    m_bindings.clear();
    const QJsonArray list = QJsonDocument::fromJson(json.toUtf8()).array();
    const QStringList known = allActions(120); // the largest palette
    for (const QJsonValue &value : list) {
        const QJsonObject object = value.toObject();
        Binding binding;
        const QString type = object.value(QStringLiteral("type")).toString();
        binding.kind = type == QLatin1String("cc")        ? MidiMessage::Kind::Control
                       : type == QLatin1String("program") ? MidiMessage::Kind::Program
                                                          : MidiMessage::Kind::Note;
        binding.channel = std::clamp(object.value(QStringLiteral("channel")).toInt(1) - 1, 0, 15);
        binding.number = std::clamp(object.value(QStringLiteral("number")).toInt(), 0, 127);
        binding.action = object.value(QStringLiteral("action")).toString();
        if (known.contains(binding.action))
            m_bindings.append(binding);
    }
}

QString MidiMap::describe(const Binding &binding)
{
    return describeParts(binding.kind, binding.channel, binding.number);
}

} // namespace ojp
