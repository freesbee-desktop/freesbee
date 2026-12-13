#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("hello-freesbee"));
    // Must match the .desktop file name, so the shell can tie windows to the app.
    app.setDesktopFileName(QStringLiteral("hello-freesbee"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Hello", "Main");

    return app.exec();
}
