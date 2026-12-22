// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Backups.h"

#include <QDir>
#include <QFile>

namespace ojp {

Backups::Backups(QString folder)
    : m_folder(std::move(folder))
{
}

bool Backups::saveIfDue(const QByteArray &content, const QDateTime &now)
{
    if (m_last.isValid() && m_last.secsTo(now) < kIntervalSeconds)
        return false;
    m_last = now;
    QDir dir(m_folder);
    if (!dir.mkpath(QStringLiteral(".")))
        return false;
    QFile file(dir.filePath(QStringLiteral("autosave-%1.json").arg(now.toString(QStringLiteral("yyyyMMdd-HHmmss")))));
    const bool written = file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
    // Keep the newest ones.
    const QStringList old = dir.entryList({QStringLiteral("autosave-*.json")}, QDir::Files, QDir::Name);
    for (int i = 0; i < old.size() - kKeep; ++i)
        dir.remove(old[i]);
    return written;
}

} // namespace ojp
