#ifndef SERVER_HPP
#define SERVER_HPP

#include "catalog.hpp"
#include "command_handler.hpp"
#include "metadata_provider.hpp"
#include "protocol.hpp"

#include <QHash>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>

// TCP-сервер каталога. Принимает JSON-запросы, обращается к Catalog
// и (для lookup) к внешнему API, отправляет ответы клиенту.
class Server : public QTcpServer
{
    Q_OBJECT
public:
    // Catalog и provider принадлежат вызывающему коду и должны пережить сервер.
    Server(Catalog* catalog, IMetadataProvider* provider, QObject* parent = nullptr);

    // port 0 - система выберет свободный порт (см. serverPort()).
    bool open(quint16 port);
    // Если путь задан, каталог сохраняется в файл после каждого изменения.
    void setStoragePath(const QString& path) { m_storagePath = path; }
    int clientCount() const { return static_cast<int>(m_buffers.size()); }

private slots:
    void onNewConnection();
    void onReadyRead();
    void onClientDisconnected();
    void onLookupFinished(quint64 token, const QJsonArray& results, const QString& error);
    void saveCatalog();

private:
    void processLine(QTcpSocket* client, const QByteArray& line);
    void send(QTcpSocket* client, const QJsonObject& message);

    Catalog* m_catalog;
    IMetadataProvider* m_provider;
    CommandHandler m_handler;
    QHash<QTcpSocket*, LineBuffer> m_buffers;
    QHash<quint64, QPointer<QTcpSocket>> m_pendingLookups;
    quint64 m_nextToken = 1;
    QString m_storagePath;
};

#endif // SERVER_HPP
