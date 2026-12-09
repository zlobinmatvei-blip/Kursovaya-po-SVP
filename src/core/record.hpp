#ifndef RECORD_HPP
#define RECORD_HPP

#include <QJsonObject>
#include <QString>
#include <QStringList>

// Запись каталога: одна виниловая пластинка.
class Record
{
public:
    static constexpr int MinYear = 1900;
    static constexpr int MaxYear = 2100;

    Record() = default;
    Record(const QString& artist, const QString& title, int year,
           const QString& genre = QString(), const QString& condition = QString(),
           const QString& notes = QString(), const QString& mbid = QString());

    int id() const { return m_id; }
    const QString& artist() const { return m_artist; }
    const QString& title() const { return m_title; }
    int year() const { return m_year; }
    const QString& genre() const { return m_genre; }
    const QString& condition() const { return m_condition; }
    const QString& notes() const { return m_notes; }
    const QString& mbid() const { return m_mbid; }

    void setId(int id) { m_id = id; }
    void setArtist(const QString& v) { m_artist = v.trimmed(); }
    void setTitle(const QString& v) { m_title = v.trimmed(); }
    void setYear(int v) { m_year = v; }
    void setGenre(const QString& v) { m_genre = v.trimmed(); }
    void setCondition(const QString& v) { m_condition = v.trimmed(); }
    void setNotes(const QString& v) { m_notes = v.trimmed(); }
    void setMbid(const QString& v) { m_mbid = v.trimmed(); }

    // Запись корректна, если заданы исполнитель и название,
    // а год либо не указан (0), либо лежит в диапазоне [MinYear, MaxYear].
    bool isValid() const;

    QJsonObject toJson() const;
    static Record fromJson(const QJsonObject& obj);

    // Допустимые обозначения состояния (шкала Goldmine).
    static QStringList conditions();

    bool operator==(const Record& other) const;
    bool operator!=(const Record& other) const { return !(*this == other); }

private:
    int m_id = 0;
    QString m_artist;
    QString m_title;
    int m_year = 0;
    QString m_genre;
    QString m_condition;
    QString m_notes;
    QString m_mbid;
};

#endif // RECORD_HPP
