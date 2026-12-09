#include "catalog_test.hpp"
#include "catalog.hpp"
#include <QSet>
#include <QSignalSpy>
#include <QtTest>

void CatalogTest::initTestCase() {}
void CatalogTest::init() {}
void CatalogTest::cleanupTestCase() {}
void CatalogTest::cleanup() {}

namespace
{
Record rec(const QString& artist, const QString& title, int year, const QString& genre = QString())
{
    return Record(artist, title, year, genre);
}

// Каталог из трёх записей для тестов поиска и сортировки
void fill(Catalog& c)
{
    c.add(rec("Pink Floyd", "The Wall", 1979, "Rock"));
    c.add(rec("Miles Davis", "Kind of Blue", 1959, "Jazz"));
    c.add(rec("Nirvana", "Nevermind", 1991, "Grunge"));
}
} // namespace

void CatalogTest::testAddAndGet()
{
    Catalog c;
    QCOMPARE(c.count(), 0);

    const int id1 = c.add(rec("Pink Floyd", "The Wall", 1979, "Rock"));
    const int id2 = c.add(rec("Miles Davis", "Kind of Blue", 1959, "Jazz"));
    QCOMPARE(id1, 1);
    QCOMPARE(id2, 2);
    QCOMPARE(c.count(), 2);

    const auto found = c.get(id2);
    QVERIFY(found.has_value());
    QCOMPARE(found->artist(), QStringLiteral("Miles Davis"));
    QCOMPARE(found->id(), id2);

    QVERIFY(!c.get(999).has_value());
}

void CatalogTest::testAddRejectsInvalidAndDuplicate()
{
    Catalog c;
    QCOMPARE(c.add(rec("", "Title", 1990)), -1);
    QCOMPARE(c.add(rec("Artist", "Title", 1800)), -1);
    QCOMPARE(c.count(), 0);

    QVERIFY(c.add(rec("Queen", "Jazz", 1978)) > 0);
    // Дубликат без учёта регистра
    QCOMPARE(c.add(rec("QUEEN", "jazz", 1978)), -1);
    // Другой год - другое издание, это допустимо
    QVERIFY(c.add(rec("Queen", "Jazz", 2015)) > 0);
    QCOMPARE(c.count(), 2);
}

void CatalogTest::testUpdate()
{
    Catalog c;
    const int id1 = c.add(rec("Queen", "Jazz", 1978));
    const int id2 = c.add(rec("Queen", "The Game", 1980));

    QVERIFY(c.update(id1, rec("Queen", "Jazz", 1978, "Rock")));
    QCOMPARE(c.get(id1)->genre(), QStringLiteral("Rock"));
    QCOMPARE(c.get(id1)->id(), id1);

    // Совпадение с другой записью
    QVERIFY(!c.update(id2, rec("Queen", "Jazz", 1978)));
    // Некорректная запись и неизвестный id
    QVERIFY(!c.update(id1, rec("", "Jazz", 1978)));
    QVERIFY(!c.update(999, rec("A", "B", 2000)));
    // Запись можно сохранить без изменений (не считается дубликатом самой себя)
    QVERIFY(c.update(id2, rec("Queen", "The Game", 1980)));
}

void CatalogTest::testRemove()
{
    Catalog c;
    fill(c);
    QVERIFY(c.remove(2));
    QCOMPARE(c.count(), 2);
    QVERIFY(!c.get(2).has_value());
    QVERIFY(!c.remove(2));
    QVERIFY(!c.remove(-1));

    // id не переиспользуются
    QCOMPARE(c.add(rec("New", "Album", 2000)), 4);
}

void CatalogTest::testSearch()
{
    Catalog c;
    fill(c);

    QCOMPARE(int(c.search("").size()), 3);
    QCOMPARE(int(c.search("   ").size()), 3);
    QCOMPARE(int(c.search("floyd").size()), 1);   // регистр не важен
    QCOMPARE(int(c.search("KIND").size()), 1);    // по названию
    QCOMPARE(int(c.search("jazz").size()), 1);    // по жанру
    QCOMPARE(int(c.search("n").size()), 3);       // подстрока: Pink Floyd, Miles Davis, Nirvana
    QCOMPARE(int(c.search("zzz").size()), 0);
}

