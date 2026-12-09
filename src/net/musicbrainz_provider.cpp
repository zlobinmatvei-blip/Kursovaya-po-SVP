#include "musicbrainz_provider.hpp"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <QUrlQuery>

namespace
{
// В запросе Lucene кавычки и обратная косая черта - служебные символы.
QString escapeTerm(const QString& s)
{
    QString out = s.trimmed();
    out.remove('"');
    out.remove('\\');
    return out;
}
} // namespace

MusicBrainzProvider::MusicBrainzProvider(QObject* parent) : IMetadataProvider(parent) {}

QUrl MusicBrainzProvider::buildUrl(const QString& artist, const QString& title)
{
    QStringList parts;
    const QString a = escapeTerm(artist);
    const QString t = escapeTerm(title);
    if (!t.isEmpty())
        parts << QStringLiteral("release:\"%1\"").arg(t);
    if (!a.isEmpty())
        parts << QStringLiteral("artist:\"%1\"").arg(a);

    QUrlQuery query;
    query.addQueryItem("query", parts.join(QStringLiteral(" AND ")));
    query.addQueryItem("fmt", "json");
    query.addQueryItem("limit", "5");

    QUrl url(QStringLiteral("https://musicbrainz.org/ws/2/release/"));
    url.setQuery(query);
    return url;
}

QJsonArray MusicBrainzProvider::parseReleases(const QByteArray& json, QString* error)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = parseError.errorString();
        return QJsonArray();
    }
    if (!doc.isObject() || !doc.object().value("releases").isArray()) {
        if (error)
            *error = QStringLiteral("Неожиданный формат ответа MusicBrainz");
        return QJsonArray();
    }

    QJsonArray result;
    const QJsonArray releases = doc.object().value("releases").toArray();
    for (const QJsonValue& v : releases) {
        const QJsonObject rel = v.toObject();

        QString artist;
        const QJsonArray credit = rel.value("artist-credit").toArray();
        for (const QJsonValue& c : credit) {
            const QJsonObject co = c.toObject();
            artist += co.value("name").toString();
            artist += co.value("joinphrase").toString();
        }

        QJsonObject item;
        item["artist"] = artist.trimmed();
        item["title"] = rel.value("title").toString();
        item["year"] = rel.value("date").toString().left(4).toInt();
        item["mbid"] = rel.value("id").toString();
        result.append(item);
    }
    return result;
}

void MusicBrainzProvider::lookup(quint64 token, const QString& artist, const QString& title)
{
    QNetworkRequest request(buildUrl(artist, title));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("VinylCatalog/1.0 (student coursework)"));
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(10000);

    QNetworkReply* reply = m_manager.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, token]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit lookupFinished(token, QJsonArray(), reply->errorString());
            return;
        }
        QString error;
        const QJsonArray results = parseReleases(reply->readAll(), &error);
        emit lookupFinished(token, results, error);
    });
}
