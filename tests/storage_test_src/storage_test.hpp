#ifndef STORAGE_TEST_HPP
#define STORAGE_TEST_HPP

#include <QObject>

class StorageTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testSaveLoad();
    void testLoadMissingFile();
    void testLoadBrokenJson();
    void testLoadWrongFormat();
    void testSkipInvalidRecords();
    void testSaveToBadPath();
};

#endif // STORAGE_TEST_HPP
