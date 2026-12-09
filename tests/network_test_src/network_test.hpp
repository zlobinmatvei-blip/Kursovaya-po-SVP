#ifndef NETWORK_TEST_HPP
#define NETWORK_TEST_HPP

#include "catalog.hpp"
#include "client_connection.hpp"
#include "metadata_provider.hpp"
#include "server.hpp"

#include <QObject>
#include <memory>

// Заглушка внешнего API: отвечает асинхронно и без обращения в интернет.
// Для исполнителя "error" возвращает ошибку.
class FakeProvider : public IMetadataProvider
{
    Q_OBJECT
public:
    void lookup(quint64 token, const QString& artist, const QString& title) override;
    int calls = 0;
};

class NetworkTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testConnect();
    void testAddAndList();
    void testSearchAndRemove();
    void testServerErrorSignal();
    void testNotConnected();
    void testLookup();
    void testLookupError();
    void testInvalidJson();
    void testFragmentedAndBatchedRequests();
    void testPersistence();
    void testTwoClientsShareCatalog();

private:
    bool connectClient(ClientConnection& client);
    bool call(ClientConnection& client, const QString& cmd, const QJsonObject& params,
              QJsonObject* response, QString* error = nullptr);

    std::unique_ptr<Catalog> m_catalog;
    std::unique_ptr<FakeProvider> m_provider;
    std::unique_ptr<Server> m_server;
};

#endif // NETWORK_TEST_HPP
