#include "command_handler.hpp"

#include "protocol.hpp"

#include <QJsonArray>

namespace
{
QJsonArray toArray(const QList<Record>& records)
{
    QJsonArray array;
    for (const Record& r : records)
        array.append(r.toJson());
    return array;
}
} // namespace

QJsonObject CommandHandler::handle(const QJsonObject& request)
{
    const QString cmd = request.value("cmd").toString();

    if (cmd == Protocol::CmdList)
        return handleList();
    if (cmd == Protocol::CmdAdd)
        return handleAdd(request);
    if (cmd == Protocol::CmdUpdate)
        return handleUpdate(request);
    if (cmd == Protocol::CmdRemove)
        return handleRemove(request);
    if (cmd == Protocol::CmdSearch)
        return handleSearch(request);

    return Protocol::makeError(cmd, QStringLiteral("Неизвестная команда"));
}

QJsonObject CommandHandler::handleList() const
{
    QJsonObject data;
    data["records"] = toArray(m_catalog->all());
    return Protocol::makeOk(Protocol::CmdList, data);
}

QJsonObject CommandHandler::handleAdd(const QJsonObject& request)
{
    if (!request.value("record").isObject())
        return Protocol::makeError(Protocol::CmdAdd, QStringLiteral("Не передана запись"));

    const Record record = Record::fromJson(request.value("record").toObject());
    const int id = m_catalog->add(record);
    if (id < 0)
        return Protocol::makeError(
            Protocol::CmdAdd, QStringLiteral("Некорректная запись или такая пластинка уже есть"));

    QJsonObject data;
    data["id"] = id;
    return Protocol::makeOk(Protocol::CmdAdd, data);
}

QJsonObject CommandHandler::handleUpdate(const QJsonObject& request)
{
    if (!request.value("id").isDouble() || !request.value("record").isObject())
        return Protocol::makeError(Protocol::CmdUpdate,
                                   QStringLiteral("Не переданы id и запись"));

    const int id = request.value("id").toInt(-1);
    const Record record = Record::fromJson(request.value("record").toObject());
    if (!m_catalog->update(id, record))
        return Protocol::makeError(
            Protocol::CmdUpdate,
            QStringLiteral("Запись не найдена, некорректна или дублирует другую"));

    QJsonObject data;
    data["id"] = id;
    return Protocol::makeOk(Protocol::CmdUpdate, data);
}

QJsonObject CommandHandler::handleRemove(const QJsonObject& request)
{
    if (!request.value("id").isDouble())
        return Protocol::makeError(Protocol::CmdRemove, QStringLiteral("Не передан id"));

    const int id = request.value("id").toInt(-1);
    if (!m_catalog->remove(id))
        return Protocol::makeError(Protocol::CmdRemove, QStringLiteral("Запись не найдена"));

    QJsonObject data;
    data["id"] = id;
    return Protocol::makeOk(Protocol::CmdRemove, data);
}

QJsonObject CommandHandler::handleSearch(const QJsonObject& request) const
{
    QJsonObject data;
    data["records"] = toArray(m_catalog->search(request.value("query").toString()));
    return Protocol::makeOk(Protocol::CmdSearch, data);
}
