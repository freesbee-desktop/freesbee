#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

#include "measure.h"

// freesbee-desktop-preview: the desktop mocked up in one window from the real QML.
// Development tool only; not installed.
int main(int argc, char *argv[])
{
    Measure::start();

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-desktop-preview"));
    Measure::mark("app");

    // --measure <file>: write startup, memory and object counts to <file>.
    const QStringList args = app.arguments();
    const int measureAt = args.indexOf(QStringLiteral("--measure"));
    const QString measureFile = measureAt >= 0 && measureAt + 1 < args.size() ? args[measureAt + 1] : QString();
    if (measureAt >= 0 && measureFile.isEmpty()) {
        qCritical("freesbee-desktop-preview: --measure needs a file name");
        return 2;
    }

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    Measure::mark("engine");

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Preview", "DesktopPreview");
    Measure::mark("qml");

    if (!measureFile.isEmpty())
        Measure::finish(engine, measureFile);

    return app.exec();
}
