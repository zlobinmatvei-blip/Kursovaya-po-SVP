#ifndef PROTOCOL_HPP
#define PROTOCOL_HPP

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>

// Протокол обмена клиент <-> сервер: одно JSON-сообщение в одной строке.
//   запрос : {"cmd": "add", "record": {...}}
//   ответ  : {"cmd": "add", "ok": true, "id": 5}
//   ошибка : {"cmd": "add", "ok": false, "error": "текст"}
namespace Protocol
{
inline const QString CmdList = QStringLiteral("list");
inline const QString CmdAdd = QStringLiteral("add");
inline const QString CmdUpdate = QStringLiteral("update");
inline const QString CmdRemove = QStringLiteral("remove");
inline const QString CmdSearch = QStringLiteral("search");
inline const QString CmdLookup = QStringLiteral("lookup");

// Сериализация в компактный JSON + завершающий '\n'.
QByteArray encode(const QJsonObject& message);
// Разбор одной строки. false, если это не JSON-объект.
bool decode(const QByteArray& line, QJsonObject& message, QString* error = nullptr);

// Поля params добавляются на верхний уровень сообщения.
QJsonObject makeRequest(const QString& cmd, const QJsonObject& params = QJsonObject());
QJsonObject makeOk(const QString& cmd, const QJsonObject& data = QJsonObject());
QJsonObject makeError(const QString& cmd, const QString& message);
} // namespace Protocol

// TCP - потоковый протокол: одно сообщение может прийти кусками, а несколько
// сообщений - одним пакетом. LineBuffer накапливает байты и выдаёт
// только законченные строки.
class LineBuffer
{
public:
    static constexpr int MaxLineSize = 1024 * 1024;

    // Добавляет данные, возвращает готовые строки (без '\n' и '\r', без пустых).
    QList<QByteArray> append(const QByteArray& data);
    int pendingSize() const { return m_buffer.size(); }
    void clear() { m_buffer.clear(); }

private:
    QByteArray m_buffer;
};

#endif // PROTOCOL_HPP
