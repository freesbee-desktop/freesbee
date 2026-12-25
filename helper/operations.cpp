#include "operations.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonValue>
#include <QRegularExpression>

namespace Freesbee::Helper {

namespace {

const QString tzsetup = QStringLiteral("/usr/sbin/tzsetup");
const QString sysrc = QStringLiteral("/usr/sbin/sysrc");
const QString service = QStringLiteral("/usr/sbin/service");
const QString hostname = QStringLiteral("/bin/hostname");

Plan fail(const QString &error)
{
    return Plan{error, {}};
}

Plan timezoneSet(const QJsonObject &args)
{
    const QString zone = args.value(QStringLiteral("zone")).toString();
    if (!validZone(zone))
        return fail(QStringLiteral("unknown time zone"));
    // With a zone name tzsetup asks nothing: it copies the zone file to
    // /etc/localtime and records the name in /var/db/zoneinfo.
    return Plan{{}, {{tzsetup, zone}}};
}

Plan ntpSet(const QJsonObject &args)
{
    const QJsonValue enabled = args.value(QStringLiteral("enabled"));
    if (!enabled.isBool())
        return fail(QStringLiteral("enabled must be true or false"));
    if (enabled.toBool()) {
        return Plan{{}, {
            {sysrc, QStringLiteral("ntpd_enable=YES"), QStringLiteral("ntpd_sync_on_start=YES")},
            {service, QStringLiteral("ntpd"), QStringLiteral("restart")},
        }};
    }
    return Plan{{}, {
        {sysrc, QStringLiteral("ntpd_enable=NO")},
        {service, QStringLiteral("ntpd"), QStringLiteral("onestop")},
    }};
}

Plan hostnameSet(const QJsonObject &args)
{
    const QString name = args.value(QStringLiteral("name")).toString();
    if (!validHostName(name))
        return fail(QStringLiteral("not a valid computer name"));
    return Plan{{}, {
        {sysrc, QStringLiteral("hostname=") + name},
        {hostname, name},
    }};
}

} // namespace

bool validZone(const QString &zone, const QString &zoneinfoDir)
{
    // Area/City (or Area/Region/City), letters, digits and _ + -: no "..",
    // no leading "/", nothing a path could escape with.
    static const QRegularExpression shape(
        QStringLiteral("^[A-Za-z][A-Za-z0-9_+-]*(/[A-Za-z0-9][A-Za-z0-9_+-]*){0,2}$"));
    if (zone.size() > 64 || !shape.match(zone).hasMatch())
        return false;
    const QFileInfo file(QDir(zoneinfoDir).filePath(zone));
    return file.isFile() && !file.isSymLink();
}

bool validHostName(const QString &name)
{
    // RFC 1123: labels of letters, digits and "-", not starting or ending
    // with "-", at most 63 each and 253 in all.
    static const QRegularExpression label(QStringLiteral("^[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?$"));
    if (name.isEmpty() || name.size() > 253)
        return false;
    const QStringList labels = name.split(u'.');
    for (const QString &part : labels) {
        if (!label.match(part).hasMatch())
            return false;
    }
    return true;
}

bool known(const QString &op)
{
    return op == QLatin1String("timezone.set") || op == QLatin1String("ntp.set")
        || op == QLatin1String("hostname.set");
}

Plan plan(const QString &op, const QJsonObject &args)
{
    if (op == QLatin1String("timezone.set"))
        return timezoneSet(args);
    if (op == QLatin1String("ntp.set"))
        return ntpSet(args);
    if (op == QLatin1String("hostname.set"))
        return hostnameSet(args);
    return fail(QStringLiteral("unknown operation"));
}

} // namespace Freesbee::Helper
