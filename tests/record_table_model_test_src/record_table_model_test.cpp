#include "record_table_model_test.hpp"
#include "record_table_model.hpp"
#include <QSignalSpy>
#include <QtTest>

void RecordTableModelTest::initTestCase() {}
void RecordTableModelTest::init() {}
void RecordTableModelTest::cleanupTestCase() {}
void RecordTableModelTest::cleanup() {}

namespace
{
QList<Record> sample()
{
    Record a("Pink Floyd", "The Wall", 1979, "Rock", "NM");
    a.setId(1);
    Record b("Unknown", "Demo", 0);
    b.setId(2);
    return {a, b};
}
} // namespace

void RecordTableModelTest::testEmpty()
{
    RecordTableModel model;
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.columnCount(), int(RecordTableModel::ColumnCount));
    QVERIFY(!model.data(model.index(0, 0)).isValid());
}

void RecordTableModelTest::testData()
{
    RecordTableModel model;
    model.setRecords(sample());
    QCOMPARE(model.rowCount(), 2);

    QCOMPARE(model.data(model.index(0, RecordTableModel::ColArtist)).toString(),
             QStringLiteral("Pink Floyd"));
    QCOMPARE(model.data(model.index(0, RecordTableModel::ColTitle)).toString(),
             QStringLiteral("The Wall"));
    QCOMPARE(model.data(model.index(0, RecordTableModel::ColYear)).toInt(), 1979);
    QCOMPARE(model.data(model.index(0, RecordTableModel::ColGenre)).toString(),
             QStringLiteral("Rock"));
    QCOMPARE(model.data(model.index(0, RecordTableModel::ColCondition)).toString(),
             QStringLiteral("NM"));

    // Год 0 показывается пустой ячейкой
    QVERIFY(model.data(model.index(1, RecordTableModel::ColYear)).toString().isEmpty());

    // Не DisplayRole - нет данных
    QVERIFY(!model.data(model.index(0, 0), Qt::EditRole).isValid());
    // Дочерних строк у плоской таблицы нет
    QCOMPARE(model.rowCount(model.index(0, 0)), 0);
}

void RecordTableModelTest::testHeaders()
{
    RecordTableModel model;
    QCOMPARE(model.headerData(RecordTableModel::ColArtist, Qt::Horizontal).toString(),
             QStringLiteral("Исполнитель"));
    QCOMPARE(model.headerData(RecordTableModel::ColYear, Qt::Horizontal).toString(),
             QStringLiteral("Год"));
    QVERIFY(!model.headerData(0, Qt::Vertical).isValid());
    QVERIFY(!model.headerData(99, Qt::Horizontal).isValid());
}

void RecordTableModelTest::testRecordAt()
{
    RecordTableModel model;
    model.setRecords(sample());

    QCOMPARE(model.recordAt(0).id(), 1);
    QCOMPARE(model.recordAt(1).artist(), QStringLiteral("Unknown"));
    QCOMPARE(model.recordAt(5).id(), 0);
    QCOMPARE(model.recordAt(-1).id(), 0);
}

void RecordTableModelTest::testResetSignal()
{
    RecordTableModel model;
    QSignalSpy resetSpy(&model, &QAbstractItemModel::modelReset);
    model.setRecords(sample());
    QCOMPARE(resetSpy.count(), 1);
    model.setRecords({});
    QCOMPARE(resetSpy.count(), 2);
    QCOMPARE(model.rowCount(), 0);
}
