#ifndef CATALOG_TEST_HPP
#define CATALOG_TEST_HPP

#include <QObject>

class CatalogTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testAddAndGet();
    void testAddRejectsInvalidAndDuplicate();
    void testUpdate();
    void testRemove();
    void testSearch();
    void testSorting();
    void testCountByGenre();
    void testReplaceAll();
    void testSignals();
};

#endif // CATALOG_TEST_HPP
