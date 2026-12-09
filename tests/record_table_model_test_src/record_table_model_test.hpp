#ifndef RECORD_TABLE_MODEL_TEST_HPP
#define RECORD_TABLE_MODEL_TEST_HPP

#include <QObject>

class RecordTableModelTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testEmpty();
    void testData();
    void testHeaders();
    void testRecordAt();
    void testResetSignal();
};

#endif // RECORD_TABLE_MODEL_TEST_HPP
