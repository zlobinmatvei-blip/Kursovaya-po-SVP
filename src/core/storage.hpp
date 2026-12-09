#ifndef STORAGE_HPP
#define STORAGE_HPP

#include "record.hpp"

#include <QList>
#include <QString>

// Хранение каталога в JSON-файле: {"version": 1, "records": [...]}.
namespace Storage
{
// Атомарная запись (через временный файл). false и текст ошибки при неудаче.
bool save(const QString& path, const QList<Record>& records, QString* error = nullptr);

// Чтение. Некорректные записи пропускаются. false: файла нет, это не JSON
// или в нём нет массива "records".
bool load(const QString& path, QList<Record>& records, QString* error = nullptr);
} // namespace Storage

#endif // STORAGE_HPP
