#include <QDir>
#include <QJsonArray>
#include <QFile>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "operations.h"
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
};

QTEST_GUILESS_MAIN(TestOperations)
#include "tst_operations.moc"
