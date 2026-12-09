#include "record_table_model.hpp"

RecordTableModel::RecordTableModel(QObject* parent) : QAbstractTableModel(parent) {}

void RecordTableModel::setRecords(const QList<Record>& records)
{
    beginResetModel();
    m_records = records;
    endResetModel();
}

Record RecordTableModel::recordAt(int row) const
{
    if (row < 0 || row >= m_records.size())
        return Record();
    return m_records.at(row);
}

int RecordTableModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_records.size());
}

int RecordTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant RecordTableModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_records.size() || role != Qt::DisplayRole)
        return QVariant();

    const Record& r = m_records.at(index.row());
    switch (index.column()) {
    case ColArtist:
        return r.artist();
    case ColTitle:
        return r.title();
    case ColYear:
        return r.year() == 0 ? QVariant(QString()) : QVariant(r.year());
    case ColGenre:
        return r.genre();
    case ColCondition:
        return r.condition();
    default:
        return QVariant();
    }
}

QVariant RecordTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal)
        return QVariant();

    switch (section) {
    case ColArtist:
        return QStringLiteral("Исполнитель");
    case ColTitle:
        return QStringLiteral("Альбом");
    case ColYear:
        return QStringLiteral("Год");
    case ColGenre:
        return QStringLiteral("Жанр");
    case ColCondition:
        return QStringLiteral("Состояние");
    default:
        return QVariant();
    }
}
