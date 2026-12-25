#pragma once

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Updates through pkg(8) (packages and, with pkgbase, FreeBSD itself) and
// boot environments through bectl(8): reading their output and the rules
// for the copies kept before each update.
namespace Freesbee::Helper::Updates {

// Copies made before updates are named freesbee-YYYY-MM-DD-HHMM; this many
// are kept (the user's own boot environments are never touched).
constexpr int keep = 3;
constexpr auto prefix = "freesbee-";

// `pkg upgrade -n`: { packages: [{ name, from, to, action, base }], download,
// restart }. action: upgrade, install, reinstall, remove, downgrade. base:
// part of FreeBSD itself (pkgbase, FreeBSD-*); restart: one of those
// changes, so the computer should restart afterwards.
QJsonObject parseUpgradePlan(const QString &output);

// `pkg upgrade -y`: whether FreeBSD itself changed (restart afterwards).
bool upgradedBase(const QString &output);

// `bectl list -H`: [{ name, now, next, space, created }].
QJsonArray parseBootEnvironments(const QString &output);

// Which of our copies to destroy so that, with one more, `keep` remain:
// the oldest freesbee-* ones, never the one running or chosen for next boot.
QStringList toPrune(const QJsonArray &bootEnvironments, int keep = Updates::keep);

QString newName(const QDateTime &when);
bool validName(const QString &name);

} // namespace Freesbee::Helper::Updates
