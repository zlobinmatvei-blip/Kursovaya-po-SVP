#ifndef RECORD_DIALOG_HPP
#define RECORD_DIALOG_HPP

#include "record.hpp"

#include <QComboBox>
#include <QDialog>
#include <QJsonArray>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>

// Диалог добавления/редактирования записи. Сам в сеть не ходит:
// кнопка поиска порождает сигнал lookupRequested, результаты приходят
// обратно через setLookupResults.
class RecordDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecordDialog(QWidget* parent = nullptr);

    void setRecord(const Record& record);
    Record record() const;
    void setLookupResults(const QJsonArray& results);

signals:
    void lookupRequested(const QString& artist, const QString& title);

public slots:
    void accept() override;

private slots:
    void onLookupClicked();
    void onResultChosen(QListWidgetItem* item);

private:
    int m_id = 0;
    QString m_mbid;
    QLineEdit* m_artist;
    QLineEdit* m_title;
    QSpinBox* m_year;
    QLineEdit* m_genre;
    QComboBox* m_condition;
    QLineEdit* m_notes;
    QListWidget* m_results;
};

#endif // RECORD_DIALOG_HPP
