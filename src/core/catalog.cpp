#include "catalog.hpp"

#include <QSet>
#include <algorithm>

Catalog::Catalog(QObject* parent) : QObject(parent) {}

int Catalog::indexOf(int id) const
{
    for (int i = 0; i < m_records.size(); ++i) {
        if (m_records.at(i).id() == id)
            return i;
    }
    return -1;
}

bool Catalog::hasDuplicate(const Record& r, int ignoreId) const
{
    for (const Record& other : m_records) {
        if (other.id() == ignoreId)
            continue;
        if (other.year() == r.year()
            && other.artist().compare(r.artist(), Qt::CaseInsensitive) == 0
            && other.title().compare(r.title(), Qt::CaseInsensitive) == 0)
            return true;
    }
    return false;
}

int Catalog::add(Record record)
{
    if (!record.isValid() || hasDuplicate(record, 0))
        return -1;

    record.setId(m_nextId++);
    m_records.append(record);
    emit recordAdded(record.id());
    emit changed();
    return record.id();
}

bool Catalog::remove(int id)
{
    const int idx = indexOf(id);
    if (idx < 0)
        return false;

    m_records.removeAt(idx);
    emit recordRemoved(id);
    emit changed();
    return true;
}

bool Catalog::update(int id, Record record)
{
    const int idx = indexOf(id);
    if (idx < 0 || !record.isValid() || hasDuplicate(record, id))
        return false;

    record.setId(id);
    m_records[idx] = record;
    emit changed();
    return true;
}

std::optional<Record> Catalog::get(int id) const
{
    const int idx = indexOf(id);
    if (idx < 0)
        return std::nullopt;
    return m_records.at(idx);
}

QList<Record> Catalog::search(const QString& query) const
{
    const QString q = query.trimmed();
    if (q.isEmpty())
        return m_records;

    QList<Record> result;
    for (const Record& r : m_records) {
        if (r.artist().contains(q, Qt::CaseInsensitive)
            || r.title().contains(q, Qt::CaseInsensitive)
            || r.genre().contains(q, Qt::CaseInsensitive))
            result.append(r);
    }
    return result;
}

QList<Record> Catalog::sortedBy(SortField field, bool ascending) const
{
    QList<Record> result = m_records;
    auto less = [field](const Record& a, const Record& b) {
        switch (field) {
        case SortField::Artist:
            return a.artist().compare(b.artist(), Qt::CaseInsensitive) < 0;
        case SortField::Title:
            return a.title().compare(b.title(), Qt::CaseInsensitive) < 0;
        case SortField::Year:
            return a.year() < b.year();
        case SortField::Genre:
            return a.genre().compare(b.genre(), Qt::CaseInsensitive) < 0;
        }
        return false;
    };

    if (ascending)
        std::stable_sort(result.begin(), result.end(), less);
    else
        std::stable_sort(result.begin(), result.end(),
                         [&less](const Record& a, const Record& b) { return less(b, a); });
    return result;
}

QMap<QString, int> Catalog::countByGenre() const
{
    QMap<QString, int> stats;
    for (const Record& r : m_records) {
        const QString genre = r.genre().isEmpty() ? QStringLiteral("Не указан") : r.genre();
        stats[genre] += 1;
    }
    return stats;
}

void Catalog::replaceAll(const QList<Record>& records)
{
    m_records.clear();
    QSet<int> used;
    int maxId = 0;

    // Первый проход: оставляем корректные записи с уникальными положительными id.
    QList<Record> needId;
    for (const Record& r : records) {
        if (!r.isValid())
            continue;
        if (r.id() > 0 && !used.contains(r.id())) {
            used.insert(r.id());
            maxId = std::max(maxId, r.id());
            m_records.append(r);
        } else {
            needId.append(r);
        }
    }
    // Второй проход: записям без нормального id выдаём новые.
    for (Record r : needId) {
        r.setId(++maxId);
        m_records.append(r);
    }
    m_nextId = maxId + 1;
    emit changed();
}

void Catalog::clear()
{
    m_records.clear();
    m_nextId = 1;
    emit changed();
}
