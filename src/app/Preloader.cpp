// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "Preloader.h"

#include "audio/PcmCache.h"

#include <QPointer>
#include <QThreadPool>

namespace ojp {

Preloader::Preloader(QObject *parent)
    : QObject(parent)
{
}

Preloader::~Preloader()
{
    m_cancel->store(true);
    QThreadPool::globalInstance()->waitForDone(5000);
}

void Preloader::start(const QStringList &paths, int sampleRate)
{
    {
        QMutexLocker lock(&m_mutex);
        m_pending = paths;
        m_sampleRate = sampleRate;
    }
    m_generation.fetch_add(1); // a pass in progress starts again with the new list
    if (m_running)
        return;
    m_running = true;
    QPointer<Preloader> self(this);
    const auto cancel = m_cancel;
    QThreadPool::globalInstance()->start([self, cancel] {
        if (self && !cancel->load())
            self->work();
    });
}

void Preloader::work()
{
    const auto cancel = m_cancel;
    int loaded = 0;
    QStringList skipped;
    for (;;) {
        QStringList list;
        int rate;
        {
            QMutexLocker lock(&m_mutex);
            list = m_pending;
            m_pending.clear();
            rate = m_sampleRate;
        }
        if (list.isEmpty())
            break;
        const int generation = m_generation.load();
        const int total = static_cast<int>(list.size());
        int done = 0;
        for (const QString &path : std::as_const(list)) {
            if (cancel->load())
                return;
            if (m_generation.load() != generation)
                break; // a newer list was given
            std::string reason;
            const bool fresh = !PcmCache::instance().contains(path.toUtf8().toStdString(), rate);
            if (PcmCache::instance().load(path.toUtf8().toStdString(), rate, &reason, cancel.get())) {
                ++loaded;
                if (fresh)
                    QMetaObject::invokeMethod(this, [this, path] { emit fileLoaded(path); }, Qt::QueuedConnection);
            } else {
                skipped << path + QStringLiteral(" — ") + QString::fromStdString(reason);
            }
            ++done;
            QMetaObject::invokeMethod(this, [this, done, total] { emit progress(done, total); }, Qt::QueuedConnection);
        }
    }
    if (cancel->load())
        return;
    QMetaObject::invokeMethod(
        this,
        [this, loaded, skipped] {
            m_running = false;
            emit finished(loaded, skipped);
            // A list that arrived while this pass was ending is not lost.
            QStringList more;
            int rate;
            {
                QMutexLocker lock(&m_mutex);
                more = m_pending;
                rate = m_sampleRate;
            }
            if (!more.isEmpty())
                start(more, rate);
        },
        Qt::QueuedConnection);
}

} // namespace ojp
