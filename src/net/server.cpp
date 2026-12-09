#include "server.hpp"

#include "storage.hpp"

#include <QDebug>

Server::Server(Catalog* catalog, IMetadataProvider* provider, QObject* parent)
    : QTcpServer(parent), m_catalog(catalog), m_provider(provider), m_handler(catalog)
{
    connect(this, &QTcpServer::newConnection, this, &Server::onNewConnection);
    connect(m_provider, &IMetadataProvider::lookupFinished, this, &Server::onLookupFinished);
    connect(m_catalog, &Catalog::changed, this, &Server::saveCatalog);
}

bool Server::open(quint16 port)
{
    if (!listen(QHostAddress::Any, port)) {
        qWarning() << "Unable to start server:" << errorString();
        return false;
    }
    qInfo() << "Server started on port" << serverPort();
    return true;
}

void Server::onNewConnection()
{
    while (hasPendingConnections()) {
        QTcpSocket* client = nextPendingConnection();
        m_buffers.insert(client, LineBuffer());
        connect(client, &QTcpSocket::readyRead, this, &Server::onReadyRead);
        connect(client, &QTcpSocket::disconnected, this, &Server::onClientDisconnected);
        qInfo() << "New connection";
    }
}

void Server::onReadyRead()
{
    auto* client = qobject_cast<QTcpSocket*>(sender());
    if (!client || !m_buffers.contains(client))
        return;

    const QList<QByteArray> lines = m_buffers[client].append(client->readAll());
    for (const QByteArray& line : lines)
        processLine(client, line);
}

void Server::onClientDisconnected()
{
    auto* client = qobject_cast<QTcpSocket*>(sender());
    if (!client)
        return;
    m_buffers.remove(client);
    client->deleteLater();
    qInfo() << "Client disconnected";
}

void Server::processLine(QTcpSocket* client, const QByteArray& line)
{
    QJsonObject request;
    QString error;
    if (!Protocol::decode(line, request, &error)) {
        send(client, Protocol::makeError(QString(), QStringLiteral("Некорректный JSON: ") + error));
        return;
    }

    const QString cmd = request.value("cmd").toString();
    if (cmd == Protocol::CmdLookup) {
        const QString artist = request.value("artist").toString();
        const QString title = request.value("title").toString();
        if (artist.trimmed().isEmpty() && title.trimmed().isEmpty()) {
            send(client, Protocol::makeError(cmd, QStringLiteral("Укажите исполнителя или название")));
            return;
        }
        // Токен регистрируем до вызова: провайдер может ответить сразу.
        const quint64 token = m_nextToken++;
        m_pendingLookups.insert(token, client);
        m_provider->lookup(token, artist, title);
        return;
    }

    send(client, m_handler.handle(request));
}

void Server::onLookupFinished(quint64 token, const QJsonArray& results, const QString& error)
{
    const QPointer<QTcpSocket> client = m_pendingLookups.take(token);
    if (!client)
        return; // клиент уже отключился

    if (!error.isEmpty()) {
        send(client, Protocol::makeError(Protocol::CmdLookup, error));
        return;
    }
    QJsonObject data;
    data["results"] = results;
    send(client, Protocol::makeOk(Protocol::CmdLookup, data));
}

void Server::saveCatalog()
{
    if (m_storagePath.isEmpty())
        return;
    QString error;
    if (!Storage::save(m_storagePath, m_catalog->all(), &error))
        qWarning() << "Cannot save catalog:" << error;
}

void Server::send(QTcpSocket* client, const QJsonObject& message)
{
    client->write(Protocol::encode(message));
}
