#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

// freesbee-text-editor [file…]: the text editor, with each file in a tab
// (paths or file:// URLs, as xdg-open passes them; a path that does not
// exist yet opens empty and is made on the first save).
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-text-editor"));
    app.setDesktopFileName(QStringLiteral("freesbee-text-editor"));

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    // After prepareEngine, which loads the translation.
    app.setApplicationDisplayName(QObject::tr("Text Editor"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.TextEditor", "Main");

    return app.exec();
}
