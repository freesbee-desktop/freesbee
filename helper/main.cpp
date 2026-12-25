#include <QCommandLineParser>
#include <QCoreApplication>

#include <csignal>
#include <cstdio>
#include <sys/stat.h>
#include <syslog.h>
#include <unistd.h>

#include "server.h"

// freesbee-helperd: does the few system changes freesbee's Settings needs
// (time zone, automatic time, computer name…) for users of one group, after
// they type their password. See notes/helper.md for the design.
//
// Started by rc.d as root (freesbee_helperd_enable=YES). For tests:
//   freesbee-helperd --socket /tmp/h.sock --dry-run
int main(int argc, char *argv[])
{
    // Files it makes (the socket) start private.
    umask(077);

    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-helperd"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("freesbee's privileged helper."));
    parser.addHelpOption();
    const QCommandLineOption socket(QStringLiteral("socket"), QStringLiteral("Socket path."), QStringLiteral("path"));
    const QCommandLineOption group(QStringLiteral("group"), QStringLiteral("Group allowed to connect (default wheel)."),
                                   QStringLiteral("group"));
    const QCommandLineOption dryRun(QStringLiteral("dry-run"), QStringLiteral("Run nothing; log what would run."));
    parser.addOptions({socket, group, dryRun});
    parser.process(app);

    Freesbee::Helper::Options options;
    if (parser.isSet(socket))
        options.socketPath = parser.value(socket);
    if (parser.isSet(group))
        options.group = parser.value(group);
    options.dryRun = parser.isSet(dryRun);
    if (options.dryRun) {
        options.wpaConf = qEnvironmentVariable("FREESBEE_HELPER_WPA_CONF");
        options.wifiInterface = qEnvironmentVariable("FREESBEE_HELPER_WIFI_INTERFACE");
        options.fakeRoot = qEnvironmentVariable("FREESBEE_HELPER_FAKE_ROOT");
    }
    options.pamService = qEnvironmentVariable("FREESBEE_HELPER_PAM_SERVICE", options.pamService);

    if (!options.dryRun && geteuid() != 0) {
        std::fprintf(stderr, "freesbee-helperd: must run as root (or with --dry-run)\n");
        return 1;
    }
    // A dry run still edits files (wpa_supplicant.conf) and lets anyone who
    // can reach the socket in: only for tests, never as root.
    if (options.dryRun && geteuid() == 0) {
        std::fprintf(stderr, "freesbee-helperd: --dry-run is for tests and does not run as root\n");
        return 1;
    }

    openlog("freesbee-helperd", LOG_PID | (options.dryRun ? LOG_PERROR : 0), LOG_AUTH);
    // A client that goes away mid-write must not kill the helper.
    std::signal(SIGPIPE, SIG_IGN);

    Freesbee::Helper::Server server(options);
    if (!server.start())
        return 1;
    return app.exec();
}
