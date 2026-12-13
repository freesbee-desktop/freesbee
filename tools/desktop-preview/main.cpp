#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

// freesbee-preview: the desktop mocked up in one window from the real QML.
// Development tool only; not installed.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-preview"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Preview", "DesktopPreview");

    return app.exec();
}
