#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

// freesbee-settings [page]: Settings, at the page given (wifi, appearance,
// wallpaper, desktop, displays, energy, keyboard, mouse, apps, datetime,
// updates, about, freebsd), so other parts of freesbee can open the right one ("Change
// Wallpaper…" on the desktop, Wi-Fi in quick settings).
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-settings"));
    app.setDesktopFileName(QStringLiteral("freesbee-settings"));
    // One Settings window: a running one shows the page instead.
    if (Freesbee::openedElsewhere(QCoreApplication::arguments().mid(1)))
        return 0;

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    // After prepareEngine, which loads the translation.
    app.setApplicationDisplayName(QObject::tr("Settings"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Settings", "Main");

    return app.exec();
}
