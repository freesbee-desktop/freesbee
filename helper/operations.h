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
};

// One program to run, by absolute path, with checked arguments.
struct Command
{
    QStringList argv;
    bool mayFail = false;            // its failure does not stop the operation
    QStringList fallback;            // run instead when it fails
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

// Replaces a root-only file in one step (a temporary file, then rename),
// after keeping the first original next to it as <path>.freesbee-backup.
QString replaceFile(const QString &path, const QByteArray &contents);

} // namespace Freesbee::Helper
