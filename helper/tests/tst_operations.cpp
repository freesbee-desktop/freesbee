#include <QDir>
#include <QJsonArray>
#include <QFile>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "operations.h"
#include "packages.h"
#include "updates.h"
#include "wificonf.h"

using namespace Freesbee::Helper;

namespace {

const QByteArray installed =
    "ctrl_interface=/var/run/wpa_supplicant\n"
    "eapol_version=2\n"
    "ap_scan=1\n"
    "fast_reauth=1\n"
    "\n"
    "network={\n"
    "\tssid=\"Home\"\n"
    "\tscan_ssid=0\n"
    "\tpsk=\"secret123\"\n"
    "\tpriority=5\n"
    "}\n"
    "# the office\n"
    "network={\n"
    "\tssid=4f6666696365\n"   // "Office", hex
    "\tkey_mgmt=WPA-EAP\n"
    "}\n";

} // namespace

class TestOperations : public QObject
{
    Q_OBJECT

private slots:
    void zones()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("America/Argentina")));
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("Etc")));
        for (const char *name : {"UTC", "America/Sao_Paulo", "America/Argentina/Cordoba", "Etc/GMT+3"}) {
            QFile f(dir.filePath(QString::fromLatin1(name)));
            QVERIFY(f.open(QIODevice::WriteOnly));
        }
        QVERIFY(validZone(QStringLiteral("UTC"), dir.path()));
        QVERIFY(validZone(QStringLiteral("America/Sao_Paulo"), dir.path()));
        QVERIFY(validZone(QStringLiteral("America/Argentina/Cordoba"), dir.path()));
        QVERIFY(validZone(QStringLiteral("Etc/GMT+3"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America/Nowhere"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America"), dir.path()));          // a folder
        QVERIFY(!validZone(QStringLiteral("../etc/passwd"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("/etc/passwd"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("America/../UTC"), dir.path()));
        QVERIFY(!validZone(QStringLiteral("-x"), dir.path()));
        QVERIFY(!validZone(QString(), dir.path()));
    }

    void hostNames()
    {
        QVERIFY(validHostName(QStringLiteral("laptop")));
        QVERIFY(validHostName(QStringLiteral("my-laptop.home.arpa")));
        QVERIFY(validHostName(QStringLiteral("x1")));
        QVERIFY(!validHostName(QString()));
        QVERIFY(!validHostName(QStringLiteral("-laptop")));
        QVERIFY(!validHostName(QStringLiteral("laptop-")));
        QVERIFY(!validHostName(QStringLiteral("lap top")));
        QVERIFY(!validHostName(QStringLiteral("a..b")));
        QVERIFY(!validHostName(QStringLiteral("laptop;reboot")));
        QVERIFY(!validHostName(QStringLiteral("x").repeated(64)));
    }

    void plans()
    {
        QVERIFY(!plan(QStringLiteral("shell.run"), {}).error.isEmpty());
        QVERIFY(!known(QStringLiteral("auth")));

        Plan p = plan(QStringLiteral("ntp.set"), {{QStringLiteral("enabled"), QStringLiteral("yes")}});
        QVERIFY(!p.error.isEmpty());
        p = plan(QStringLiteral("ntp.set"), {{QStringLiteral("enabled"), true}});
        QVERIFY(p.error.isEmpty());
        QCOMPARE(p.commands.size(), 2);
        for (const Command &command : std::as_const(p.commands))
            QVERIFY(command.argv.first().startsWith(u'/'));

        p = plan(QStringLiteral("hostname.set"), {{QStringLiteral("name"), QStringLiteral("box")}});
        QCOMPARE(p.commands.value(0).argv, (QStringList{QStringLiteral("/usr/sbin/sysrc"), QStringLiteral("hostname=box")}));
        QVERIFY(!plan(QStringLiteral("hostname.set"), {{QStringLiteral("name"), QStringLiteral("a=b")}}).error.isEmpty());
    }

    void ethernet()
    {
        QVERIFY(wiredName(QStringLiteral("em0")));
        QVERIFY(wiredName(QStringLiteral("re0")));
        QVERIFY(wiredName(QStringLiteral("ue0")));
        QVERIFY(wiredName(QStringLiteral("igb1")));
        for (const char *name : {"wlan0", "lo0", "bridge0", "tap3", "epair0a", "epair0b", "vlan10", "lagg0",
                                 "em0;reboot", "-x0", "em", "EM0", "../em0", "averyveryverylongname0"})
            QVERIFY2(!wiredName(QString::fromLatin1(name)), name);

        Context context;
        context.wiredInterfaces = {QStringLiteral("em0")};
        const QString sysrc = QStringLiteral("/usr/sbin/sysrc");

        Plan p = plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("em0")},
                                                        {QStringLiteral("enabled"), true}}, context);
        QVERIFY(p.error.isEmpty());
        QVERIFY(p.needsAuth);
        QCOMPARE(p.commands.size(), 2);
        QCOMPARE(p.commands.at(0).argv, (QStringList{sysrc, QStringLiteral("ifconfig_em0=DHCP")}));
        QCOMPARE(p.commands.at(1).argv, (QStringList{QStringLiteral("/usr/sbin/service"), QStringLiteral("netif"),
                                                     QStringLiteral("restart"), QStringLiteral("em0")}));

        p = plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("em0")},
                                                   {QStringLiteral("enabled"), false}}, context);
        QVERIFY(p.error.isEmpty());
        QCOMPARE(p.commands.at(0).argv, (QStringList{sysrc, QStringLiteral("-x"), QStringLiteral("ifconfig_em0")}));
        QVERIFY(p.commands.at(0).mayFail);

        // Only a cable port this computer has, and a real true/false.
        QVERIFY(!plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("re0")},
                                                        {QStringLiteral("enabled"), true}}, context).error.isEmpty());
        QVERIFY(!plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("wlan0")},
                                                        {QStringLiteral("enabled"), true}}, context).error.isEmpty());
        QVERIFY(!plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("em0")},
                                                        {QStringLiteral("enabled"), QStringLiteral("yes")}}, context).error.isEmpty());
        context.wiredInterfaces.append(QStringLiteral("em0=x"));
        QVERIFY(!plan(QStringLiteral("ethernet.dhcp"), {{QStringLiteral("interface"), QStringLiteral("em0=x")},
                                                        {QStringLiteral("enabled"), true}}, context).error.isEmpty());
    }

    void wifiConf()
    {
        using namespace Wifi;
        QCOMPARE(savedNetworks(installed), (QList<QByteArray>{"Home", "Office"}));

        // A new network: last, preferred, key as hex, the rest untouched.
        const QByteArray psk = pskHex(QStringLiteral("password"), "IEEE");
        // IEEE 802.11i test vector.
        QCOMPARE(psk, QByteArray("f42c6fc52df0ebef9ebb4b90b38a5f902e83fe1b135a70e23aed762e9710a12e"));
        QByteArray conf = withNetwork(installed, "Café", psk, false);
        QVERIFY(conf.startsWith(installed));
        QVERIFY(conf.endsWith("network={\n\tssid=\"Café\"\n\tpsk=" + psk + "\n\tpriority=6\n}\n"));
        QCOMPARE(savedNetworks(conf).size(), 3);

        // Again with a new password: replaced, not doubled.
        conf = withNetwork(conf, "Café", pskHex(QStringLiteral("other pass"), "Café"), false);
        QCOMPARE(savedNetworks(conf).size(), 3);
        QCOMPARE(conf.count("ssid=\"Café\""), 1);
        QVERIFY(conf.contains("priority=7"));

        // A saved network chosen with no password: only its priority rises.
        conf = withNetwork(conf, "Home", {}, false);
        QVERIFY(conf.contains("\tpsk=\"secret123\"\n\tpriority=8\n"));
        QCOMPARE(savedNetworks(conf).size(), 3);

        // Names that cannot be quoted go as hex; open networks.
        conf = withNetwork(conf, QByteArray("a\"b\\c"), {}, true);
        QVERIFY(conf.contains("ssid=" + QByteArray("a\"b\\c").toHex() + "\n\tkey_mgmt=NONE\n"));
        QVERIFY(savedNetworks(conf).contains(QByteArray("a\"b\\c")));

        // Forget.
        conf = withoutNetwork(conf, "Office");
        QVERIFY(!conf.contains("WPA-EAP"));
        QVERIFY(conf.contains("# the office"));
        QCOMPARE(savedNetworks(conf), (QList<QByteArray>{"Home", "Café", QByteArray("a\"b\\c")}));

        // No configuration yet: wpa_cli's control socket is added.
        conf = withNetwork({}, "Home", psk, false);
        QVERIFY(conf.startsWith("ctrl_interface=/var/run/wpa_supplicant\n"));
        QCOMPARE(savedNetworks(conf), QList<QByteArray>{"Home"});

        QVERIFY(validPassphrase(QStringLiteral("12345678")));
        QVERIFY(!validPassphrase(QStringLiteral("1234567")));
        QVERIFY(!validPassphrase(QStringLiteral("senha com ç ok")));
        QVERIFY(!validSsid({}));
        QVERIFY(!validSsid(QByteArray(33, 'x')));
    }

    void wifiParse()
    {
        using namespace Wifi;
        const QString scan = QStringLiteral(
            "bssid / frequency / signal level / flags / ssid\n"
            "00:11:22:33:44:55\t2412\t-48\t[WPA2-PSK-CCMP][ESS]\tHome\n"
            "00:11:22:33:44:56\t5180\t-75\t[WPA2-PSK-CCMP][ESS]\tHome\n"
            "00:11:22:33:44:57\t2437\t-66\t[ESS]\tCaf\\xc3\\xa9\n"
            "00:11:22:33:44:58\t2462\t-70\t[WPA2-EAP-CCMP][ESS]\tOffice\n"
            "00:11:22:33:44:59\t2462\t-50\t[WPA2-PSK-CCMP][ESS]\t\n");
        const QJsonArray networks = parseScanResults(scan);
        QCOMPARE(networks.size(), 3);   // Home once, hidden left out
        QCOMPARE(networks[0][QStringLiteral("name")].toString(), QStringLiteral("Home"));
        QCOMPARE(networks[0][QStringLiteral("signal")].toInt(), 3);
        QCOMPARE(networks[0][QStringLiteral("ssid")].toString(), QStringLiteral("486f6d65"));
        QCOMPARE(networks[1][QStringLiteral("name")].toString(), QStringLiteral("Café"));
        QCOMPARE(networks[1][QStringLiteral("secure")].toBool(), false);
        QCOMPARE(networks[2][QStringLiteral("supported")].toBool(), false);   // enterprise

        const QJsonObject status = parseStatus(QStringLiteral(
            "bssid=00:11:22:33:44:55\nssid=Home\nwpa_state=COMPLETED\nip_address=192.168.0.10\n"));
        QCOMPARE(status[QStringLiteral("name")].toString(), QStringLiteral("Home"));
        QCOMPARE(status[QStringLiteral("address")].toString(), QStringLiteral("192.168.0.10"));
        QCOMPARE(parseStatus(QStringLiteral("wpa_state=SCANNING\n"))[QStringLiteral("ssid")].toString(), QString());
    }

    void wifiPlans()
    {
        QTemporaryDir dir;
        Context context;
        context.wpaConf = dir.filePath(QStringLiteral("wpa_supplicant.conf"));
        context.wifiInterface = QStringLiteral("wlan0");
        {
            QFile f(context.wpaConf);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(installed);
        }
        const auto hex = [](const QByteArray &name) { return QString::fromLatin1(name.toHex()); };

        // No password needed to read or choose; a password for a new
        // secured network; nothing changes until apply().
        Plan p = plan(QStringLiteral("wifi.join"), {{QStringLiteral("ssid"), hex("New")}}, context);
        QCOMPARE(p.error, QStringLiteral("this network needs a password"));
        p = plan(QStringLiteral("wifi.join"), {{QStringLiteral("ssid"), hex("New")},
                                               {QStringLiteral("password"), QStringLiteral("short")}}, context);
        QVERIFY(!p.error.isEmpty());
        p = plan(QStringLiteral("wifi.join"), {{QStringLiteral("ssid"), QStringLiteral("zz")}}, context);
        QVERIFY(!p.error.isEmpty());
        p = plan(QStringLiteral("wifi.join"), {{QStringLiteral("ssid"), hex("New")},
                                               {QStringLiteral("password"), QStringLiteral("long enough")}}, context);
        QVERIFY(p.error.isEmpty());
        QVERIFY(!p.needsAuth);
        QVERIFY(p.apply);
        QCOMPARE(p.apply(), QString());
        QFile f(context.wpaConf);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray written = f.readAll();
        QVERIFY(Wifi::savedNetworks(written).contains("New"));
        QVERIFY(!written.contains("long enough"));   // the derived key only
        QCOMPARE(QFile(context.wpaConf).permissions() & 0x0077, QFileDevice::Permissions());
        QVERIFY(QFile::exists(context.wpaConf + QStringLiteral(".freesbee-backup")));

        p = plan(QStringLiteral("wifi.forget"), {{QStringLiteral("ssid"), hex("Nope")}}, context);
        QVERIFY(!p.error.isEmpty());
        QVERIFY(plan(QStringLiteral("hostname.set"), {{QStringLiteral("name"), QStringLiteral("box")}}).needsAuth);

        context.wifiInterface.clear();
        QVERIFY(!plan(QStringLiteral("wifi.scan"), {}, context).error.isEmpty());
        p = plan(QStringLiteral("wifi.status"), {}, context);
        QVERIFY(p.error.isEmpty());
        QCOMPARE(p.result({})[QStringLiteral("interface")].toString(), QString());
    }

    void updatesParse()
    {
        // pkg 2.x, pkgbase system with a ports package.
        const QString plan = QStringLiteral(
            "Updating FreeBSD repository catalogue...\n"
            "FreeBSD repository is up to date.\n"
            "Updating FreeBSD-base repository catalogue...\n"
            "FreeBSD-base repository is up to date.\n"
            "All repositories are up to date.\n"
            "Checking for upgrades (12 candidates): 100%\n"
            "Processing candidates (12 candidates): 100%\n"
            "The following 5 package(s) will be affected (of 0 checked):\n"
            "\n"
            "New packages to be INSTALLED:\n"
            "\tlibnew: 2.1 [FreeBSD]\n"
            "\n"
            "Installed packages to be UPGRADED:\n"
            "\tcurl: 8.5.0 -> 8.6.0 [FreeBSD]\n"
            "\tFreeBSD-kernel-generic: 15.2p1 -> 15.2p2 [FreeBSD-base]\n"
            "\n"
            "Installed packages to be REINSTALLED:\n"
            "\tqt6-base-6.10.1 [FreeBSD] (options changed)\n"
            "\n"
            "Installed packages to be REMOVED:\n"
            "\toldlib: 1.0\n"
            "\n"
            "Number of packages to be installed: 1\n"
            "Number of packages to be upgraded: 2\n"
            "Number of packages to be reinstalled: 1\n"
            "\n"
            "The process will require 3 MiB more space.\n"
            "120 MiB to be downloaded.\n");
        const QJsonObject parsed = Updates::parseUpgradePlan(plan);
        const QJsonArray packages = parsed[QStringLiteral("packages")].toArray();
        QCOMPARE(packages.size(), 5);
        auto at = [&](int i, const char *key) -> QJsonValue { return packages[i].toObject().value(QLatin1String(key)); };
        QCOMPARE(at(0, "name").toString(), QStringLiteral("libnew"));
        QCOMPARE(at(0, "action").toString(), QStringLiteral("install"));
        QCOMPARE(at(0, "to").toString(), QStringLiteral("2.1"));
        QCOMPARE(at(1, "from").toString(), QStringLiteral("8.5.0"));
        QCOMPARE(at(1, "to").toString(), QStringLiteral("8.6.0"));
        QVERIFY(!at(1, "base").toBool());
        QCOMPARE(at(2, "name").toString(), QStringLiteral("FreeBSD-kernel-generic"));
        QVERIFY(at(2, "base").toBool());
        QCOMPARE(at(3, "name").toString(), QStringLiteral("qt6-base"));
        QCOMPARE(at(3, "action").toString(), QStringLiteral("reinstall"));
        QCOMPARE(at(4, "action").toString(), QStringLiteral("remove"));
        QCOMPARE(at(4, "from").toString(), QStringLiteral("1.0"));
        QCOMPARE(parsed[QStringLiteral("download")].toString(), QStringLiteral("120 MiB"));
        QVERIFY(parsed[QStringLiteral("restart")].toBool());

        const QJsonObject none = Updates::parseUpgradePlan(QStringLiteral(
            "Updating FreeBSD repository catalogue...\nFreeBSD repository is up to date.\n"
            "All repositories are up to date.\nChecking for upgrades (0 candidates): 100%\n"
            "Your packages are up to date.\n"));
        QVERIFY(none[QStringLiteral("packages")].toArray().isEmpty());
        QVERIFY(!none[QStringLiteral("restart")].toBool());

        QVERIFY(Updates::upgradedBase(QStringLiteral("[1/3] Fetching curl-8.6.0.pkg: done\n"
                                                     "[2/3] Upgrading FreeBSD-kernel-generic from 15.2p1 to 15.2p2...\n")));
        QVERIFY(!Updates::upgradedBase(QStringLiteral("[1/1] Upgrading curl from 8.5.0 to 8.6.0...\n")));
    }

    void bootEnvironments()
    {
        const QString list = QStringLiteral(
            "default\tNR\t/\t12.1G\t2026-12-20 09:10\n"
            "freesbee-2026-12-21-1000\t-\t-\t40.2M\t2026-12-21 10:00\n"
            "freesbee-2026-12-22-1000\t-\t-\t41.0M\t2026-12-22 10:00\n"
            "freesbee-2026-12-23-1000\t-\t-\t39.9M\t2026-12-23 10:00\n"
            "mine\t-\t-\t1.0G\t2026-12-01 08:00\n"
            "bad name\t-\t-\t1K\t2026-12-01 08:00\n");
        const QJsonArray bes = Updates::parseBootEnvironments(list);
        QCOMPARE(bes.size(), 5);
        QVERIFY(bes[0].toObject()[QStringLiteral("now")].toBool());
        QVERIFY(bes[0].toObject()[QStringLiteral("next")].toBool());
        QCOMPARE(bes[1].toObject()[QStringLiteral("created")].toString(), QStringLiteral("2026-12-21 10:00"));
        // Three of ours: the oldest goes, so with the new one three remain. Never "mine".
        QCOMPARE(Updates::toPrune(bes), QStringList({QStringLiteral("freesbee-2026-12-21-1000")}));

        // Booted into an old copy: it stays, the next oldest makes room.
        const QJsonArray rolledBack = Updates::parseBootEnvironments(QStringLiteral(
            "default\t-\t/\t12.1G\t2026-12-20 09:10\n"
            "freesbee-2026-12-21-1000\tNR\t-\t40.2M\t2026-12-21 10:00\n"
            "freesbee-2026-12-22-1000\t-\t-\t41.0M\t2026-12-22 10:00\n"
            "freesbee-2026-12-23-1000\t-\t-\t39.9M\t2026-12-23 10:00\n"));
        QCOMPARE(Updates::toPrune(rolledBack), QStringList({QStringLiteral("freesbee-2026-12-22-1000")}));
        QVERIFY(Updates::toPrune(Updates::parseBootEnvironments(QStringLiteral("default\tNR\t/\t1G\t2026-12-20 09:10\n"))).isEmpty());

        QCOMPARE(Updates::newName(QDateTime(QDate(2026, 12, 26), QTime(14, 30))), QStringLiteral("freesbee-2026-12-26-1430"));
        QVERIFY(Updates::validName(QStringLiteral("freesbee-2026-12-26-1430")));
        QVERIFY(!Updates::validName(QStringLiteral("-o")));
        QVERIFY(!Updates::validName(QStringLiteral("a/b")));
        QVERIFY(!Updates::validName(QStringLiteral("a b")));
    }

    void updatesPlans()
    {
        QVERIFY(!plan(QStringLiteral("updates.check"), {}).needsAuth);
        QVERIFY(!plan(QStringLiteral("be.list"), {}).needsAuth);
        Plan p = plan(QStringLiteral("updates.install"), {});
        QVERIFY(p.error.isEmpty());
        QVERIFY(p.needsAuth);
        QCOMPARE(p.commands.size(), 2);
        QVERIFY(p.commands[1].keepRunning);
        QVERIFY(p.commands[1].streams);
        // No ZFS: straight to pkg.
        QVERIFY(p.commands[0].then(false, QString()).isEmpty());
        // ZFS: list, then make room and keep a copy.
        const QList<Command> list = p.commands[0].then(true, QString());
        QCOMPARE(list.size(), 1);
        const QList<Command> steps = list[0].then(true, QStringLiteral(
            "default\tNR\t/\t12.1G\t2026-12-20 09:10\n"
            "freesbee-2026-12-21-1000\t-\t-\t40.2M\t2026-12-21 10:00\n"
            "freesbee-2026-12-22-1000\t-\t-\t41.0M\t2026-12-22 10:00\n"
            "freesbee-2026-12-23-1000\t-\t-\t39.9M\t2026-12-23 10:00\n"));
        QCOMPARE(steps.size(), 2);
        QCOMPARE(steps[0].argv.mid(1), QStringList({QStringLiteral("destroy"), QStringLiteral("-o"), QStringLiteral("freesbee-2026-12-21-1000")}));
        QCOMPARE(steps[1].argv.value(1), QStringLiteral("create"));
        QVERIFY(steps[1].argv.value(2).startsWith(QLatin1String("freesbee-")));
        QCOMPARE(p.result({QString(), QString(), QStringLiteral("[1/1] Upgrading FreeBSD-runtime from 1 to 2...\n")})
                     [QStringLiteral("bootEnvironment")].toString(), steps[1].argv.value(2));

        QVERIFY(plan(QStringLiteral("be.activate"), {{QStringLiteral("name"), QStringLiteral("default")}}).needsAuth);
        QVERIFY(!plan(QStringLiteral("be.activate"), {{QStringLiteral("name"), QStringLiteral("-x")}}).error.isEmpty());
    }
    void packagesPlans()
    {
        auto names = [](const QStringList &list) {
            return QJsonObject{{QStringLiteral("names"), QJsonArray::fromStringList(list)}};
        };
        // Names: no options, no paths, no shell.
        QVERIFY(Packages::validName(QStringLiteral("firefox")));
        QVERIFY(Packages::validName(QStringLiteral("py311-pip")));
        QVERIFY(Packages::validName(QStringLiteral("gtk+3")));
        QVERIFY(!Packages::validName(QStringLiteral("-y")));
        QVERIFY(!Packages::validName(QStringLiteral("../x")));
        QVERIFY(!Packages::validName(QStringLiteral("a b")));
        QVERIFY(!Packages::validName(QStringLiteral("a;rm")));
        QVERIFY(!plan(QStringLiteral("packages.install"), names({QStringLiteral("-f")})).error.isEmpty());
        QVERIFY(!plan(QStringLiteral("packages.install"), names({})).error.isEmpty());
        QVERIFY(!plan(QStringLiteral("packages.plan"), [&] { auto a = names({QStringLiteral("vlc")}); a.insert(QStringLiteral("action"), QStringLiteral("upgrade")); return a; }()).error.isEmpty());

        // The plan: no password, a dry run.
        QJsonObject args = names({QStringLiteral("vlc")});
        args.insert(QStringLiteral("action"), QStringLiteral("install"));
        Plan dry = plan(QStringLiteral("packages.plan"), args);
        QVERIFY(dry.error.isEmpty());
        QVERIFY(!dry.needsAuth);
        QCOMPARE(dry.commands[0].argv.mid(1), QStringList({QStringLiteral("install"), QStringLiteral("-n"), QStringLiteral("vlc")}));
        QJsonObject result = dry.result({QStringLiteral(
            "Updating FreeBSD repository catalogue...\n"
            "The following 2 package(s) will be affected (of 0 checked):\n\n"
            "New packages to be INSTALLED:\n"
            "\tvlc: 3.0.21_6,4 [FreeBSD]\n"
            "\tlibdvdread: 6.1.3 [FreeBSD]\n\n"
            "Number of packages to be installed: 2\n\n"
            "The process will require 120 MiB more space.\n"
            "35 MiB to be downloaded.\n")});
        QCOMPARE(result[QStringLiteral("packages")].toArray().size(), 2);
        QCOMPARE(result[QStringLiteral("download")].toString(), QStringLiteral("35 MiB"));
        QVERIFY(!result.contains(QStringLiteral("refused")));
        result = dry.result({QStringLiteral("pkg: No packages available to install matching 'vlc' have been found in the repositories\n")});
        QCOMPARE(result[QStringLiteral("missing")].toArray(), QJsonArray({QStringLiteral("vlc")}));

        // Removing what would take Freesbee or FreeBSD along is refused.
        const QString takesQt = QStringLiteral(
            "Installed packages to be REMOVED:\n"
            "\tqt6-base: 6.10.1\n"
            "\tfreesbee: 0.1.0\n\n");
        args = names({QStringLiteral("qt6-base")});
        args.insert(QStringLiteral("action"), QStringLiteral("remove"));
        QVERIFY(plan(QStringLiteral("packages.plan"), args).result({takesQt})[QStringLiteral("refused")].toString().contains(QLatin1String("Freesbee")));
        QVERIFY(!Packages::refusal(Updates::parseUpgradePlan(QStringLiteral(
            "Installed packages to be REMOVED:\n\tFreeBSD-runtime: 15.2\n")), QStringLiteral("remove")).isEmpty());
        QVERIFY(!Packages::refusal(Updates::parseUpgradePlan(QStringLiteral(
            "Installed packages to be REMOVED:\n\tpkg: 2.1.0\n")), QStringLiteral("remove")).isEmpty());

        // Install: password, keeps going without the app.
        Plan install = plan(QStringLiteral("packages.install"), names({QStringLiteral("vlc"), QStringLiteral("mpv")}));
        QVERIFY(install.needsAuth);
        QCOMPARE(install.commands[0].argv.mid(1), QStringList({QStringLiteral("install"), QStringLiteral("-y"), QStringLiteral("vlc"), QStringLiteral("mpv")}));
        QVERIFY(install.commands[0].keepRunning);

        // Remove: looks first; refused → nothing runs.
        Plan remove = plan(QStringLiteral("packages.remove"), names({QStringLiteral("qt6-base")}));
        QVERIFY(remove.needsAuth);
        QVERIFY(remove.commands[0].then(true, takesQt).isEmpty());
        QVERIFY(remove.result({})[QStringLiteral("refused")].toString().contains(QLatin1String("Freesbee")));
        // Fine → a boot environment, then pkg delete -y.
        remove = plan(QStringLiteral("packages.remove"), names({QStringLiteral("vlc")}));
        const QList<Command> steps = remove.commands[0].then(true, QStringLiteral(
            "Installed packages to be REMOVED:\n\tvlc: 3.0.21\n"));
        QCOMPARE(steps.size(), 2);
        QCOMPARE(steps[0].argv.value(1), QStringLiteral("check"));
        QCOMPARE(steps[1].argv.mid(1), QStringList({QStringLiteral("delete"), QStringLiteral("-y"), QStringLiteral("vlc")}));
        QVERIFY(!remove.result({}).contains(QStringLiteral("refused")));

        QVERIFY(!plan(QStringLiteral("packages.refresh"), {}).needsAuth);
    }
};

QTEST_GUILESS_MAIN(TestOperations)
#include "tst_operations.moc"
