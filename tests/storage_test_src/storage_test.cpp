#include "storage_test.hpp"
#include "storage.hpp"
#include <QtTest>
#include <QTemporaryDir>

void StorageTest::initTestCase() {}
void StorageTest::init() {}
void StorageTest::cleanupTestCase() {}
void StorageTest::cleanup() {}

namespace
{
bool writeFile(const QString& path, const QByteArray& data)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(data);
    return true;
}
} // namespace

void StorageTest::testSaveLoad()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("catalog.json");

    Record a("Pink Floyd", "The Wall", 1979, "Rock", "NM", "заметка", "mbid-1");
    a.setId(1);
    Record b("Miles Davis", "Kind of Blue", 1959, "Jazz");
    b.setId(2);

    QString error;
    QVERIFY(Storage::save(path, {a, b}, &error));
    QVERIFY(error.isEmpty());
    QVERIFY(QFile::exists(path));

    QList<Record> loaded;
    QVERIFY(Storage::load(path, loaded, &error));
    QCOMPARE(int(loaded.size()), 2);
    QVERIFY(loaded.at(0) == a);
    QVERIFY(loaded.at(1) == b);

    // Повторная запись перезаписывает файл
    QVERIFY(Storage::save(path, {a}));
    QVERIFY(Storage::load(path, loaded));
    QCOMPARE(int(loaded.size()), 1);
}

void StorageTest::testLoadMissingFile()
{
    QTemporaryDir dir;
    QList<Record> loaded;
    QString error;
    QVERIFY(!Storage::load(dir.filePath("nope.json"), loaded, &error));
    QVERIFY(!error.isEmpty());
}

void StorageTest::testLoadBrokenJson()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("broken.json");
    QVERIFY(writeFile(path, "{ this is not json"));

    QList<Record> loaded;
    QString error;
    QVERIFY(!Storage::load(path, loaded, &error));
    QVERIFY(!error.isEmpty());
}

void StorageTest::testLoadWrongFormat()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("wrong.json");

    QVERIFY(writeFile(path, "[1, 2, 3]"));
    QList<Record> loaded;
    QVERIFY(!Storage::load(path, loaded));

    QVERIFY(writeFile(path, "{\"version\": 1}"));
    QVERIFY(!Storage::load(path, loaded));
}

void StorageTest::testSkipInvalidRecords()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("mixed.json");
    QVERIFY(writeFile(path,
        "{\"version\":1,\"records\":["
        "{\"id\":1,\"artist\":\"Good\",\"title\":\"Record\",\"year\":2000},"
        "{\"id\":2,\"artist\":\"\",\"title\":\"No artist\",\"year\":2000},"
        "{\"id\":3,\"artist\":\"Bad\",\"title\":\"Year\",\"year\":1500},"
        "42]}"));

    QList<Record> loaded;
    QVERIFY(Storage::load(path, loaded));
    QCOMPARE(int(loaded.size()), 1);
    QCOMPARE(loaded.first().artist(), QStringLiteral("Good"));
}

void StorageTest::testSaveToBadPath()
{
    QTemporaryDir dir;
    QString error;
    QVERIFY(!Storage::save(dir.filePath("no_such_dir/catalog.json"), {}, &error));
    QVERIFY(!error.isEmpty());
}
