// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QDateTime>
#include <QByteArray>
#include <QString>

namespace ojp {

// Dated copies of the palettes, kept in a folder while the show is edited, so that an earlier
// state can be brought back with Import. Only the newest copies are kept.
class Backups {
public:
    static constexpr int kKeep = 40;
    static constexpr int kIntervalSeconds = 300;

    explicit Backups(QString folder);

    // Writes `content` as a new copy unless the last one is less than five minutes old.
    // Returns true when a copy was written.
    bool saveIfDue(const QByteArray &content, const QDateTime &now = QDateTime::currentDateTime());

    const QString &folder() const { return m_folder; }

private:
    QString m_folder;
    QDateTime m_last;
};

} // namespace ojp
