#ifndef CLIENT_CONNECTION_HPP
#define CLIENT_CONNECTION_HPP

#include "protocol.hpp"
#include "record.hpp"

#include <QObject>
#include <QTcpSocket>

// Сетевая часть клиента: соединение, отправка запросов, разбор ответов.
// Ничего не знает об окнах - GUI подписывается на сигналы.
class ClientConnection : public QObject
{
    Q_OBJECT
public:
    explicit ClientConnection(QObject* parent = nullptr);

    void connectToServer(const QString& host, quint16 port);
    void disconnectFromServer();
    bool isConnected() const;

    void sendRequest(const QString& cmd, const QJsonObject& params = QJsonObject());
    void requestList();
    void requestSearch(const QString& query);
    void requestAdd(const Record& record);
    void requestUpdate(int id, const Record& record);
    void requestRemove(int id);
    void requestLookup(const QString& artist, const QString& title);

signals:
    void connected();
    void disconnected();
    // Успешный ответ сервера: cmd и весь объект ответа.
    void response(const QString& cmd, const QJsonObject& data);
    // Сетевая ошибка либо ответ сервера с ok = false.
    void failed(const QString& message);

private slots:
    void onReadyRead();

private:
    QTcpSocket m_socket;
    LineBuffer m_buffer;
};

#endif // CLIENT_CONNECTION_HPP
