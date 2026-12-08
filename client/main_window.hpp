#ifndef MAIN_WINDOW_HPP
#define MAIN_WINDOW_HPP

#include "client_connection.hpp"
#include "record_dialog.hpp"
#include "record_table_model.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QPointer>
#include <QTableView>

// Главное окно: показывает таблицу и передаёт действия пользователя
// в ClientConnection. Логики каталога здесь нет.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(const QString& host, quint16 port, QWidget* parent = nullptr);

private slots:
    void onConnected();
    void onDisconnected();
    void onFailed(const QString& message);
    void onResponse(const QString& cmd, const QJsonObject& data);

    void refresh();
    void addRecord();
    void editRecord();
    void removeRecord();
    void reconnect();

private:
    void openDialog(const Record& initial, bool isEdit);

    QString m_host;
    quint16 m_port;
    ClientConnection m_connection;
    RecordTableModel m_model;
    QTableView* m_table;
    QLineEdit* m_search;
    QLabel* m_status;
    QPointer<RecordDialog> m_dialog;
};

#endif // MAIN_WINDOW_HPP
