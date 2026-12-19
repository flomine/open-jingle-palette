// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "AnalysisQueue.h"

#include <QFileInfo>
#include <QPointer>
#include <QThreadPool>
#include <QTimer>

namespace ojp {

AnalysisQueue::AnalysisQueue(QObject *parent)
    : QObject(parent)
{
}

AnalysisQueue::~AnalysisQueue()
{
    m_cancel->store(true);
    // The running task only holds the cancel flag and a guarded pointer to us.
    QThreadPool::globalInstance()->waitForDone(3000);
}

AnalysisQueue::Result AnalysisQueue::cached(const QString &path) const
{
    const auto it = m_cache.constFind(path);
    if (it == m_cache.constEnd())
        return {};
    const QFileInfo info(path);
    if (info.size() != it->size || info.lastModified().toSecsSinceEpoch() != it->modified)
        return {};
    return it->result;
}

void AnalysisQueue::request(const QString &path)
{
    if (path.isEmpty() || m_pending.contains(path))
        return;
    m_pending.insert(path);
    m_queue.append(path);
    emit pendingChanged(m_pending.size());
    startNext();
}

void AnalysisQueue::startNext()
{
    if (m_running || m_queue.isEmpty())
        return;
    const QString path = m_queue.takeFirst();
    if (const Result known = cached(path)) {
        QTimer::singleShot(0, this, [this, path, known] {
            m_running = false;
            m_pending.remove(path);
            emit pendingChanged(m_pending.size());
            emit finished(path, known->ok);
            startNext();
        });
        m_running = true;
        return;
    }
    m_running = true;
    const QFileInfo info(path);
    const qint64 size = info.size();
    const qint64 modified = info.lastModified().toSecsSinceEpoch();
    QPointer<AnalysisQueue> self(this);
    const auto cancel = m_cancel;
    QThreadPool::globalInstance()->start([self, cancel, path, size, modified] {
        auto result = std::make_shared<const Analysis>(analyzeFile(path.toUtf8().toStdString(), cancel.get()));
        if (cancel->load() || !self)
            return;
        QMetaObject::invokeMethod(
            self.data(), [self, path, size, modified, result] {
                if (self)
                    self->done(path, size, modified, result);
            },
            Qt::QueuedConnection);
    });
}

void AnalysisQueue::done(const QString &path, qint64 size, qint64 modified, Result result)
{
    if (result->ok)
        m_cache.insert(path, Entry{result, size, modified});
    m_running = false;
    m_pending.remove(path);
    emit pendingChanged(m_pending.size());
    emit finished(path, result->ok);
    startNext();
}

} // namespace ojp
