// SPDX-License-Identifier: GPL-2.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QMutex>
#include <QObject>
#include <QStringList>

#include <atomic>
#include <memory>

namespace ojp {

// Loads sounds into the memory cache (PcmCache) on a background thread, so that
// playing them later touches neither the disk nor the decoder.
class Preloader : public QObject {
    Q_OBJECT
public:
    explicit Preloader(QObject *parent = nullptr);
    ~Preloader() override;

    // Replaces the list of files to load. Files already in memory are skipped quickly.
    void start(const QStringList &paths, int sampleRate);
    bool isRunning() const { return m_running; }

signals:
    void fileLoaded(const QString &path);
    void progress(int done, int total);
    // `skipped` lists the files that could not be kept in memory, with the reason.
    void finished(int loaded, const QStringList &skipped);

private:
    void work();

    QMutex m_mutex;
    QStringList m_pending; // guarded by m_mutex
    int m_sampleRate = 48000;
    std::atomic<int> m_generation{0};
    std::shared_ptr<std::atomic<bool>> m_cancel = std::make_shared<std::atomic<bool>>(false);
    bool m_running = false; // GUI thread
};

} // namespace ojp
