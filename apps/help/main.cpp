#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

#include "helplibrary.h"

// freesbee-help [page or app id]: freesbee-help, freesbee-help calculator,
// freesbee-help topics/updates.md.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-help"));
    app.setDesktopFileName(QStringLiteral("freesbee-help"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("page"), QStringLiteral("A help page or an app id."));
    parser.process(app);

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    const QStringList args = parser.positionalArguments();
    engine.singletonInstance<HelpLibrary *>("Freesbee.Help", "Help")->setStart(args.value(0));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Help", "Main");

    return app.exec();
}
