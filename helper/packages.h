#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// The Packages app's installs and removals through pkg(8): which names are
// accepted, and what is never removed from there.
namespace Freesbee::Helper::Packages {

// At most this many packages in one request.
constexpr int maxNames = 20;

// A package name as pkg prints it: letters, digits and . _ + -, not starting
// with "-" (it would read as an option).
bool validName(const QString &name);

// Why a plan (Updates::parseUpgradePlan of `pkg install -n` or `pkg delete
// -n`) must not go ahead, or "": removing FreeBSD itself (pkgbase), pkg, or
// Freesbee (it would take the desktop away while it runs).
QString refusal(const QJsonObject &plan, const QString &action);

// The asked-for names pkg says it cannot find ("No packages available to
// install matching 'x'", "No packages matched for pattern 'x'").
QJsonArray missing(const QString &output, const QStringList &names);

} // namespace Freesbee::Helper::Packages
