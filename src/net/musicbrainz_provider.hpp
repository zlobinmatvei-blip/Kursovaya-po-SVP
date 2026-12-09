#ifndef MUSICBRAINZ_PROVIDER_HPP
#define MUSICBRAINZ_PROVIDER_HPP

#include "metadata_provider.hpp"

#include <QNetworkAccessManager>
#include <QUrl>

// Поиск релизов в MusicBrainz (https://musicbrainz.org/doc/MusicBrainz_API).
// Ключ не нужен, но обязателен заголовок User-Agent, а частота запросов
// ограничена (около 1 в секунду).
class MusicBrainzProvider : public IMetadataProvider
{
    Q_OBJECT
public:
    explicit MusicBrainzProvider(QObject* parent = nullptr);

    void lookup(quint64 token, const QString& artist, const QString& title) override;

    // Адрес запроса; вынесен отдельно, чтобы тестировать без сети.
    static QUrl buildUrl(const QString& artist, const QString& title);
    // Разбор JSON-ответа в массив {artist, title, year, mbid}.
    // При ошибке возвращает пустой массив и заполняет error.
    static QJsonArray parseReleases(const QByteArray& json, QString* error = nullptr);

private:
    QNetworkAccessManager m_manager;
};

#endif // MUSICBRAINZ_PROVIDER_HPP
