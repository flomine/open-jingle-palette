// SPDX-License-Identifier: GPL-3.0-or-later
// Open Jingle Palette - instant jingle player for radio studios.

#include "UpdateChecker.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>

#include <algorithm>

namespace ojp {

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
{
}

QUrl UpdateChecker::releasesPage()
{
    return QUrl(QStringLiteral("https://github.com/%1/releases").arg(QLatin1String(kRepository)));
}

int UpdateChecker::compareVersions(const QString &a, const QString &b)
{
    static const QRegularExpression nonDigits(QStringLiteral("[^0-9]+"));
    auto parts = [](QString version) {
        version = version.trimmed();
        if (version.startsWith(QLatin1Char('v'), Qt::CaseInsensitive))
            version.remove(0, 1);
        // Ignore suffixes such as "-beta".
        version = version.section(QLatin1Char('-'), 0, 0);
        QList<int> numbers;
        for (const QString &part : version.split(QLatin1Char('.')))
            numbers << QString(part).remove(nonDigits).toInt();
        return numbers;
    };
    const QList<int> pa = parts(a);
    const QList<int> pb = parts(b);
    for (int i = 0; i < std::max(pa.size(), pb.size()); ++i) {
        const int x = i < pa.size() ? pa[i] : 0;
        const int y = i < pb.size() ? pb[i] : 0;
        if (x != y)
            return x < y ? -1 : 1;
    }
    return 0;
}

void UpdateChecker::check(const QString &currentVersion)
{
    QNetworkRequest request(
        QUrl(QStringLiteral("https://api.github.com/repos/%1/releases/latest").arg(QLatin1String(kRepository))));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("OpenJinglePalette/%1").arg(currentVersion));
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, currentVersion] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 404) {
            emit finished(Result::NoRelease, QString(), releasesPage(), QString());
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(Result::Error, QString(), releasesPage(), reply->errorString());
            return;
        }
        const QJsonObject release = QJsonDocument::fromJson(reply->readAll()).object();
        const QString latest = release.value(QStringLiteral("tag_name")).toString();
        QUrl page(release.value(QStringLiteral("html_url")).toString());
        if (!page.isValid() || page.isEmpty())
            page = releasesPage();
        if (latest.isEmpty()) {
            emit finished(Result::NoRelease, QString(), page, QString());
            return;
        }
        const bool newer = compareVersions(latest, currentVersion) > 0;
        emit finished(newer ? Result::NewVersion : Result::UpToDate, latest, page, QString());
    });
}

} // namespace ojp
