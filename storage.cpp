#include "storage.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace Storage
{
namespace
{
void setError(QString* error, const QString& text)
{
    if (error)
        *error = text;
}
} // namespace

bool save(const QString& path, const QList<Record>& records, QString* error)
{
    QJsonArray array;
    for (const Record& r : records)
        array.append(r.toJson());

    QJsonObject root;
    root["version"] = 1;
    root["records"] = array;

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, file.errorString());
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        setError(error, file.errorString());
        return false;
    }
    return true;
}

bool load(const QString& path, QList<Record>& records, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        setError(error, parseError.errorString());
        return false;
    }
    if (!doc.isObject() || !doc.object().value("records").isArray()) {
        setError(error, QStringLiteral("Неверный формат файла каталога"));
        return false;
    }

    records.clear();
    const QJsonArray array = doc.object().value("records").toArray();
    for (const QJsonValue& v : array) {
        const Record r = Record::fromJson(v.toObject());
        if (r.isValid())
            records.append(r);
    }
    return true;
}

} // namespace Storage
