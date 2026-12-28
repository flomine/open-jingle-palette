// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Collect.h"

#include "Relink.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>

namespace ojp {

int CollectPlan::copyCount() const
{
    int count = 0;
    for (const Item &item : items)
        count += item.needsCopy ? 1 : 0;
    return count;
}

CollectPlan planCollect(const Project &project, const QString &folder)
{
    CollectPlan plan;
    plan.folder = QDir::cleanPath(folder);
    const QDir destination(plan.folder);

    // Every file once, in the order of the buttons.
    QStringList sources;
    QSet<QString> seen;
    auto visit = [&](const QString &path) {
        if (path.isEmpty() || path.contains(QLatin1String("://")) || seen.contains(path))
            return;
        seen.insert(path);
        if (QFileInfo(path).isFile())
            sources.append(path);
        else
            plan.missing.append(path);
    };
    auto visitAll = [&](const Jingle &jingle) {
        for (const QString &path : jingle.paths())
            visit(path);
    };
    for (const Palette &palette : project.library.palettes) {
        for (const Jingle &jingle : palette.jingles)
            visitAll(jingle);
    }
    for (const Jingle &jingle : project.library.hot.jingles)
        visitAll(jingle);

    QSet<QString> taken; // target names already planned (lower case: some file systems ignore the case)
    for (const QString &source : std::as_const(sources)) {
        CollectPlan::Item item;
        item.source = source;
        item.size = QFileInfo(source).size();
        const QFileInfo info(source);
        if (QDir::cleanPath(info.absolutePath()) == plan.folder) {
            // Already in the folder.
            item.target = source;
            item.needsCopy = false;
            taken.insert(info.fileName().toLower());
            plan.items.append(item);
            continue;
        }
        const QString base = info.completeBaseName();
        const QString suffix = info.suffix().isEmpty() ? QString() : QLatin1Char('.') + info.suffix();
        QString name = info.fileName();
        const QString sourcePrint = Project::fingerprint(source);
        for (int n = 2;; ++n) {
            const QString candidate = destination.filePath(name);
            const bool clash = taken.contains(name.toLower());
            if (!clash && !QFileInfo::exists(candidate)) {
                item.target = candidate;
                break;
            }
            // A file with the same content is already there: use it instead of copying again.
            if (!clash && QFileInfo(candidate).isFile() && Project::fingerprint(candidate) == sourcePrint) {
                item.target = candidate;
                item.needsCopy = false;
                break;
            }
            name = QStringLiteral("%1 (%2)%3").arg(base).arg(n).arg(suffix);
        }
        taken.insert(QFileInfo(item.target).fileName().toLower());
        if (item.needsCopy)
            plan.bytesToCopy += item.size;
        plan.items.append(item);
    }
    return plan;
}

CollectResult runCollect(const CollectPlan &plan, const std::function<bool(int, int)> &progress)
{
    CollectResult result;
    QDir().mkpath(plan.folder);
    const int total = plan.copyCount();
    int done = 0;
    for (const CollectPlan::Item &item : plan.items) {
        if (!item.needsCopy)
            continue;
        if (progress && !progress(done, total)) {
            result.cancelled = true;
            return result;
        }
        // Never overwrite: QFile::copy refuses when the target exists.
        if (QFile::copy(item.source, item.target))
            ++result.copied;
        else
            result.errors.append(item.source);
        ++done;
    }
    if (progress)
        progress(total, total);
    return result;
}

int applyCollect(Project &project, const CollectPlan &plan)
{
    QHash<QString, QString> changes;
    for (const CollectPlan::Item &item : plan.items) {
        if (item.source != item.target)
            changes.insert(item.source, item.target);
    }
    const int count = applyRelinks(project, changes);
    project.soundRoot = plan.folder;
    return count;
}

} // namespace ojp
