#include "protocol.hpp"

#include <QJsonDocument>

namespace Protocol
{

QByteArray encode(const QJsonObject& message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

bool decode(const QByteArray& line, QJsonObject& message, QString* error)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error)
            *error = parseError.errorString();
        return false;
    }
    if (!doc.isObject()) {
        if (error)
            *error = QStringLiteral("Ожидался JSON-объект");
        return false;
    }
    message = doc.object();
    return true;
}

QJsonObject makeRequest(const QString& cmd, const QJsonObject& params)
{
    QJsonObject msg = params;
    msg["cmd"] = cmd;
    return msg;
}

QJsonObject makeOk(const QString& cmd, const QJsonObject& data)
{
    QJsonObject msg = data;
    msg["cmd"] = cmd;
    msg["ok"] = true;
    return msg;
}

QJsonObject makeError(const QString& cmd, const QString& message)
{
    QJsonObject msg;
    msg["cmd"] = cmd;
    msg["ok"] = false;
    msg["error"] = message;
    return msg;
}

} // namespace Protocol

QList<QByteArray> LineBuffer::append(const QByteArray& data)
{
    m_buffer.append(data);

    QList<QByteArray> lines;
    int start = 0;
    int pos;
    while ((pos = m_buffer.indexOf('\n', start)) != -1) {
        QByteArray line = m_buffer.mid(start, pos - start);
        if (line.endsWith('\r'))
            line.chop(1);
        if (!line.isEmpty())
            lines.append(line);
        start = pos + 1;
    }
    m_buffer.remove(0, start);

    // Защита от клиента, который шлёт бесконечную строку без '\n'.
    if (m_buffer.size() > MaxLineSize)
        m_buffer.clear();

    return lines;
}
