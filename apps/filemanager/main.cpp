#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

// freesbee-filemanager [folder]: Files, at the folder given (a path or a
// file:// URL, as xdg-open passes it) or at home.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-filemanager"));
    app.setApplicationDisplayName(QObject::tr("Files"));
    app.setDesktopFileName(QStringLiteral("freesbee-filemanager"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.FileManager", "Main");

    return app.exec();
}
