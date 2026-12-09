#include "command_handler_test.hpp"
#include "catalog.hpp"
#include "command_handler.hpp"
#include "protocol.hpp"
#include <QJsonArray>
#include <QtTest>

void CommandHandlerTest::initTestCase() {}
void CommandHandlerTest::init() {}
void CommandHandlerTest::cleanupTestCase() {}
void CommandHandlerTest::cleanup() {}

namespace
{
QJsonObject addRequest(const QString& artist, const QString& title, int year)
{
    QJsonObject params;
    params["record"] = Record(artist, title, year).toJson();
    return Protocol::makeRequest(Protocol::CmdAdd, params);
}
} // namespace

void CommandHandlerTest::testList()
{
    Catalog catalog;
    CommandHandler handler(&catalog);

    QJsonObject resp = handler.handle(Protocol::makeRequest(Protocol::CmdList));
    QVERIFY(resp.value("ok").toBool());
    QCOMPARE(resp.value("cmd").toString(), QStringLiteral("list"));
    QCOMPARE(int(resp.value("records").toArray().size()), 0);

    catalog.add(Record("Queen", "Jazz", 1978));
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdList));
    const QJsonArray records = resp.value("records").toArray();
    QCOMPARE(int(records.size()), 1);
    QCOMPARE(records.first().toObject().value("artist").toString(), QStringLiteral("Queen"));
}

void CommandHandlerTest::testAdd()
{
    Catalog catalog;
    CommandHandler handler(&catalog);

    const QJsonObject resp = handler.handle(addRequest("Queen", "Jazz", 1978));
    QVERIFY(resp.value("ok").toBool());
    QCOMPARE(resp.value("id").toInt(), 1);
    QCOMPARE(catalog.count(), 1);
    QCOMPARE(catalog.get(1)->title(), QStringLiteral("Jazz"));
}

void CommandHandlerTest::testAddErrors()
{
    Catalog catalog;
    CommandHandler handler(&catalog);

    // Нет поля record
    QJsonObject resp = handler.handle(Protocol::makeRequest(Protocol::CmdAdd));
    QVERIFY(!resp.value("ok").toBool());
    QVERIFY(!resp.value("error").toString().isEmpty());

    // Некорректная запись
    resp = handler.handle(addRequest("", "No artist", 2000));
    QVERIFY(!resp.value("ok").toBool());

    // Дубликат
    QVERIFY(handler.handle(addRequest("Queen", "Jazz", 1978)).value("ok").toBool());
    resp = handler.handle(addRequest("Queen", "Jazz", 1978));
    QVERIFY(!resp.value("ok").toBool());
    QCOMPARE(catalog.count(), 1);
}

void CommandHandlerTest::testUpdate()
{
    Catalog catalog;
    CommandHandler handler(&catalog);
    const int id = catalog.add(Record("Queen", "Jazz", 1978));

    QJsonObject params;
    params["id"] = id;
    params["record"] = Record("Queen", "Jazz", 1978, "Rock").toJson();
    QJsonObject resp = handler.handle(Protocol::makeRequest(Protocol::CmdUpdate, params));
    QVERIFY(resp.value("ok").toBool());
    QCOMPARE(catalog.get(id)->genre(), QStringLiteral("Rock"));

    // Неизвестный id
    params["id"] = 999;
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdUpdate, params));
    QVERIFY(!resp.value("ok").toBool());

    // Нет id
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdUpdate));
    QVERIFY(!resp.value("ok").toBool());
}

void CommandHandlerTest::testRemove()
{
    Catalog catalog;
    CommandHandler handler(&catalog);
    const int id = catalog.add(Record("Queen", "Jazz", 1978));

    QJsonObject params;
    params["id"] = id;
    QJsonObject resp = handler.handle(Protocol::makeRequest(Protocol::CmdRemove, params));
    QVERIFY(resp.value("ok").toBool());
    QCOMPARE(catalog.count(), 0);

    // Повторное удаление и запрос без id
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdRemove, params));
    QVERIFY(!resp.value("ok").toBool());
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdRemove));
    QVERIFY(!resp.value("ok").toBool());
}

void CommandHandlerTest::testSearch()
{
    Catalog catalog;
    CommandHandler handler(&catalog);
    catalog.add(Record("Queen", "Jazz", 1978));
    catalog.add(Record("Nirvana", "Nevermind", 1991));

    QJsonObject params;
    params["query"] = "nirv";
    QJsonObject resp = handler.handle(Protocol::makeRequest(Protocol::CmdSearch, params));
    QVERIFY(resp.value("ok").toBool());
    QCOMPARE(int(resp.value("records").toArray().size()), 1);

    // Без query возвращаются все записи
    resp = handler.handle(Protocol::makeRequest(Protocol::CmdSearch));
    QCOMPARE(int(resp.value("records").toArray().size()), 2);
}

void CommandHandlerTest::testUnknownCommand()
{
    Catalog catalog;
    CommandHandler handler(&catalog);

    QJsonObject resp = handler.handle(Protocol::makeRequest("explode"));
    QVERIFY(!resp.value("ok").toBool());
    QCOMPARE(resp.value("cmd").toString(), QStringLiteral("explode"));

    // Запрос без cmd
    resp = handler.handle(QJsonObject());
    QVERIFY(!resp.value("ok").toBool());
}
