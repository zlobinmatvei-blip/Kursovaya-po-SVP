#include "record.hpp"

Record::Record(const QString& artist, const QString& title, int year,
               const QString& genre, const QString& condition,
               const QString& notes, const QString& mbid)
    : m_artist(artist.trimmed()),
      m_title(title.trimmed()),
      m_year(year),
      m_genre(genre.trimmed()),
      m_condition(condition.trimmed()),
      m_notes(notes.trimmed()),
      m_mbid(mbid.trimmed())
{
}

bool Record::isValid() const
{
    if (m_artist.isEmpty() || m_title.isEmpty())
        return false;
    if (m_year == 0)
        return true;
    return m_year >= MinYear && m_year <= MaxYear;
}

QJsonObject Record::toJson() const
{
    QJsonObject obj;
    obj["id"] = m_id;
    obj["artist"] = m_artist;
    obj["title"] = m_title;
    obj["year"] = m_year;
    obj["genre"] = m_genre;
    obj["condition"] = m_condition;
    obj["notes"] = m_notes;
    obj["mbid"] = m_mbid;
    return obj;
}

Record Record::fromJson(const QJsonObject& obj)
{
    Record r;
    r.m_id = obj.value("id").toInt(0);
    r.setArtist(obj.value("artist").toString());
    r.setTitle(obj.value("title").toString());
    r.m_year = obj.value("year").toInt(0);
    r.setGenre(obj.value("genre").toString());
    r.setCondition(obj.value("condition").toString());
    r.setNotes(obj.value("notes").toString());
    r.setMbid(obj.value("mbid").toString());
    return r;
}

QStringList Record::conditions()
{
    return {"M", "NM", "VG+", "VG", "G+", "G", "F", "P"};
}

bool Record::operator==(const Record& o) const
{
    return m_id == o.m_id && m_artist == o.m_artist && m_title == o.m_title
        && m_year == o.m_year && m_genre == o.m_genre
        && m_condition == o.m_condition && m_notes == o.m_notes
        && m_mbid == o.m_mbid;
}
