#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <freesbee/application.h>

#include "packagecatalog.h"

// freesbee-packages [discover|installed|<package>]
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-packages"));
    app.setDesktopFileName(QStringLiteral("freesbee-packages"));

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("page"), QStringLiteral("discover, installed, or a package name."));
    parser.process(app);
    if (Freesbee::openedElsewhere(parser.positionalArguments()))
        return 0;

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    // After prepareEngine, which loads the translation.
    app.setApplicationDisplayName(QObject::tr("Packages"));
    if (const QString page = parser.positionalArguments().value(0); !page.isEmpty())
        engine.singletonInstance<PackageCatalog *>("Freesbee.Packages", "Packages")->setStartPage(page);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Packages", "Main");

    return app.exec();
}
