#ifndef PROTOCOL_TEST_HPP
#define PROTOCOL_TEST_HPP

#include <QObject>

class ProtocolTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testEncodeDecode();
    void testDecodeErrors();
    void testBuilders();
    void testLineBufferFragments();
    void testLineBufferMultiple();
    void testLineBufferOverflow();
};

#endif // PROTOCOL_TEST_HPP
