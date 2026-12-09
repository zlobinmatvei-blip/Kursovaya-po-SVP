#ifndef METADATA_PROVIDER_HPP
#define METADATA_PROVIDER_HPP

#include <QJsonArray>
#include <QObject>
#include <QString>

// Источник данных об альбомах во внешнем API. Интерфейс позволяет подменять
// настоящий MusicBrainz заглушкой в тестах.
class IMetadataProvider : public QObject
{
    Q_OBJECT
public:
    explicit IMetadataProvider(QObject* parent = nullptr) : QObject(parent) {}
    ~IMetadataProvider() override = default;

    // Асинхронный поиск. Результат приходит сигналом lookupFinished
    // с тем же token.
    virtual void lookup(quint64 token, const QString& artist, const QString& title) = 0;

signals:
    // results: массив объектов {artist, title, year, mbid}.
    // error пустой при успехе.
    void lookupFinished(quint64 token, const QJsonArray& results, const QString& error);
};

#endif // METADATA_PROVIDER_HPP
