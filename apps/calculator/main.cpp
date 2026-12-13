#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-calculator"));
    app.setDesktopFileName(QStringLiteral("freesbee-calculator"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Calculator", "Main");

    return app.exec();
}
