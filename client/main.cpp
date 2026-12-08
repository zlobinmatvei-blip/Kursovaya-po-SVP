#include "main_window.hpp"

#include <QApplication>

// Запуск: vinyl_client [хост] [порт]
int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    const QString host = argc > 1 ? QString(argv[1]) : QStringLiteral("localhost");
    const quint16 port = argc > 2 ? QString(argv[2]).toUShort() : 9999;

    MainWindow window(host, port);
    window.show();
    return app.exec();
}
