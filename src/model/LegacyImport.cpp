// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "LegacyImport.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QStringDecoder>

#include <algorithm>
#include <cmath>

namespace ojp {

namespace {

QString decodeText(const QByteArray &data)
{
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    QString text = utf8(data);
    if (!utf8.hasError())
        return text;
    // Old Windows files are usually in the ANSI code page.
    QStringDecoder ansi("windows-1252");
    if (ansi.isValid())
        return ansi(data);
    return QString::fromLatin1(data);
}

bool isWindowsAbsolute(const QString &path)
{
    static const QRegularExpression drive(QStringLiteral("^[A-Za-z]:[\\\\/]"));
    return drive.match(path).hasMatch() || path.startsWith(QLatin1String("\\\\"));
}

// Finds `relative` under `baseDir`, matching each component without regard
// to letter case. Returns an empty string if nothing matches.
QString findCaseInsensitive(const QString &baseDir, const QString &relative)
{
    QString current = baseDir;
    const QStringList parts = relative.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (int i = 0; i < parts.size(); ++i) {
        const QString &part = parts[i];
        if (part == QLatin1String("."))
            continue;
        if (part == QLatin1String("..")) {
            current = QFileInfo(current).absolutePath();
            continue;
        }
        // Always take the name as written on disk, even on file systems that
        // ignore letter case (Windows), so that paths are stable.
        const bool last = i == parts.size() - 1;
        const QStringList entries =
            QDir(current).entryList(last ? (QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)
                                         : (QDir::Dirs | QDir::NoDotAndDotDot));
        auto it = std::find(entries.begin(), entries.end(), part);
        if (it == entries.end())
            it = std::find_if(entries.begin(), entries.end(),
                              [&](const QString &e) { return e.compare(part, Qt::CaseInsensitive) == 0; });
        if (it == entries.end())
            return {};
        current = QDir(current).filePath(*it);
    }
    return QFileInfo(current).isFile() ? QDir::cleanPath(current) : QString();
}

} // namespace

QString resolveLegacyPath(const QString &rawPath, const QString &baseDir)
{
    const QString trimmed = rawPath.trimmed();
    if (trimmed.isEmpty() || trimmed.contains(QLatin1String("://")))
        return trimmed;

    QString normalized = trimmed;
    normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));

    if (isWindowsAbsolute(trimmed)) {
#ifdef Q_OS_WIN
        if (QFileInfo::exists(normalized))
            return QDir::cleanPath(normalized);
#endif
        // The folder probably moved: look for the file next to the INI file.
        const QString fileName = normalized.section(QLatin1Char('/'), -1);
        const QString found = findCaseInsensitive(baseDir, fileName);
        if (!found.isEmpty())
            return found;
        // Keep the original path so that the user sees what is missing.
        return QDir::cleanPath(normalized);
    }

    if (QDir::isAbsolutePath(normalized))
        return QDir::cleanPath(normalized);

    const QString found = findCaseInsensitive(baseDir, normalized);
    if (!found.isEmpty())
        return found;
    return QDir::cleanPath(QDir(baseDir).filePath(normalized));
}

LegacyImportResult importLegacyPalettes(const QString &iniFileName)
{
    LegacyImportResult result;
    QFile file(iniFileName);
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = file.errorString();
        return result;
    }
    const QString text = decodeText(file.readAll());
    const QString baseDir = QFileInfo(iniFileName).absolutePath();

    // Keep sections in file order.
    QStringList order;
    QMap<QString, QMap<QString, QString>> sections;
    QString section;
    const QStringList lines = text.split(QRegularExpression(QStringLiteral("\r\n|\n|\r")));
    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char(';')) || line.startsWith(QLatin1Char('#')))
            continue;
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            section = line.mid(1, line.size() - 2).trimmed();
            if (!sections.contains(section))
                order.append(section);
            sections[section];
            continue;
        }
        const int equal = line.indexOf(QLatin1Char('='));
        if (equal <= 0 || section.isEmpty())
            continue;
        sections[section].insert(line.left(equal).trimmed().toLower(), line.mid(equal + 1).trimmed());
    }

    Library unique;
    for (const QString &name : order) {
        const auto &keys = sections[name];
        Palette palette = Palette::create(unique.uniqueName(name));
        bool any = false;
        for (int i = 0; i < palette.size(); ++i) {
            const QString raw = keys.value(QStringLiteral("path_%1").arg(i));
            if (raw.isEmpty())
                continue;
            Jingle &jingle = palette.jingles[i];
            jingle.path = resolveLegacyPath(raw, baseDir);
            bool ok = false;
            const int volume = keys.value(QStringLiteral("volm_%1").arg(i)).toInt(&ok);
            if (ok)
                jingle.gainDb = std::round(dbFromGain(std::clamp(volume, 0, 100) / 100.0) * 10.0) / 10.0;
            jingle.loop = keys.value(QStringLiteral("loop_%1").arg(i)).toInt() != 0;
            ++result.jingleCount;
            if (!jingle.path.contains(QLatin1String("://")) && !QFileInfo::exists(jingle.path))
                ++result.missingCount;
            any = true;
        }
        if (!any && keys.isEmpty())
            continue;
        unique.palettes.append(palette);
    }
    result.palettes = unique.palettes;
    if (result.palettes.isEmpty())
        result.error = QStringLiteral("No palette was found in this file.");
    return result;
}

} // namespace ojp
