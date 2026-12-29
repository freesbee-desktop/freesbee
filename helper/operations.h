#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

namespace Freesbee::Helper {

// Where operations act: the real system, or (dry run) a test copy.
struct Context
{
    QString wpaConf = QStringLiteral("/etc/wpa_supplicant.conf");
    QString wifiInterface;           // "" when there is no wlan(4) interface
    bool wifiUp = false;
    QString wifiAddress;             // its IPv4 address, "" when it has none
    QStringList wiredInterfaces;     // the cable (Ethernet) ports: "em0", "ue0", …
};

struct Command;
// More commands, decided from how one went: run right after it.
using Then = std::function<QList<Command>(bool ok, const QString &output)>;

// One program to run, by absolute path, with checked arguments.
struct Command
{
    QStringList argv;
    bool mayFail = false;            // its failure does not stop the operation
    QStringList fallback = {};       // run instead when it fails
    QList<int> okCodes = {};         // exit codes that also mean success (0 always does)
    int timeoutMinutes = 10;
    bool streams = false;            // its output goes to the client line by line, as it comes
    // Goes on when the client goes away: stopping pkg halfway would leave the
    // system half updated.
    bool keepRunning = false;
    Then then = {};
};

// What an operation does. Empty `error` means the request is valid.
struct Plan
{
    QString error;
    bool needsAuth = true;           // the user must have typed their password
    // Done first, as root, in the helper itself (file edits). Returns an
    // error, or "" to go on.
    std::function<QString()> apply;
    QList<Command> commands;
    // The reply's data, from the commands' standard output (one per command;
    // "" for one that failed or did not run).
    std::function<QJsonObject(const QStringList &outputs)> result;
};

// The fixed list of operations. Each one checks its arguments and turns them
// into a Plan; making the plan changes nothing. `op` unknown → an error.
Plan plan(const QString &op, const QJsonObject &args, const Context &context = {});

// Whether an operation exists (auth aside), for the error message.
bool known(const QString &op);

// Checks, exposed for tests.
bool validZone(const QString &zone, const QString &zoneinfoDir = QStringLiteral("/usr/share/zoneinfo"));
bool validHostName(const QString &name);
// Whether an interface name can be a cable port of the computer (not Wi-Fi,
// loopback, a bridge, tap, epair, VLAN, …). The same list as Settings'
// Network page (apps/settings/network.cpp).
bool wiredName(const QString &name);

// Replaces a root-only file in one step (a temporary file, then rename),
// after keeping the first original next to it as <path>.freesbee-backup.
QString replaceFile(const QString &path, const QByteArray &contents);

} // namespace Freesbee::Helper
