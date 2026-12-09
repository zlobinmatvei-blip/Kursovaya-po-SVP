#ifndef RECORD_TABLE_MODEL_HPP
#define RECORD_TABLE_MODEL_HPP

#include "record.hpp"

#include <QAbstractTableModel>
#include <QList>

// Модель таблицы для QTableView. Только отображает записи, ничего не хранит
// сама и не знает о сети.
class RecordTableModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column { ColArtist = 0, ColTitle, ColYear, ColGenre, ColCondition, ColumnCount };

    explicit RecordTableModel(QObject* parent = nullptr);

    void setRecords(const QList<Record>& records);
    // Запись в строке row; для неверной строки - пустая запись (id 0).
    Record recordAt(int row) const;

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

private:
    QList<Record> m_records;
};

#endif // RECORD_TABLE_MODEL_HPP