void CatalogTest::testSorting()
{
    Catalog c;
    fill(c);

    QList<Record> byArtist = c.sortedBy(SortField::Artist);
    QCOMPARE(byArtist.first().artist(), QStringLiteral("Miles Davis"));
    QCOMPARE(byArtist.last().artist(), QStringLiteral("Pink Floyd"));

    QList<Record> byYear = c.sortedBy(SortField::Year);
    QCOMPARE(byYear.first().year(), 1959);
    QCOMPARE(byYear.last().year(), 1991);

    QList<Record> byYearDesc = c.sortedBy(SortField::Year, false);
    QCOMPARE(byYearDesc.first().year(), 1991);
    QCOMPARE(byYearDesc.last().year(), 1959);

    QCOMPARE(c.sortedBy(SortField::Title).first().title(), QStringLiteral("Kind of Blue"));
    QCOMPARE(c.sortedBy(SortField::Genre).first().genre(), QStringLiteral("Grunge"));

    // Сортировка не меняет сам каталог
    QCOMPARE(c.all().first().artist(), QStringLiteral("Pink Floyd"));
}

void CatalogTest::testCountByGenre()
{
    Catalog c;
    fill(c);
    c.add(rec("Led Zeppelin", "IV", 1971, "Rock"));
    c.add(rec("Unknown", "Demo", 2000));

    const QMap<QString, int> stats = c.countByGenre();
    QCOMPARE(stats.value("Rock"), 2);
    QCOMPARE(stats.value("Jazz"), 1);
    QCOMPARE(stats.value("Не указан"), 1);
    QCOMPARE(stats.value("Opera"), 0);
}

void CatalogTest::testReplaceAll()
{
    Catalog c;
    c.add(rec("Old", "Record", 1990));

    Record a = rec("A", "One", 2001);
    a.setId(5);
    Record b = rec("B", "Two", 2002);
    b.setId(5); // повторяющийся id
    Record d = rec("D", "Three", 2003); // id = 0
    Record bad = rec("", "Broken", 2004);
    bad.setId(9);

    c.replaceAll({a, b, d, bad});
    QCOMPARE(c.count(), 3); // некорректная запись пропущена

    QSet<int> ids;
    for (const Record& r : c.all()) {
        QVERIFY(r.id() > 0);
        ids.insert(r.id());
    }
    QCOMPARE(int(ids.size()), 3);
    QVERIFY(c.get(5).has_value());
    QCOMPARE(c.get(5)->artist(), QStringLiteral("A"));

    // Следующий id больше всех существующих
    const int nextId = c.add(rec("E", "Four", 2005));
    QVERIFY(nextId > 5);

    c.clear();
    QCOMPARE(c.count(), 0);
    QCOMPARE(c.add(rec("F", "Five", 2006)), 1);
}

void CatalogTest::testSignals()
{
    Catalog c;
    QSignalSpy addedSpy(&c, &Catalog::recordAdded);
    QSignalSpy removedSpy(&c, &Catalog::recordRemoved);
    QSignalSpy changedSpy(&c, &Catalog::changed);

    QCOMPARE(changedSpy.count(), 0);

    const int id = c.add(rec("Queen", "Jazz", 1978));
    QCOMPARE(addedSpy.count(), 1);
    QCOMPARE(addedSpy.first().at(0).toInt(), id);
    QCOMPARE(changedSpy.count(), 1);

    // Неудачные операции сигналов не дают
    c.add(rec("", "x", 1));
    c.remove(999);
    c.update(999, rec("A", "B", 2000));
    QCOMPARE(addedSpy.count(), 1);
    QCOMPARE(removedSpy.count(), 0);
    QCOMPARE(changedSpy.count(), 1);

    c.update(id, rec("Queen", "Jazz", 1978, "Rock"));
    QCOMPARE(changedSpy.count(), 2);

    c.remove(id);
    QCOMPARE(removedSpy.count(), 1);
    QCOMPARE(removedSpy.first().at(0).toInt(), id);
    QCOMPARE(changedSpy.count(), 3);
}
