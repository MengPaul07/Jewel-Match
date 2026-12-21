#include <QApplication>
#include <QTimer>
#include "game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("JewelMatch"));
    QCoreApplication::setApplicationVersion(QStringLiteral("1.2.0"));
    Game window;
    window.setWindowTitle(QStringLiteral("Jewel Match v1.2.0 · 科幻播报版"));
    window.show();
    if (app.arguments().contains(QStringLiteral("--smoke-test")))
        QTimer::singleShot(0, &app, &QCoreApplication::quit);
    return app.exec();
}
