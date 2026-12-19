// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QString>

namespace ojp::log {

// A log file to help find the cause of a problem. Each start writes a new file,
// openjp.log, and keeps the last few runs as openjp.1.log, openjp.2.log...
// Nothing is ever sent anywhere: the user decides whether to share it.
//
// The home folder of the user is written as "~" in every line.

// Starts a new log in the folder, writes the description of the system, and sends the
// messages of Qt and FFmpeg to the log. Does nothing if there is no folder.
void start(const QString &folder);
// Writes the last line ("closed normally") and closes the file. A log that does not end
// with it belongs to a run that was cut short.
void stop();

// Useful events: devices, projects, files that cannot be read, failed measurements...
void info(const QString &text);
void warning(const QString &text);
// Everything else (every press of a button...), only written if the detailed log is on.
void detail(const QString &text);
void setDetailed(bool on);
bool detailed();

QString folder();
QString file();
// The description of the system and of the program (version, Qt, FFmpeg, ...).
QString systemInfo();
// The system information followed by the last lines of the log, to paste in a bug report.
QString diagnostic(int lines = 80);
// The text with the home folder of the user replaced by "~".
QString anonymised(const QString &text);

} // namespace ojp::log
