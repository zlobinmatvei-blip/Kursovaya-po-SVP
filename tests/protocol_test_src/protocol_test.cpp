#include "protocol_test.hpp"
#include "protocol.hpp"
#include <QtTest>

void ProtocolTest::initTestCase() {}
void ProtocolTest::init() {}
void ProtocolTest::cleanupTestCase() {}
void ProtocolTest::cleanup() {}

void ProtocolTest::testEncodeDecode()
{
    QJsonObject msg;
    msg["cmd"] = "list";
    msg["n"] = 5;

    const QByteArray bytes = Protocol::encode(msg);
    QVERIFY(bytes.endsWith('\n'));
    QCOMPARE(int(bytes.count('\n')), 1); // сообщение занимает ровно одну строку

    QJsonObject back;
    QString error;
    QVERIFY(Protocol::decode(bytes.trimmed(), back, &error));
    QVERIFY(error.isEmpty());
    QCOMPARE(back.value("cmd").toString(), QStringLiteral("list"));
    QCOMPARE(back.value("n").toInt(), 5);

    // Русский текст не должен портиться
    QJsonObject ru;
    ru["text"] = "Пластинка";
    QJsonObject ruBack;
    QVERIFY(Protocol::decode(Protocol::encode(ru).trimmed(), ruBack));
    QCOMPARE(ruBack.value("text").toString(), QStringLiteral("Пластинка"));
}

void ProtocolTest::testDecodeErrors()
{
    QJsonObject out;
    QString error;
    QVERIFY(!Protocol::decode("not json", out, &error));
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!Protocol::decode("[1,2,3]", out, &error)); // JSON, но не объект
    QVERIFY(!error.isEmpty());

    QVERIFY(!Protocol::decode("", out));
}

void ProtocolTest::testBuilders()
{
    QJsonObject params;
    params["id"] = 3;
    const QJsonObject req = Protocol::makeRequest(Protocol::CmdRemove, params);
    QCOMPARE(req.value("cmd").toString(), QStringLiteral("remove"));
    QCOMPARE(req.value("id").toInt(), 3);

    QJsonObject data;
    data["id"] = 7;
    const QJsonObject ok = Protocol::makeOk(Protocol::CmdAdd, data);
    QCOMPARE(ok.value("cmd").toString(), QStringLiteral("add"));
    QVERIFY(ok.value("ok").toBool());
    QCOMPARE(ok.value("id").toInt(), 7);

    const QJsonObject err = Protocol::makeError(Protocol::CmdAdd, "плохо");
    QVERIFY(!err.value("ok").toBool());
    QCOMPARE(err.value("error").toString(), QStringLiteral("плохо"));
    QCOMPARE(err.value("cmd").toString(), QStringLiteral("add"));
}

void ProtocolTest::testLineBufferFragments()
{
    LineBuffer buf;

    // Сообщение пришло двумя кусками
    QList<QByteArray> lines = buf.append("{\"a\":");
    QVERIFY(lines.isEmpty());
    QVERIFY(buf.pendingSize() > 0);

    lines = buf.append("1}\n");
    QCOMPARE(int(lines.size()), 1);
    QCOMPARE(lines.first(), QByteArray("{\"a\":1}"));
    QCOMPARE(buf.pendingSize(), 0);

    // Пустые строки игнорируются, \r\n обрабатывается
    lines = buf.append("\n\r\n{\"b\":2}\r\n");
    QCOMPARE(int(lines.size()), 1);
    QCOMPARE(lines.first(), QByteArray("{\"b\":2}"));
}

void ProtocolTest::testLineBufferMultiple()
{
    LineBuffer buf;
    QList<QByteArray> lines = buf.append("one\ntwo\nthr");
    QCOMPARE(int(lines.size()), 2);
    QCOMPARE(lines.at(0), QByteArray("one"));
    QCOMPARE(lines.at(1), QByteArray("two"));
    QCOMPARE(buf.pendingSize(), 3); // "thr" ждёт продолжения

    lines = buf.append("ee\n");
    QCOMPARE(int(lines.size()), 1);
    QCOMPARE(lines.first(), QByteArray("three"));

    buf.append("tail");
    buf.clear();
    QCOMPARE(buf.pendingSize(), 0);
}

void ProtocolTest::testLineBufferOverflow()
{
    LineBuffer buf;
    const QByteArray chunk(LineBuffer::MaxLineSize + 10, 'x'); // без '\n'
    QVERIFY(buf.append(chunk).isEmpty());
    QCOMPARE(buf.pendingSize(), 0); // буфер сброшен

    // После сброса буфер снова работает
    QCOMPARE(int(buf.append("ok\n").size()), 1);
}
