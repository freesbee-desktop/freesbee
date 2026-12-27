#include "operations.h"

#include "packages.h"
#include "updates.h"
#include "wificonf.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSaveFile>

#include <memory>

namespace Freesbee::Helper {

namespace {

const QString tzsetup = QStringLiteral("/usr/sbin/tzsetup");
const QString sysrc = QStringLiteral("/usr/sbin/sysrc");
const QString service = QStringLiteral("/usr/sbin/service");
const QString hostname = QStringLiteral("/bin/hostname");
const QString wpaCli = QStringLiteral("/usr/sbin/wpa_cli");
const QString ifconfig = QStringLiteral("/sbin/ifconfig");
const QString pkg = QStringLiteral("/usr/sbin/pkg");   // hands over to /usr/local/sbin/pkg
const QString bectl = QStringLiteral("/sbin/bectl");

Plan fail(const QString &error)
{
    Plan p;
    p.error = error;
    return p;
}

Plan run(QList<Command> commands, bool needsAuth = true)
{
    Plan p;
    p.commands = std::move(commands);
    p.needsAuth = needsAuth;
    return p;
}

// ---------------------------------------------------------------- System

Plan timezoneSet(const QJsonObject &args)
{
    const QString zone = args.value(QStringLiteral("zone")).toString();
    if (!validZone(zone))
        return fail(QStringLiteral("unknown time zone"));
    // With a zone name tzsetup asks nothing: it copies the zone file to
    // /etc/localtime and records the name in /var/db/zoneinfo.
    return run({{{tzsetup, zone}}});
}

Plan ntpSet(const QJsonObject &args)
{
    const QJsonValue enabled = args.value(QStringLiteral("enabled"));
    if (!enabled.isBool())
        return fail(QStringLiteral("enabled must be true or false"));
    if (enabled.toBool()) {
        return run({
            {{sysrc, QStringLiteral("ntpd_enable=YES"), QStringLiteral("ntpd_sync_on_start=YES")}},
            {{service, QStringLiteral("ntpd"), QStringLiteral("restart")}},
        });
    }
    return run({
        {{sysrc, QStringLiteral("ntpd_enable=NO")}},
        {{service, QStringLiteral("ntpd"), QStringLiteral("onestop")}},
    });
}

Plan hostnameSet(const QJsonObject &args)
{
    const QString name = args.value(QStringLiteral("name")).toString();
    if (!validHostName(name))
        return fail(QStringLiteral("not a valid computer name"));
    return run({
        {{sysrc, QStringLiteral("hostname=") + name}},
        {{hostname, name}},
    });
}

// ---------------------------------------------------------------- Wi-Fi
//
// Reading and choosing networks needs no password, as on macOS: the helper
// only lets in its group anyway. Networks are saved in wpa_supplicant.conf,
// which wpa_supplicant reads again on `wpa_cli reconfigure`.

QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QJsonArray savedList(const QString &conf)
{
    QJsonArray saved;
    const QList<QByteArray> names = Wifi::savedNetworks(readFile(conf));
    for (const QByteArray &ssid : names) {
        saved.append(QJsonObject{{QStringLiteral("ssid"), QString::fromLatin1(ssid.toHex())},
                                 {QStringLiteral("name"), Wifi::displayName(ssid)}});
    }
    return saved;
}

// wpa_cli talks to wpa_supplicant; when it is not running (no control
// socket), its rc.d script starts it again for the interface.
Command reconfigure(const QString &interface)
{
    return {{wpaCli, QStringLiteral("-i"), interface, QStringLiteral("reconfigure")}, false,
            {service, QStringLiteral("wpa_supplicant"), QStringLiteral("restart"), interface}};
}

Plan wifiStatus(const Context &context)
{
    if (context.wifiInterface.isEmpty()) {
        Plan p = run({}, false);
        p.result = [](const QStringList &) { return QJsonObject{{QStringLiteral("interface"), QString()}}; };
        return p;
    }
    Plan p = run({{{wpaCli, QStringLiteral("-i"), context.wifiInterface, QStringLiteral("status")}, true}}, false);
    p.result = [context](const QStringList &outputs) {
        QJsonObject status = Wifi::parseStatus(outputs.value(0));
        status.insert(QStringLiteral("interface"), context.wifiInterface);
        status.insert(QStringLiteral("enabled"), context.wifiUp);
        // wpa_cli does not always give the address: the interface does.
        if (status.value(QStringLiteral("address")).toString().isEmpty())
            status.insert(QStringLiteral("address"), context.wifiAddress);
        status.insert(QStringLiteral("saved"), savedList(context.wpaConf));
        return status;
    };
    return p;
}

Plan wifiScan(const Context &context)
{
    if (context.wifiInterface.isEmpty())
        return fail(QStringLiteral("no Wi-Fi device"));
    // "FAIL-BUSY" while a scan is already going on is fine.
    return run({{{wpaCli, QStringLiteral("-i"), context.wifiInterface, QStringLiteral("scan")}, true}}, false);
}

Plan wifiNetworks(const Context &context)
{
    if (context.wifiInterface.isEmpty())
        return fail(QStringLiteral("no Wi-Fi device"));
    Plan p = run({{{wpaCli, QStringLiteral("-i"), context.wifiInterface, QStringLiteral("scan_results")}, true}},
                 false);
    p.result = [](const QStringList &outputs) {
        return QJsonObject{{QStringLiteral("networks"), Wifi::parseScanResults(outputs.value(0))}};
    };
    return p;
}

Plan wifiPower(const QJsonObject &args, const Context &context)
{
    const QJsonValue enabled = args.value(QStringLiteral("enabled"));
    if (!enabled.isBool())
        return fail(QStringLiteral("enabled must be true or false"));
    if (context.wifiInterface.isEmpty())
        return fail(QStringLiteral("no Wi-Fi device"));
    return run({{{ifconfig, context.wifiInterface,
                  enabled.toBool() ? QStringLiteral("up") : QStringLiteral("down")}}}, false);
}

// The network name, sent as hex (names are bytes).
QByteArray ssidArg(const QJsonObject &args)
{
    const QString hex = args.value(QStringLiteral("ssid")).toString();
    static const QRegularExpression shape(QStringLiteral("^([0-9a-fA-F]{2}){1,32}$"));
    if (!shape.match(hex).hasMatch())
        return {};
    return QByteArray::fromHex(hex.toLatin1());
}

Plan wifiJoin(const QJsonObject &args, const Context &context)
{
    if (context.wifiInterface.isEmpty())
        return fail(QStringLiteral("no Wi-Fi device"));
    const QByteArray ssid = ssidArg(args);
    if (!Wifi::validSsid(ssid))
        return fail(QStringLiteral("not a valid network name"));
    const bool open = args.value(QStringLiteral("open")).toBool();
    const QString password = args.value(QStringLiteral("password")).toString();
    QByteArray psk;
    if (!open && !password.isEmpty()) {
        if (!Wifi::validPassphrase(password))
            return fail(QStringLiteral("the password must have 8 to 63 characters"));
        psk = Wifi::pskHex(password, ssid);
    }
    if (!open && psk.isEmpty() && !Wifi::savedNetworks(readFile(context.wpaConf)).contains(ssid))
        return fail(QStringLiteral("this network needs a password"));

    Plan p = run({
        {{ifconfig, context.wifiInterface, QStringLiteral("up")}, true},
        reconfigure(context.wifiInterface),
    }, false);
    const QString conf = context.wpaConf;
    p.apply = [conf, ssid, psk, open] {
        return replaceFile(conf, Wifi::withNetwork(readFile(conf), ssid, psk, open));
    };
    return p;
}

Plan wifiForget(const QJsonObject &args, const Context &context)
{
    if (context.wifiInterface.isEmpty())
        return fail(QStringLiteral("no Wi-Fi device"));
    const QByteArray ssid = ssidArg(args);
    if (!Wifi::validSsid(ssid))
        return fail(QStringLiteral("not a valid network name"));
    const QString conf = context.wpaConf;
    if (!Wifi::savedNetworks(readFile(conf)).contains(ssid))
        return fail(QStringLiteral("this network is not saved"));
    Plan p = run({reconfigure(context.wifiInterface)}, false);
    p.apply = [conf, ssid] { return replaceFile(conf, Wifi::withoutNetwork(readFile(conf), ssid)); };
    return p;
}

// ---------------------------------------------------------------- Ethernet
//
// A cable port gets its address from the router (DHCP) or is left alone:
// ifconfig_<port>="DHCP" in rc.conf, or no line at all. netif restarts the
// port with it, which starts or stops dhclient. Addresses set by hand are
// for later; turning DHCP on replaces them. It changes rc.conf, so it asks
// for the user's password.

Plan ethernetDhcp(const QJsonObject &args, const Context &context)
{
    const QJsonValue enabled = args.value(QStringLiteral("enabled"));
    if (!enabled.isBool())
        return fail(QStringLiteral("enabled must be true or false"));
    const QString port = args.value(QStringLiteral("interface")).toString();
    if (!wiredName(port) || !context.wiredInterfaces.contains(port))
        return fail(QStringLiteral("no such cable port"));
    const QString var = QStringLiteral("ifconfig_") + port;
    QList<Command> commands;
    if (enabled.toBool())
        commands.append({{sysrc, var + QStringLiteral("=DHCP")}});
    else
        commands.append({{sysrc, QStringLiteral("-x"), var}, true});   // fails when there is no line
    commands.append({{service, QStringLiteral("netif"), QStringLiteral("restart"), port}});
    return run(commands);
}

// ---------------------------------------------------------------- Updates
//
// pkg(8) updates the packages and, with pkgbase, FreeBSD itself, in one go.
// Looking needs no password (the shell does it once a day); installing does,
// and first keeps a boot environment of the system as it was, so a bad
// update can be undone from Settings or the loader menu.

Plan updatesCheck()
{
    // pkg upgrade -n exits with 1 when there is something to upgrade.
    Plan p = run({{{pkg, QStringLiteral("update"), QStringLiteral("-q")}, false, {}, {}, 5},
                  {{pkg, QStringLiteral("upgrade"), QStringLiteral("-n")}, false, {}, {1}, 5}},
                 false);
    p.result = [](const QStringList &outputs) { return Updates::parseUpgradePlan(outputs.value(1)); };
    return p;
}

// bectl check, then (with ZFS boot environments) prune our oldest copies and
// create `name`, noting it in `kept`. Without them (bectl check fails) the
// change goes on without a copy; the app said so before asking.
Command bootEnvironmentFirst(const QString &name, const std::shared_ptr<QString> &kept)
{
    Command check{{bectl, QStringLiteral("check")}, true};
    check.then = [name, kept](bool ok, const QString &) -> QList<Command> {
        if (!ok)
            return {};
        Command list{{bectl, QStringLiteral("list"), QStringLiteral("-H")}};
        list.then = [name, kept](bool, const QString &output) {
            QList<Command> steps;
            const QStringList prune = Updates::toPrune(Updates::parseBootEnvironments(output));
            for (const QString &old : prune)
                steps.append({{bectl, QStringLiteral("destroy"), QStringLiteral("-o"), old}, true});
            steps.append({{bectl, QStringLiteral("create"), name}});
            *kept = name;
            return steps;
        };
        return {list};
    };
    return check;
}

Plan updatesInstall(const QDateTime &now)
{
    const QString name = Updates::newName(now);
    auto kept = std::make_shared<QString>();
    Command upgrade{{pkg, QStringLiteral("upgrade"), QStringLiteral("-y")}};
    upgrade.timeoutMinutes = 3 * 60;
    upgrade.streams = true;
    upgrade.keepRunning = true;
    Plan p = run({bootEnvironmentFirst(name, kept), upgrade});
    p.result = [kept](const QStringList &outputs) {
        return QJsonObject{{QStringLiteral("bootEnvironment"), *kept},
                           {QStringLiteral("restart"), Updates::upgradedBase(outputs.value(outputs.size() - 1))}};
    };
    return p;
}

Plan bootEnvironments()
{
    // Fails without ZFS boot environments: an empty list and available false.
    Plan p = run({{{bectl, QStringLiteral("list"), QStringLiteral("-H")}, true}}, false);
    p.result = [](const QStringList &outputs) {
        const QJsonArray list = Updates::parseBootEnvironments(outputs.value(0));
        return QJsonObject{{QStringLiteral("available"), !list.isEmpty()},
                           {QStringLiteral("bootEnvironments"), list},
                           {QStringLiteral("keep"), Updates::keep}};
    };
    return p;
}

Plan bootEnvironmentActivate(const QJsonObject &args)
{
    const QString name = args.value(QStringLiteral("name")).toString();
    if (!Updates::validName(name))
        return fail(QStringLiteral("not a valid boot environment name"));
    return run({{{bectl, QStringLiteral("activate"), name}}});
}

// --------------------------------------------------------------- Packages
//
// The Packages app: what installing or removing would change (no password),
// then doing it (password). Removing first keeps a boot environment, as
// updates do: pkg delete takes the packages that need the removed one along.
// FreeBSD itself (pkgbase), pkg and Freesbee are never removed from here.

QStringList packageNames(const QJsonObject &args, QString *error)
{
    const QJsonArray list = args.value(QStringLiteral("names")).toArray();
    QStringList names;
    for (const QJsonValue &value : list) {
        const QString name = value.toString();
        if (!Packages::validName(name)) {
            *error = QStringLiteral("not a valid package name");
            return {};
        }
        if (!names.contains(name))
            names << name;
    }
    if (names.isEmpty() || names.size() > Packages::maxNames)
        *error = QStringLiteral("no packages, or too many");
    return names;
}

Plan packagesPlan(const QJsonObject &args)
{
    QString error;
    const QStringList names = packageNames(args, &error);
    if (!error.isEmpty())
        return fail(error);
    const QString action = args.value(QStringLiteral("action")).toString();
    QStringList argv;
    if (action == QLatin1String("install"))
        argv = QStringList{pkg, QStringLiteral("install"), QStringLiteral("-n")} + names;
    else if (action == QLatin1String("remove"))
        argv = QStringList{pkg, QStringLiteral("delete"), QStringLiteral("-n")} + names;
    else
        return fail(QStringLiteral("action is install or remove"));
    // -n: nothing changes; pkg exits with 1 when there would be changes or
    // when a package is unknown, which the output tells apart.
    Command dry{argv, false, {}, {1}, 5};
    Plan p = run({dry}, false);
    p.result = [names, action](const QStringList &outputs) {
        QJsonObject plan = Updates::parseUpgradePlan(outputs.value(0));
        const QString refused = Packages::refusal(plan, action);
        if (!refused.isEmpty())
            plan.insert(QStringLiteral("refused"), refused);
        if (plan.value(QStringLiteral("packages")).toArray().isEmpty())
            plan.insert(QStringLiteral("missing"), Packages::missing(outputs.value(0), names));
        return plan;
    };
    return p;
}

Plan packagesInstall(const QJsonObject &args)
{
    QString error;
    const QStringList names = packageNames(args, &error);
    if (!error.isEmpty())
        return fail(error);
    Command install{QStringList{pkg, QStringLiteral("install"), QStringLiteral("-y")} + names};
    install.timeoutMinutes = 2 * 60;
    install.streams = true;
    install.keepRunning = true;
    return run({install});
}

Plan packagesRemove(const QJsonObject &args, const QDateTime &now)
{
    QString error;
    const QStringList names = packageNames(args, &error);
    if (!error.isEmpty())
        return fail(error);
    // Looks first: if pkg would take FreeBSD, pkg or Freesbee along, nothing
    // happens (the app checked too, but the helper decides).
    const QString name = Updates::newName(now);
    auto kept = std::make_shared<QString>();
    auto refused = std::make_shared<QString>();
    Command dry{QStringList{pkg, QStringLiteral("delete"), QStringLiteral("-n")} + names, false, {}, {1}, 5};
    dry.then = [names, name, kept, refused](bool ok, const QString &output) -> QList<Command> {
        *refused = ok ? Packages::refusal(Updates::parseUpgradePlan(output), QStringLiteral("remove"))
                      : QStringLiteral("pkg could not work out the removal");
        if (!refused->isEmpty())
            return {};
        Command remove{QStringList{pkg, QStringLiteral("delete"), QStringLiteral("-y")} + names};
        remove.timeoutMinutes = 60;
        remove.streams = true;
        remove.keepRunning = true;
        return {bootEnvironmentFirst(name, kept), remove};
    };
    Plan p = run({dry});
    p.result = [kept, refused](const QStringList &) {
        QJsonObject result{{QStringLiteral("bootEnvironment"), *kept}};
        if (!refused->isEmpty())
            result.insert(QStringLiteral("refused"), *refused);
        return result;
    };
    return p;
}

Plan packagesRefresh()
{
    // The catalog the app searches (pkg update): no password, as the shell's
    // daily look for updates.
    return run({{{pkg, QStringLiteral("update"), QStringLiteral("-q")}, false, {}, {}, 5}}, false);
}

const QStringList operations = {
    QStringLiteral("timezone.set"), QStringLiteral("ntp.set"), QStringLiteral("hostname.set"),
    QStringLiteral("wifi.status"), QStringLiteral("wifi.scan"), QStringLiteral("wifi.networks"),
    QStringLiteral("wifi.power"), QStringLiteral("wifi.join"), QStringLiteral("wifi.forget"),
    QStringLiteral("ethernet.dhcp"),
    QStringLiteral("updates.check"), QStringLiteral("updates.install"),
    QStringLiteral("be.list"), QStringLiteral("be.activate"),
    QStringLiteral("packages.plan"), QStringLiteral("packages.install"), QStringLiteral("packages.remove"),
    QStringLiteral("packages.refresh"),
};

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

bool wiredName(const QString &name)
{
    static const QRegularExpression shape(QStringLiteral("^[a-z][a-z0-9_]*[0-9]+$"));
    static const QStringList virtualPrefixes = {
        QStringLiteral("lo"), QStringLiteral("bridge"), QStringLiteral("tap"), QStringLiteral("tun"),
        QStringLiteral("epair"), QStringLiteral("vlan"), QStringLiteral("lagg"), QStringLiteral("wg"),
        QStringLiteral("vm-"), QStringLiteral("gif"), QStringLiteral("gre"), QStringLiteral("stf"),
        QStringLiteral("pflog"), QStringLiteral("pfsync"), QStringLiteral("enc"), QStringLiteral("wlan"),
        QStringLiteral("ng"), QStringLiteral("vxlan"), QStringLiteral("ovpn"),
    };
    if (name.size() > 15 || !shape.match(name).hasMatch())
        return false;
    for (const QString &prefix : virtualPrefixes) {
        if (name.startsWith(prefix))
            return false;
    }
    return true;
}

QString replaceFile(const QString &path, const QByteArray &contents)
{
    const QString backup = path + QStringLiteral(".freesbee-backup");
    if (QFileInfo::exists(path) && !QFileInfo::exists(backup)) {
        if (!QFile::copy(path, backup))
            return QStringLiteral("could not keep a copy of %1").arg(path);
        QFile::setPermissions(backup, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size())
        return QStringLiteral("could not write %1").arg(path);
    file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    if (!file.commit())
        return QStringLiteral("could not write %1").arg(path);
    return {};
}

bool known(const QString &op)
{
    return operations.contains(op);
}

Plan plan(const QString &op, const QJsonObject &args, const Context &context)
{
    if (op == QLatin1String("timezone.set"))
        return timezoneSet(args);
    if (op == QLatin1String("ntp.set"))
        return ntpSet(args);
    if (op == QLatin1String("hostname.set"))
        return hostnameSet(args);
    if (op == QLatin1String("wifi.status"))
        return wifiStatus(context);
    if (op == QLatin1String("wifi.scan"))
        return wifiScan(context);
    if (op == QLatin1String("wifi.networks"))
        return wifiNetworks(context);
    if (op == QLatin1String("wifi.power"))
        return wifiPower(args, context);
    if (op == QLatin1String("wifi.join"))
        return wifiJoin(args, context);
    if (op == QLatin1String("wifi.forget"))
        return wifiForget(args, context);
    if (op == QLatin1String("ethernet.dhcp"))
        return ethernetDhcp(args, context);
    if (op == QLatin1String("updates.check"))
        return updatesCheck();
    if (op == QLatin1String("updates.install"))
        return updatesInstall(QDateTime::currentDateTime());
    if (op == QLatin1String("be.list"))
        return bootEnvironments();
    if (op == QLatin1String("be.activate"))
        return bootEnvironmentActivate(args);
    if (op == QLatin1String("packages.plan"))
        return packagesPlan(args);
    if (op == QLatin1String("packages.install"))
        return packagesInstall(args);
    if (op == QLatin1String("packages.remove"))
        return packagesRemove(args, QDateTime::currentDateTime());
    if (op == QLatin1String("packages.refresh"))
        return packagesRefresh();
    return fail(QStringLiteral("unknown operation"));
}

} // namespace Freesbee::Helper
