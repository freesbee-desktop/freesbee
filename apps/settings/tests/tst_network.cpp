#include <QFile>
#include <QSignalSpy>
#include <QTest>

#include "network.h"

using namespace Freesbee::Network;

namespace {

QString sample(const char *name)
{
    QFile file(QStringLiteral(NETWORK_SAMPLE_DIR "/") + QString::fromLatin1(name));
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

} // namespace

class TestNetwork : public QObject
{
    Q_OBJECT

private slots:
    void ports()
    {
        const QList<Port> ports = parseIfconfig(sample("ifconfig.txt"));
        // Wi-Fi, loopback, the bridge and the jail's epair are left out.
        QCOMPARE(ports.size(), 2);

        const Port &em0 = ports.at(0);
        QCOMPARE(em0.name, QStringLiteral("em0"));
        QVERIFY(em0.up);
        QVERIFY(em0.plugged);
        QCOMPARE(em0.mac, QStringLiteral("8c:16:45:3a:7e:21"));
        QCOMPARE(em0.ipv4, QStringLiteral("192.168.1.23"));
        QCOMPARE(em0.ipv6, QStringList{QStringLiteral("2804:14c:65a1:4021:8e16:45ff:fe3a:7e21")});
        QCOMPARE(em0.speedMbps, 1000);

        const Port &ue0 = ports.at(1);
        QCOMPARE(ue0.name, QStringLiteral("ue0"));
        QVERIFY(!ue0.up);
        QVERIFY(!ue0.plugged);
        QVERIFY(ue0.ipv4.isEmpty());
        QVERIFY(ue0.ipv6.isEmpty());

        QVERIFY(parseIfconfig(QString()).isEmpty());
        QVERIFY(parseIfconfig(QStringLiteral("garbage\n\tmedia: Ethernet\n")).isEmpty());
    }

    void speeds()
    {
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet autoselect (1000baseT <full-duplex>)")), 1000);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet autoselect (100baseTX <full-duplex>)")), 100);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet autoselect (2500Base-T <full-duplex>)")), 2500);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet 10Gbase-T (10Gbase-T <full-duplex>)")), 10000);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet 10baseT/UTP")), 10);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet autoselect (none)")), 0);
        QCOMPARE(speedFromMedia(QStringLiteral("Ethernet autoselect")), 0);
    }

    void names()
    {
        QVERIFY(isWiredName(QStringLiteral("em0")));
        QVERIFY(isWiredName(QStringLiteral("ue0")));
        QVERIFY(isWiredName(QStringLiteral("igc1")));
        for (const char *name : {"wlan0", "lo0", "bridge0", "tap0", "epair0a", "vlan5", "lagg0", "vm-public", "em0;x"})
            QVERIFY2(!isWiredName(QString::fromLatin1(name)), name);
    }

    void routeDnsAndRc()
    {
        const Route route = parseDefaultRoute(sample("route.txt"));
        QCOMPARE(route.gateway, QStringLiteral("192.168.1.1"));
        QCOMPARE(route.interface, QStringLiteral("em0"));
        QVERIFY(parseDefaultRoute(QStringLiteral("route: route has not been found")).gateway.isEmpty());

        QCOMPARE(parseResolvConf(sample("resolv.conf")),
                 (QStringList{QStringLiteral("192.168.1.1"), QStringLiteral("2804:14c:65a1:4021::1")}));

        const QHash<QString, QString> vars = parseIfconfigVars(sample("rc.txt"));
        QCOMPARE(vars.value(QStringLiteral("em0")), QStringLiteral("DHCP"));
        QCOMPARE(vars.value(QStringLiteral("wlan0")), QStringLiteral("WPA SYNCDHCP"));
        QVERIFY(!vars.contains(QStringLiteral("ue0")));

        QVERIFY(isDhcp(QStringLiteral("DHCP")));
        QVERIFY(isDhcp(QStringLiteral("SYNCDHCP")));
        QVERIFY(isDhcp(QStringLiteral("WPA SYNCDHCP")));
        QVERIFY(isDhcp(QStringLiteral("up DHCP")));
        QVERIFY(!isDhcp(QStringLiteral("inet 192.168.1.10/24")));
        QVERIFY(!isDhcp(QString()));
        QVERIFY(!isDhcp(QStringLiteral("NODHCP")));
    }

    void whole()
    {
        qputenv("FREESBEE_NETWORK_SAMPLE", NETWORK_SAMPLE_DIR);
        SettingsNetwork network;
        QVERIFY(network.loaded());
        QCOMPARE(network.ports().size(), 2);
        const QVariantMap em0 = network.ports().at(0).toMap();
        QCOMPARE(em0.value(QStringLiteral("dhcp")).toBool(), true);
        QCOMPARE(em0.value(QStringLiteral("config")).toString(), QStringLiteral("DHCP"));
        const QVariantMap ue0 = network.ports().at(1).toMap();
        QCOMPARE(ue0.value(QStringLiteral("dhcp")).toBool(), false);
        QCOMPARE(network.gateway(), QStringLiteral("192.168.1.1"));
        QCOMPARE(network.gatewayInterface(), QStringLiteral("em0"));
        QCOMPARE(network.dns().size(), 2);
        qunsetenv("FREESBEE_NETWORK_SAMPLE");
    }

    // On FreeBSD, against the real ifconfig, route and sysrc: what is read
    // must make sense (CI's virtual machine has a vtnet port with the route).
    void live()
    {
#ifdef __FreeBSD__
        SettingsNetwork network;
        if (!network.loaded()) {
            QSignalSpy changed(&network, &SettingsNetwork::changed);
            QVERIFY(changed.wait(10000));
        }
        QStringList names;
        for (const QVariant &port : network.ports()) {
            const QString name = port.toMap().value(QStringLiteral("name")).toString();
            QVERIFY2(isWiredName(name), qPrintable(name));
            names.append(name);
        }
        qInfo() << "ports" << names << "gateway" << network.gateway() << "on" << network.gatewayInterface()
                << "dns" << network.dns();
        const QString via = network.gatewayInterface();
        if (!via.isEmpty() && isWiredName(via))
            QVERIFY2(names.contains(via), qPrintable(via));
#else
        QSKIP("FreeBSD only");
#endif
    }
};

QTEST_GUILESS_MAIN(TestNetwork)
#include "tst_network.moc"
