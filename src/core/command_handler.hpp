#ifndef COMMAND_HANDLER_HPP
#define COMMAND_HANDLER_HPP

#include "catalog.hpp"

#include <QJsonObject>

// Выполняет синхронные команды протокола над каталогом.
// Команда lookup (внешний API) асинхронна и обрабатывается в Server.
class CommandHandler
{
public:
    explicit CommandHandler(Catalog* catalog) : m_catalog(catalog) {}

    // Принимает разобранный запрос, возвращает готовый ответ (ok или error).
    QJsonObject handle(const QJsonObject& request);

private:
    QJsonObject handleList() const;
    QJsonObject handleAdd(const QJsonObject& request);
    QJsonObject handleUpdate(const QJsonObject& request);
    QJsonObject handleRemove(const QJsonObject& request);
    QJsonObject handleSearch(const QJsonObject& request) const;

    Catalog* m_catalog;
};

#endif // COMMAND_HANDLER_HPP
