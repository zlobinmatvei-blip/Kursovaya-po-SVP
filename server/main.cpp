#include "catalog.hpp"
#include "musicbrainz_provider.hpp"
#include "server.hpp"
#include "storage.hpp"

#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>

// Запуск: vinyl_server [порт] [файл каталога]
int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    const quint16 port = argc > 1 ? QString(argv[1]).toUShort() : 9999;
    const QString path = argc > 2 ? QString(argv[2]) : QStringLiteral("catalog.json");

    Catalog catalog;
    if (QFileInfo::exists(path)) {
        QList<Record> records;
        QString error;
        if (Storage::load(path, records, &error))
            catalog.replaceAll(records);
        else
            qWarning() << "Cannot load" << path << ":" << error;
    }

    MusicBrainzProvider provider;
    Server server(&catalog, &provider);
    server.setStoragePath(path); // после загрузки, чтобы не перезаписывать файл зря
    if (!server.open(port))
        return 1;

    return app.exec();
}
