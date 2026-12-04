#include <QApplication>
#include <QTimer>
#include "game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("JewelMatch"));
    Game window;
    window.setWindowTitle(QStringLiteral("Jewel Match"));
    window.show();
    if (app.arguments().contains(QStringLiteral("--smoke-test")))
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    return app.exec();
}
