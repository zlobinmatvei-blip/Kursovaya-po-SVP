#include "network_test.hpp"
#include "protocol.hpp"
#include "storage.hpp"
#include <QJsonArray>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

void FakeProvider::lookup(quint64 token, const QString& artist, const QString& title)
{
    ++calls;
    // Ответ приходит позже, как у настоящего сетевого запроса
    QTimer::singleShot(0, this, [this, token, artist, title]() {
        if (artist == QLatin1String("error")) {
            emit lookupFinished(token, QJsonArray(), QStringLiteral("Нет сети"));
            return;
        }
        QJsonObject item;
        item["artist"] = artist;
        item["title"] = title;
        item["year"] = 1979;
        item["mbid"] = "fake-id";
        emit lookupFinished(token, QJsonArray{item}, QString());
    });
}

void NetworkTest::initTestCase() {}
void NetworkTest::cleanupTestCase() {}

void NetworkTest::init()
{
    m_catalog = std::make_unique<Catalog>();
    m_provider = std::make_unique<FakeProvider>();
    m_server = std::make_unique<Server>(m_catalog.get(), m_provider.get());
    QVERIFY(m_server->open(0)); // свободный порт
}

void NetworkTest::cleanup()
{
    // Сервер удаляем первым: он ссылается на каталог и провайдера
    m_server.reset();
    m_provider.reset();
    m_catalog.reset();
}

bool NetworkTest::connectClient(ClientConnection& client)
{
    QSignalSpy spy(&client, &ClientConnection::connected);
    client.connectToServer("127.0.0.1", m_server->serverPort());
    return spy.wait(3000) || client.isConnected();
}

// Отправляет запрос и ждёт ответ (true) либо ошибку (false).
bool NetworkTest::call(ClientConnection& client, const QString& cmd, const QJsonObject& params,
                       QJsonObject* response, QString* error)
{
    QSignalSpy okSpy(&client, &ClientConnection::response);
    QSignalSpy badSpy(&client, &ClientConnection::failed);
    client.sendRequest(cmd, params);

    for (int i = 0; i < 30 && okSpy.isEmpty() && badSpy.isEmpty(); ++i)
        QTest::qWait(100);

    if (!okSpy.isEmpty()) {
        if (response)
            *response = okSpy.first().at(1).toJsonObject();
        return true;
    }
    if (error)
        *error = badSpy.isEmpty() ? QStringLiteral("timeout") : badSpy.first().at(0).toString();
    return false;
}

void NetworkTest::testConnect()
{
    ClientConnection client;
    QVERIFY(!client.isConnected());
    QVERIFY(connectClient(client));
    QVERIFY(client.isConnected());
    QTRY_COMPARE_WITH_TIMEOUT(m_server->clientCount(), 1, 3000);

    QSignalSpy disconnectedSpy(&client, &ClientConnection::disconnected);
    client.disconnectFromServer();
    QVERIFY(disconnectedSpy.wait(3000) || !client.isConnected());
    QTRY_COMPARE_WITH_TIMEOUT(m_server->clientCount(), 0, 3000);
}

void NetworkTest::testAddAndList()
{
    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject resp;
    QJsonObject params;
    params["record"] = Record("Pink Floyd", "The Wall", 1979, "Rock").toJson();
    QVERIFY(call(client, Protocol::CmdAdd, params, &resp));
    QCOMPARE(resp.value("cmd").toString(), QStringLiteral("add"));
    QCOMPARE(resp.value("id").toInt(), 1);
    QCOMPARE(m_catalog->count(), 1);

    QVERIFY(call(client, Protocol::CmdList, QJsonObject(), &resp));
    const QJsonArray records = resp.value("records").toArray();
    QCOMPARE(int(records.size()), 1);
    QCOMPARE(records.first().toObject().value("title").toString(), QStringLiteral("The Wall"));
}

void NetworkTest::testSearchAndRemove()
{
    m_catalog->add(Record("Queen", "Jazz", 1978));
    m_catalog->add(Record("Nirvana", "Nevermind", 1991));

    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject resp;
    QJsonObject params;
    params["query"] = "nirv";
    QVERIFY(call(client, Protocol::CmdSearch, params, &resp));
    QCOMPARE(int(resp.value("records").toArray().size()), 1);

    QJsonObject removeParams;
    removeParams["id"] = 1;
    QVERIFY(call(client, Protocol::CmdRemove, removeParams, &resp));
    QCOMPARE(m_catalog->count(), 1);
}

