#include <QCommandLineParser>
#include <QDir>
#include <QGuiApplication>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QStandardPaths>
#include <QTextStream>

#include <freesbee/application.h>

#include "shooter.h"

// freesbee-screenshot [toolbar|screen|region|window]
//
//   toolbar  the toolbar with every way to take one (the default)
//   screen   every screen at once, no questions (Super+Shift+3)
//   region   drag over the screen (Super+Shift+4)
//   window   pick an open window
//
// --file PATH saves there instead of following the options (screen, and
// window with --app-id, which takes the first window of that app): for
// scripts and the tests.
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-screenshot"));
    app.setOrganizationName(QStringLiteral("freesbee"));
    app.setDesktopFileName(QStringLiteral("freesbee-screenshot"));
    // The windows close before the picture is saved and copied.
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("mode"), QStringLiteral("toolbar (default), screen, region or window."));
    const QCommandLineOption fileOption(QStringLiteral("file"), QStringLiteral("Save to this PNG file."), QStringLiteral("path"));
    const QCommandLineOption appOption(QStringLiteral("app-id"), QStringLiteral("With window: the first window of this app."), QStringLiteral("id"));
    // Pretend pictures and windows: the interface without a compositor.
    const QCommandLineOption demoOption(QStringLiteral("demo"), QStringLiteral("Show the interface with made-up pictures."));
    parser.addOptions({fileOption, appOption, demoOption});
    parser.process(app);

    QString mode = parser.positionalArguments().value(0, QStringLiteral("toolbar"));
    static const QStringList modes{QStringLiteral("toolbar"), QStringLiteral("screen"), QStringLiteral("region"), QStringLiteral("window")};
    if (!modes.contains(mode)) {
        QTextStream(stderr) << "freesbee-screenshot: unknown mode " << mode << ", expected one of " << modes.join(QStringLiteral(", ")) << '\n';
        return 2;
    }
    const bool demo = parser.isSet(demoOption) || !qEnvironmentVariableIsEmpty("FREESBEE_SCREENSHOT");

    Shooter *shooter = Shooter::instance();
    shooter->setMode(mode);
    shooter->setDemo(demo);
    shooter->setFile(parser.value(fileOption));

    // Super+Shift+4 pressed twice opens one selection, not two.
    QLockFile lock(QDir(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation))
                       .filePath(QStringLiteral("freesbee-screenshot.lock")));
    if (mode != QLatin1String("screen") && !demo && !lock.tryLock(0))
        return 0;
    QObject::connect(shooter, &Shooter::finished, &app, [&lock] { lock.unlock(); });

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);   // translations too, for file names and notifications

    // From a script: no interface at all.
    if (!parser.value(fileOption).isEmpty() && mode != QLatin1String("region") && mode != QLatin1String("toolbar")) {
        int status = 0;
        QObject::connect(shooter, &Shooter::finished, &app, [shooter, &status] {
            if (!shooter->error().isEmpty()) {
                QTextStream(stderr) << "freesbee-screenshot: " << shooter->error() << '\n';
                status = 1;
            }
            QCoreApplication::exit(status);
        }, Qt::QueuedConnection);
        if (!shooter->available()) {
            QTextStream(stderr) << "freesbee-screenshot: " << shooter->error() << '\n';
            return 1;
        }
        if (mode == QLatin1String("screen")) {
            shooter->captureScreens(false);
        } else {
            if (!shooter->loadWindows()) {
                QTextStream(stderr) << "freesbee-screenshot: no window to capture\n";
                return 1;
            }
            const QVariantList windows = shooter->windows();
            int index = parser.isSet(appOption) ? -1 : 0;
            for (int i = 0; i < windows.size() && index < 0; ++i) {
                if (windows.at(i).toMap().value(QStringLiteral("appId")).toString() == parser.value(appOption))
                    index = i;
            }
            if (index < 0) {
                QTextStream(stderr) << "freesbee-screenshot: no window of " << parser.value(appOption) << '\n';
                return 1;
            }
            shooter->captureWindow(index, false);
        }
        return app.exec();
    }

    engine.addImageProvider(QStringLiteral("screenshot"), new ShotProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Freesbee.Screenshot", "Main");
    return app.exec();
}
