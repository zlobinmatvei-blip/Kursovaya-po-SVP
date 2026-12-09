#ifndef MUSICBRAINZ_TEST_HPP
#define MUSICBRAINZ_TEST_HPP

#include <QObject>

class MusicBrainzTest : public QObject
{
    Q_OBJECT
private slots:
    // Технические слоты
    void initTestCase();
    void init();

    void cleanupTestCase();
    void cleanup();

    // Тест-кейсы
    void testBuildUrl();
    void testBuildUrlEscapesQuotes();
    void testParseReleases();
    void testParseErrors();
};

#endif // MUSICBRAINZ_TEST_HPP
