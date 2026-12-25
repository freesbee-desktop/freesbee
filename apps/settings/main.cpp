#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

// freesbee-settings [page]: Settings, at the page given (appearance,
// wallpaper, desktop, displays, keyboard, mouse, apps, datetime, about, wifi), so other parts of
// freesbee can open the right one ("Change Wallpaper…" on the desktop).
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-settings"));
    app.setApplicationDisplayName(QObject::tr("Settings"));
    app.setDesktopFileName(QStringLiteral("freesbee-settings"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Settings", "Main");

    return app.exec();
}
