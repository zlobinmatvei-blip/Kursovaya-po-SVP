#include "musicbrainz_test.hpp"
#include "musicbrainz_provider.hpp"
#include <QJsonObject>
#include <QUrlQuery>
#include <QtTest>

void MusicBrainzTest::initTestCase() {}
void MusicBrainzTest::init() {}
void MusicBrainzTest::cleanupTestCase() {}
void MusicBrainzTest::cleanup() {}

void MusicBrainzTest::testBuildUrl()
{
    const QUrl url = MusicBrainzProvider::buildUrl("Pink Floyd", "The Wall");
    QCOMPARE(url.host(), QStringLiteral("musicbrainz.org"));
    QCOMPARE(url.scheme(), QStringLiteral("https"));
    QCOMPARE(url.path(), QStringLiteral("/ws/2/release/"));

    const QUrlQuery q(url);
    QCOMPARE(q.queryItemValue("fmt"), QStringLiteral("json"));
    QCOMPARE(q.queryItemValue("limit"), QStringLiteral("5"));
    const QString lucene = q.queryItemValue("query", QUrl::FullyDecoded);
    QVERIFY(lucene.contains("release:\"The Wall\""));
    QVERIFY(lucene.contains("artist:\"Pink Floyd\""));
    QVERIFY(lucene.contains(" AND "));

    // Только исполнитель: условие по релизу не добавляется
    const QUrlQuery onlyArtist(MusicBrainzProvider::buildUrl("Queen", ""));
    const QString l2 = onlyArtist.queryItemValue("query", QUrl::FullyDecoded);
    QVERIFY(l2.contains("artist:\"Queen\""));
    QVERIFY(!l2.contains("release:"));
    QVERIFY(!l2.contains("AND"));
}

void MusicBrainzTest::testBuildUrlEscapesQuotes()
{
    const QUrlQuery q(MusicBrainzProvider::buildUrl("A\"B", "C\\D"));
    const QString lucene = q.queryItemValue("query", QUrl::FullyDecoded);
    QVERIFY(lucene.contains("artist:\"AB\""));
    QVERIFY(lucene.contains("release:\"CD\""));
}

void MusicBrainzTest::testParseReleases()
{
    const QByteArray json = R"({
      "created": "2026-01-01T00:00:00Z",
      "count": 2,
      "releases": [
        {"id": "id-1", "title": "The Wall", "date": "1979-11-30",
         "artist-credit": [{"name": "Pink Floyd", "joinphrase": ""}]},
        {"id": "id-2", "title": "Collab", "date": "2001",
         "artist-credit": [{"name": "A", "joinphrase": " & "}, {"name": "B"}]},
        {"id": "id-3", "title": "No date"}
      ]
    })";

    QString error;
    const QJsonArray result = MusicBrainzProvider::parseReleases(json, &error);
    QVERIFY(error.isEmpty());
    QCOMPARE(int(result.size()), 3);

    const QJsonObject first = result.at(0).toObject();
    QCOMPARE(first.value("artist").toString(), QStringLiteral("Pink Floyd"));
    QCOMPARE(first.value("title").toString(), QStringLiteral("The Wall"));
    QCOMPARE(first.value("year").toInt(), 1979);
    QCOMPARE(first.value("mbid").toString(), QStringLiteral("id-1"));

    // Несколько исполнителей склеиваются через joinphrase
    QCOMPARE(result.at(1).toObject().value("artist").toString(), QStringLiteral("A & B"));
    QCOMPARE(result.at(1).toObject().value("year").toInt(), 2001);

    // Нет даты и исполнителя - пустые значения, но разбор не падает
    QCOMPARE(result.at(2).toObject().value("year").toInt(), 0);
    QVERIFY(result.at(2).toObject().value("artist").toString().isEmpty());

    // Пустой список релизов - не ошибка
    QVERIFY(MusicBrainzProvider::parseReleases("{\"releases\": []}", &error).isEmpty());
    QVERIFY(error.isEmpty());
}

void MusicBrainzTest::testParseErrors()
{
    QString error;
    QVERIFY(MusicBrainzProvider::parseReleases("not json", &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(MusicBrainzProvider::parseReleases("{\"error\": \"Bad request\"}", &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(MusicBrainzProvider::parseReleases("[1,2]", &error).isEmpty());
    QVERIFY(!error.isEmpty());
}
