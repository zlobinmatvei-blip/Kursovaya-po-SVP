#ifndef CATALOG_HPP
#define CATALOG_HPP

#include "record.hpp"

#include <QList>
#include <QMap>
#include <QObject>
#include <optional>

enum class SortField
{
    Artist,
    Title,
    Year,
    Genre
};

// Каталог пластинок: хранение и бизнес-правила, без сети и без GUI.
class Catalog : public QObject
{
    Q_OBJECT
public:
    explicit Catalog(QObject* parent = nullptr);

    // Добавляет запись. Возвращает присвоенный id или -1, если запись
    // некорректна либо такая же (исполнитель + название + год) уже есть.
    int add(Record record);
    bool remove(int id);
    // Заменяет запись с указанным id. false: id не найден, запись
    // некорректна или совпадает с другой записью каталога.
    bool update(int id, Record record);

    std::optional<Record> get(int id) const;
    QList<Record> all() const { return m_records; }
    int count() const { return m_records.size(); }

    // Поиск по подстроке (без учёта регистра) в исполнителе, названии и жанре.
    // Пустой запрос возвращает все записи.
    QList<Record> search(const QString& query) const;
    QList<Record> sortedBy(SortField field, bool ascending = true) const;
    // Жанр -> количество пластинок (пустой жанр учитывается как "Не указан").
    QMap<QString, int> countByGenre() const;

    // Полная замена содержимого (загрузка из файла). Некорректные записи
    // пропускаются, повторяющиеся и нулевые id переназначаются.
    void replaceAll(const QList<Record>& records);
    void clear();

signals:
    void changed();
    void recordAdded(int id);
    void recordRemoved(int id);

private:
    int indexOf(int id) const;
    bool hasDuplicate(const Record& r, int ignoreId) const;

    QList<Record> m_records;
    int m_nextId = 1;
};

#endif // CATALOG_HPP