void NetworkTest::testServerErrorSignal()
{
    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject params;
    params["id"] = 999;
    QString error;
    QVERIFY(!call(client, Protocol::CmdRemove, params, nullptr, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(error != QStringLiteral("timeout"));
}

void NetworkTest::testNotConnected()
{
    ClientConnection client;
    QSignalSpy failedSpy(&client, &ClientConnection::failed);
    client.requestList();
    QCOMPARE(failedSpy.count(), 1);
}

void NetworkTest::testLookup()
{
    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject resp;
    QJsonObject params;
    params["artist"] = "Pink Floyd";
    params["title"] = "The Wall";
    QVERIFY(call(client, Protocol::CmdLookup, params, &resp));
    QCOMPARE(m_provider->calls, 1);

    const QJsonArray results = resp.value("results").toArray();
    QCOMPARE(int(results.size()), 1);
    QCOMPARE(results.first().toObject().value("mbid").toString(), QStringLiteral("fake-id"));
}

void NetworkTest::testLookupError()
{
    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject params;
    params["artist"] = "error";
    params["title"] = "x";
    QString error;
    QVERIFY(!call(client, Protocol::CmdLookup, params, nullptr, &error));
    QCOMPARE(error, QStringLiteral("Нет сети"));

    // Пустой запрос отклоняется сервером, провайдер не вызывается
    const int before = m_provider->calls;
    QJsonObject empty;
    empty["artist"] = "";
    empty["title"] = "";
    QVERIFY(!call(client, Protocol::CmdLookup, empty, nullptr, &error));
    QCOMPARE(m_provider->calls, before);
}

void NetworkTest::testInvalidJson()
{
    // Сырой сокет: проверяем реакцию сервера на мусор вместо JSON
    QTcpSocket raw;
    QSignalSpy connectedSpy(&raw, &QTcpSocket::connected);
    raw.connectToHost("127.0.0.1", m_server->serverPort());
    QVERIFY(connectedSpy.wait(3000));

    QSignalSpy readSpy(&raw, &QIODevice::readyRead);
    raw.write("this is not json\n");
    QVERIFY(readSpy.wait(3000));

    QJsonObject reply;
    QVERIFY(Protocol::decode(raw.readAll().trimmed(), reply));
    QVERIFY(!reply.value("ok").toBool());
    QVERIFY(!reply.value("error").toString().isEmpty());

    // Сервер жив и продолжает отвечать
    readSpy.clear();
    raw.write(Protocol::encode(Protocol::makeRequest(Protocol::CmdList)));
    QVERIFY(readSpy.wait(3000));
    QVERIFY(Protocol::decode(raw.readAll().trimmed(), reply));
    QVERIFY(reply.value("ok").toBool());
}

void NetworkTest::testFragmentedAndBatchedRequests()
{
    QTcpSocket raw;
    QSignalSpy connectedSpy(&raw, &QTcpSocket::connected);
    raw.connectToHost("127.0.0.1", m_server->serverPort());
    QVERIFY(connectedSpy.wait(3000));

    // Один запрос, разрезанный на две части
    const QByteArray msg = Protocol::encode(Protocol::makeRequest(Protocol::CmdList));
    QSignalSpy readSpy(&raw, &QIODevice::readyRead);
    raw.write(msg.left(5));
    raw.flush();
    QTest::qWait(100);
    raw.write(msg.mid(5));
    QVERIFY(readSpy.wait(3000));
    QByteArray buffer = raw.readAll();
    QCOMPARE(int(buffer.count('\n')), 1);

    // Два запроса в одном пакете - два ответа
    raw.write(msg + msg);
    for (int i = 0; i < 30 && buffer.count('\n') < 3; ++i) {
        QTest::qWait(100);
        buffer += raw.readAll();
    }
    QCOMPARE(int(buffer.count('\n')), 3);
}

void NetworkTest::testPersistence()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("catalog.json");
    m_server->setStoragePath(path);

    ClientConnection client;
    QVERIFY(connectClient(client));

    QJsonObject params;
    params["record"] = Record("Queen", "Jazz", 1978).toJson();
    QJsonObject resp;
    QVERIFY(call(client, Protocol::CmdAdd, params, &resp));

    QVERIFY(QFile::exists(path));
    QList<Record> saved;
    QVERIFY(Storage::load(path, saved));
    QCOMPARE(int(saved.size()), 1);
    QCOMPARE(saved.first().artist(), QStringLiteral("Queen"));
}

void NetworkTest::testTwoClientsShareCatalog()
{
    ClientConnection first;
    ClientConnection second;
    QVERIFY(connectClient(first));
    QVERIFY(connectClient(second));
    QTRY_COMPARE_WITH_TIMEOUT(m_server->clientCount(), 2, 3000);

    QJsonObject params;
    params["record"] = Record("Queen", "Jazz", 1978).toJson();
    QJsonObject resp;
    QVERIFY(call(first, Protocol::CmdAdd, params, &resp));

    QVERIFY(call(second, Protocol::CmdList, QJsonObject(), &resp));
    QCOMPARE(int(resp.value("records").toArray().size()), 1);
}
