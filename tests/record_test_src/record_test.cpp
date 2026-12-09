#include "record_test.hpp"
#include "record.hpp"
#include <QtTest>

void RecordTest::initTestCase() {}
void RecordTest::init() {}
void RecordTest::cleanupTestCase() {}
void RecordTest::cleanup() {}

void RecordTest::testDefaults()
{
    Record r;
    QCOMPARE(r.id(), 0);
    QCOMPARE(r.year(), 0);
    QVERIFY(r.artist().isEmpty());
    QVERIFY(r.title().isEmpty());
    QVERIFY(!r.isValid());
}

void RecordTest::testValidity()
{
    QVERIFY(Record("Pink Floyd", "The Wall", 1979).isValid());
    // Год не указан - допустимо
    QVERIFY(Record("Pink Floyd", "The Wall", 0).isValid());
    // Границы диапазона
    QVERIFY(Record("A", "B", Record::MinYear).isValid());
    QVERIFY(Record("A", "B", Record::MaxYear).isValid());
    QVERIFY(!Record("A", "B", Record::MinYear - 1).isValid());
    QVERIFY(!Record("A", "B", Record::MaxYear + 1).isValid());
    QVERIFY(!Record("A", "B", -5).isValid());
    // Пустые и состоящие из пробелов обязательные поля
    QVERIFY(!Record("", "B", 1990).isValid());
    QVERIFY(!Record("A", "", 1990).isValid());
    QVERIFY(!Record("   ", "B", 1990).isValid());
}

void RecordTest::testJsonRoundTrip()
{
    Record r("Miles Davis", "Kind of Blue", 1959, "Jazz", "NM", "Первое издание", "abc-123");
    r.setId(7);

    const QJsonObject json = r.toJson();
    QCOMPARE(json.value("id").toInt(), 7);
    QCOMPARE(json.value("artist").toString(), QStringLiteral("Miles Davis"));
    QCOMPARE(json.value("year").toInt(), 1959);
    QCOMPARE(json.value("mbid").toString(), QStringLiteral("abc-123"));

    const Record back = Record::fromJson(json);
    QVERIFY(back == r);
    QVERIFY(!(back != r));
}

void RecordTest::testFromJsonMissingFields()
{
    const Record empty = Record::fromJson(QJsonObject());
    QVERIFY(!empty.isValid());
    QCOMPARE(empty.id(), 0);

    QJsonObject minimal;
    minimal["artist"] = "Nirvana";
    minimal["title"] = "Nevermind";
    const Record r = Record::fromJson(minimal);
    QVERIFY(r.isValid());
    QCOMPARE(r.year(), 0);
    QVERIFY(r.genre().isEmpty());

    // Поля неверного типа не должны ломать разбор
    QJsonObject wrong;
    wrong["artist"] = 42;
    wrong["title"] = "X";
    QVERIFY(!Record::fromJson(wrong).isValid());
}

void RecordTest::testTrimAndEquality()
{
    Record a("  Queen ", " Jazz  ", 1978);
    QCOMPARE(a.artist(), QStringLiteral("Queen"));
    QCOMPARE(a.title(), QStringLiteral("Jazz"));

    Record b("Queen", "Jazz", 1978);
    QVERIFY(a == b);
    b.setGenre("Rock");
    QVERIFY(a != b);

    QVERIFY(Record::conditions().contains("NM"));
    QVERIFY(Record::conditions().contains("VG+"));
}
