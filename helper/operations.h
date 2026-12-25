#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace Freesbee::Helper {

// What an operation does: the programs to run, one after the other, by
// absolute path and with their arguments already checked. Empty `error`
// means the request is valid.
struct Plan
{
    QString error;
    QList<QStringList> commands;   // each: program (absolute), arguments…
};

// The fixed list of operations. Each one checks its arguments and turns them
// into a Plan; nothing here runs anything. `op` unknown → an error.
Plan plan(const QString &op, const QJsonObject &args);

// Whether an operation exists (auth aside), for the error message.
bool known(const QString &op);

// Checks, exposed for tests.
bool validZone(const QString &zone, const QString &zoneinfoDir = QStringLiteral("/usr/share/zoneinfo"));
bool validHostName(const QString &name);

} // namespace Freesbee::Helper
