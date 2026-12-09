#include "client_connection.hpp"

ClientConnection::ClientConnection(QObject* parent) : QObject(parent)
{
    connect(&m_socket, &QTcpSocket::connected, this, &ClientConnection::connected);
    connect(&m_socket, &QTcpSocket::disconnected, this, &ClientConnection::disconnected);
    connect(&m_socket, &QTcpSocket::readyRead, this, &ClientConnection::onReadyRead);
    connect(&m_socket, &QAbstractSocket::errorOccurred, this,
            [this]() { emit failed(m_socket.errorString()); });
}

void ClientConnection::connectToServer(const QString& host, quint16 port)
{
    m_buffer.clear();
    m_socket.abort();
    m_socket.connectToHost(host, port);
}

void ClientConnection::disconnectFromServer()
{
    m_socket.disconnectFromHost();
}

bool ClientConnection::isConnected() const
{
    return m_socket.state() == QAbstractSocket::ConnectedState;
}

void ClientConnection::sendRequest(const QString& cmd, const QJsonObject& params)
{
    if (!isConnected()) {
        emit failed(QStringLiteral("Нет соединения с сервером"));
        return;
    }
    m_socket.write(Protocol::encode(Protocol::makeRequest(cmd, params)));
}

void ClientConnection::requestList()
{
    sendRequest(Protocol::CmdList);
}

void ClientConnection::requestSearch(const QString& query)
{
    QJsonObject params;
    params["query"] = query;
    sendRequest(Protocol::CmdSearch, params);
}

void ClientConnection::requestAdd(const Record& record)
{
    QJsonObject params;
    params["record"] = record.toJson();
    sendRequest(Protocol::CmdAdd, params);
}

void ClientConnection::requestUpdate(int id, const Record& record)
{
    QJsonObject params;
    params["id"] = id;
    params["record"] = record.toJson();
    sendRequest(Protocol::CmdUpdate, params);
}

void ClientConnection::requestRemove(int id)
{
    QJsonObject params;
    params["id"] = id;
    sendRequest(Protocol::CmdRemove, params);
}

void ClientConnection::requestLookup(const QString& artist, const QString& title)
{
    QJsonObject params;
    params["artist"] = artist;
    params["title"] = title;
    sendRequest(Protocol::CmdLookup, params);
}

void ClientConnection::onReadyRead()
{
    const QList<QByteArray> lines = m_buffer.append(m_socket.readAll());
    for (const QByteArray& line : lines) {
        QJsonObject message;
        QString error;
        if (!Protocol::decode(line, message, &error)) {
            emit failed(QStringLiteral("Некорректный ответ сервера: ") + error);
            continue;
        }
        if (message.value("ok").toBool())
            emit response(message.value("cmd").toString(), message);
        else
            emit failed(message.value("error").toString(QStringLiteral("Неизвестная ошибка")));
    }
}
