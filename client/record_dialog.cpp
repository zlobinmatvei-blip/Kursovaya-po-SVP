#include "record_dialog.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

RecordDialog::RecordDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Пластинка"));

    m_artist = new QLineEdit(this);
    m_title = new QLineEdit(this);
    m_year = new QSpinBox(this);
    m_year->setRange(0, Record::MaxYear);
    m_year->setSpecialValueText(QStringLiteral("не указан"));
    m_genre = new QLineEdit(this);
    m_condition = new QComboBox(this);
    m_condition->addItem(QString());
    m_condition->addItems(Record::conditions());
    m_notes = new QLineEdit(this);

    auto* lookupButton = new QPushButton(QStringLiteral("Найти в MusicBrainz"), this);
    m_results = new QListWidget(this);
    m_results->setVisible(false);

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Исполнитель:"), m_artist);
    form->addRow(QStringLiteral("Альбом:"), m_title);
    form->addRow(QStringLiteral("Год:"), m_year);
    form->addRow(QStringLiteral("Жанр:"), m_genre);
    form->addRow(QStringLiteral("Состояние:"), m_condition);
    form->addRow(QStringLiteral("Заметки:"), m_notes);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(lookupButton);
    layout->addWidget(m_results);
    layout->addWidget(buttons);

    connect(lookupButton, &QPushButton::clicked, this, &RecordDialog::onLookupClicked);
    connect(m_results, &QListWidget::itemActivated, this, &RecordDialog::onResultChosen);
    connect(buttons, &QDialogButtonBox::accepted, this, &RecordDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &RecordDialog::reject);
}

void RecordDialog::setRecord(const Record& r)
{
    m_id = r.id();
    m_mbid = r.mbid();
    m_artist->setText(r.artist());
    m_title->setText(r.title());
    m_year->setValue(r.year());
    m_genre->setText(r.genre());
    m_condition->setCurrentText(r.condition());
    m_notes->setText(r.notes());
}

Record RecordDialog::record() const
{
    Record r(m_artist->text(), m_title->text(), m_year->value(), m_genre->text(),
             m_condition->currentText(), m_notes->text(), m_mbid);
    r.setId(m_id);
    return r;
}

void RecordDialog::setLookupResults(const QJsonArray& results)
{
    m_results->clear();
    for (const QJsonValue& v : results) {
        const QJsonObject o = v.toObject();
        const int year = o.value("year").toInt();
        const QString text = QStringLiteral("%1 - %2 (%3)")
                                 .arg(o.value("artist").toString(), o.value("title").toString(),
                                      year > 0 ? QString::number(year) : QStringLiteral("?"));
        auto* item = new QListWidgetItem(text, m_results);
        item->setData(Qt::UserRole, QVariant::fromValue(o));
    }
    m_results->setVisible(true);
    if (results.isEmpty())
        new QListWidgetItem(QStringLiteral("Ничего не найдено"), m_results);
}

void RecordDialog::onLookupClicked()
{
    emit lookupRequested(m_artist->text(), m_title->text());
}

void RecordDialog::onResultChosen(QListWidgetItem* item)
{
    const QJsonObject o = item->data(Qt::UserRole).toJsonObject();
    if (o.isEmpty())
        return;
    m_artist->setText(o.value("artist").toString());
    m_title->setText(o.value("title").toString());
    m_year->setValue(o.value("year").toInt());
    m_mbid = o.value("mbid").toString();
}

void RecordDialog::accept()
{
    if (!record().isValid()) {
        QMessageBox::warning(this, windowTitle(),
                             QStringLiteral("Укажите исполнителя и название. Год: 0 или от %1 до %2.")
                                 .arg(Record::MinYear)
                                 .arg(Record::MaxYear));
        return;
    }
    QDialog::accept();
}
