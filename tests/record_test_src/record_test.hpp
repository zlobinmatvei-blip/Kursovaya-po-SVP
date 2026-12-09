#ifndef RECORD_TEST_HPP
#define RECORD_TEST_HPP

#include <QObject>

class RecordTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testDefaults();
    void testValidity();
    void testJsonRoundTrip();
    void testFromJsonMissingFields();
    void testTrimAndEquality();
};

#endif // RECORD_TEST_HPP
