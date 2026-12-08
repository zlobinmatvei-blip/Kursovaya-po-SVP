#include "main_window.hpp"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(const QString& host, quint16 port, QWidget* parent)
    : QMainWindow(parent), m_host(host), m_port(port)
{
    setWindowTitle(QStringLiteral("Каталог виниловых пластинок"));
    resize(760, 460);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(QStringLiteral("Поиск по исполнителю, альбому, жанру"));
    m_search->setClearButtonEnabled(true);

    m_table = new QTableView(this);
    m_table->setModel(&m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(RecordTableModel::ColArtist,
                                                      QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(RecordTableModel::ColTitle,
                                                      QHeaderView::Stretch);

    auto* addButton = new QPushButton(QStringLiteral("Добавить"), this);
    auto* editButton = new QPushButton(QStringLiteral("Изменить"), this);
    auto* removeButton = new QPushButton(QStringLiteral("Удалить"), this);
    auto* reconnectButton = new QPushButton(QStringLiteral("Переподключиться"), this);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(editButton);
    buttons->addWidget(removeButton);
    buttons->addStretch();
    buttons->addWidget(reconnectButton);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(m_search);
    layout->addWidget(m_table);
    layout->addLayout(buttons);
    setCentralWidget(central);

    m_status = new QLabel(this);
    statusBar()->addWidget(m_status);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRecord);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editRecord);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::removeRecord);
    connect(reconnectButton, &QPushButton::clicked, this, &MainWindow::reconnect);
    connect(m_search, &QLineEdit::returnPressed, this, &MainWindow::refresh);
    connect(m_search, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (text.isEmpty())
            refresh();
    });

    connect(&m_connection, &ClientConnection::connected, this, &MainWindow::onConnected);
    connect(&m_connection, &ClientConnection::disconnected, this, &MainWindow::onDisconnected);
    connect(&m_connection, &ClientConnection::failed, this, &MainWindow::onFailed);
    connect(&m_connection, &ClientConnection::response, this, &MainWindow::onResponse);

    reconnect();
}

void MainWindow::reconnect()
{
    m_status->setText(QStringLiteral("Подключение к %1:%2...").arg(m_host).arg(m_port));
    m_connection.connectToServer(m_host, m_port);
}

void MainWindow::onConnected()
{
    m_status->setText(QStringLiteral("Подключено к %1:%2").arg(m_host).arg(m_port));
    refresh();
}

void MainWindow::onDisconnected()
{
    m_status->setText(QStringLiteral("Соединение потеряно"));
}

void MainWindow::onFailed(const QString& message)
{
    statusBar()->showMessage(message, 6000);
}

void MainWindow::refresh()
{
    const QString query = m_search->text().trimmed();
    if (query.isEmpty())
        m_connection.requestList();
    else
        m_connection.requestSearch(query);
}

void MainWindow::onResponse(const QString& cmd, const QJsonObject& data)
{
    if (cmd == Protocol::CmdList || cmd == Protocol::CmdSearch) {
        QList<Record> records;
        const QJsonArray array = data.value("records").toArray();
        for (const QJsonValue& v : array)
            records.append(Record::fromJson(v.toObject()));
        m_model.setRecords(records);
        statusBar()->showMessage(QStringLiteral("Записей: %1").arg(records.size()), 3000);
    } else if (cmd == Protocol::CmdLookup) {
        if (m_dialog)
            m_dialog->setLookupResults(data.value("results").toArray());
    } else {
        // add / update / remove: обновляем таблицу
        refresh();
    }
}

void MainWindow::openDialog(const Record& initial, bool isEdit)
{
    auto* dialog = new RecordDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setRecord(initial);
    m_dialog = dialog;

    connect(dialog, &RecordDialog::lookupRequested, this,
            [this](const QString& artist, const QString& title) {
                m_connection.requestLookup(artist, title);
            });
    connect(dialog, &QDialog::accepted, this, [this, dialog, isEdit]() {
        const Record r = dialog->record();
        if (isEdit)
            m_connection.requestUpdate(r.id(), r);
        else
            m_connection.requestAdd(r);
    });
    dialog->open();
}

void MainWindow::addRecord()
{
    openDialog(Record(), false);
}

void MainWindow::editRecord()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, windowTitle(), QStringLiteral("Выберите запись в таблице."));
        return;
    }
    openDialog(m_model.recordAt(index.row()), true);
}

void MainWindow::removeRecord()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) {
        QMessageBox::information(this, windowTitle(), QStringLiteral("Выберите запись в таблице."));
        return;
    }
    const Record r = m_model.recordAt(index.row());
    const auto answer = QMessageBox::question(
        this, windowTitle(),
        QStringLiteral("Удалить «%1 - %2»?").arg(r.artist(), r.title()));
    if (answer == QMessageBox::Yes)
        m_connection.requestRemove(r.id());
}
