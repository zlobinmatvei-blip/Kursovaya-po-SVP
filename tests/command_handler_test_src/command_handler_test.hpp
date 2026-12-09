#ifndef COMMAND_HANDLER_TEST_HPP
#define COMMAND_HANDLER_TEST_HPP

#include <QObject>

class CommandHandlerTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testList();
    void testAdd();
    void testAddErrors();
    void testUpdate();
    void testRemove();
    void testSearch();
    void testUnknownCommand();
};

#endif // COMMAND_HANDLER_TEST_HPP
