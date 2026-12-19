// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include "audio/Analyzer.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

#include <atomic>
#include <memory>

namespace ojp {

// Analyses sound files (waveform and loudness) on background threads, one at a
// time, and remembers the results for as long as the file does not change.
class AnalysisQueue : public QObject {
    Q_OBJECT
public:
    explicit AnalysisQueue(QObject *parent = nullptr);
    ~AnalysisQueue() override;

    using Result = std::shared_ptr<const Analysis>;

    // The result for a file, if already known and still valid.
    Result cached(const QString &path) const;
    // Asks for an analysis; `finished` is emitted when it is done, at once
    // (from the event loop) if the result is already cached.
    void request(const QString &path);
    // Files waiting or being analysed.
    int pending() const { return m_pending.size(); }

signals:
    void finished(const QString &path, bool ok);
    void pendingChanged(int count);

private:
    struct Entry {
        Result result;
        qint64 size = 0;
        qint64 modified = 0;
    };
    void startNext();
    void done(const QString &path, qint64 size, qint64 modified, Result result);

    QHash<QString, Entry> m_cache;
    QList<QString> m_queue;
    QSet<QString> m_pending;
    bool m_running = false;
    std::shared_ptr<std::atomic<bool>> m_cancel = std::make_shared<std::atomic<bool>>(false);
};

} // namespace ojp
