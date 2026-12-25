#include <QCommandLineParser>
#include <QCoreApplication>

#include <cstdio>

#include "labwcconfig.h"

// freesbee-labwc-config [--template DIR] [--output DIR] [--reconfigure]
//
// Writes labwc's configuration from freesbee's files and settings.ini (see
// labwcconfig.h) and prints the directory to give labwc (-C). freesbee-session
// runs it before starting labwc; the shell does the same work itself when
// settings change.
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-labwc-config"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Writes labwc's configuration for freesbee."));
    parser.addHelpOption();
    const QCommandLineOption templ(QStringLiteral("template"), QStringLiteral("Files to start from."),
                                   QStringLiteral("dir"), Freesbee::LabwcConfig::templateDir());
    const QCommandLineOption output(QStringLiteral("output"), QStringLiteral("Where to write."),
                                    QStringLiteral("dir"), Freesbee::LabwcConfig::outputDir());
    const QCommandLineOption reconfigure(QStringLiteral("reconfigure"),
                                         QStringLiteral("Then ask the running labwc to reload it."));
    parser.addOptions({templ, output, reconfigure});
    parser.process(app);

    QString error;
    const QString out = parser.value(output);
    if (Freesbee::LabwcConfig::write(parser.value(templ), out, &error) == Freesbee::LabwcConfig::Result::Failed) {
        std::fprintf(stderr, "freesbee-labwc-config: %s\n", qPrintable(error));
        return 1;
    }
    if (parser.isSet(reconfigure))
        Freesbee::LabwcConfig::reconfigure();
    std::printf("%s\n", qPrintable(out));
    return 0;
}
