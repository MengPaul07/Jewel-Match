#include <QApplication>
#include <QTimer>
#include "game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("JewelMatch"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.4.0"));
    Game window;
    window.setWindowTitle(QStringLiteral("Jewel Match v1.4.0 · 冰域版"));
    window.show();
    if (app.arguments().contains(QStringLiteral("--smoke-test")))
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    return app.exec();
}
