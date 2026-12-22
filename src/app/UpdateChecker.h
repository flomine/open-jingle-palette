// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

namespace ojp {

// Asks GitHub for the latest published release of the program.
class UpdateChecker : public QObject {
    Q_OBJECT
public:
    enum class Result { UpToDate, NewVersion, NoRelease, Error };

    static constexpr const char *kRepository = "flomine/open-jingle-palette";

    explicit UpdateChecker(QObject *parent = nullptr);

    // Starts a check; finished() is emitted once, whatever happens.
    void check(const QString &currentVersion);

    // Compares "1.2.10" and "v1.2.9" style versions: <0, 0 or >0.
    static int compareVersions(const QString &a, const QString &b);
    static QUrl releasesPage();

signals:
    void finished(ojp::UpdateChecker::Result result, const QString &latestVersion, const QUrl &page,
                  const QString &error);

private:
    QNetworkAccessManager *m_network = nullptr;
};

} // namespace ojp
