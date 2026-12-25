#include <QTest>

#include "system.h"

class TestSystem : public QObject
{
    Q_OBJECT

private slots:
    void wifi_data()
    {
        QTest::addColumn<QString>("ifconfig");
        QTest::addColumn<bool>("device");
        QTest::addColumn<bool>("on");
        QTest::addColumn<QString>("network");

        const QString re0 = QStringLiteral(
            "re0: flags=1008843<UP,BROADCAST,RUNNING,SIMPLEX,MULTICAST,LOWER_UP> metric 0 mtu 1500\n"
            "\tether 00:11:22:33:44:55\n"
            "\tinet 192.168.100.20 netmask 0xffffff00 broadcast 192.168.100.255\n"
            "\tstatus: active\n");
        const QString lo0 = QStringLiteral(
            "lo0: flags=1008049<UP,LOOPBACK,RUNNING,MULTICAST,LOWER_UP> metric 0 mtu 16384\n"
            "\tinet 127.0.0.1 netmask 0xff000000\n");

        QTest::newRow("no wlan") << re0 + lo0 << false << false << QString();
        QTest::newRow("connected") << re0 + QStringLiteral(
            "wlan0: flags=8843<UP,BROADCAST,RUNNING,SIMPLEX,MULTICAST> metric 0 mtu 1500\n"
            "\tether 66:77:88:99:aa:bb\n"
            "\tinet 192.168.100.32 netmask 0xffffff00 broadcast 192.168.100.255\n"
            "\tgroups: wlan\n"
            "\tssid \"Vizinho 5G\" channel 36 (5180 MHz 11a ht/40+) bssid 00:aa:bb:cc:dd:ee\n"
            "\tregdomain FCC country US authmode WPA2/802.11i privacy ON\n"
            "\tstatus: associated\n") + lo0
            << true << true << QStringLiteral("Vizinho 5G");
        QTest::newRow("plain name") << QStringLiteral(
            "wlan0: flags=8843<UP,BROADCAST,RUNNING,SIMPLEX,MULTICAST> metric 0 mtu 1500\n"
            "\tssid casa channel 6 (2437 MHz 11g ht/20) bssid 00:aa:bb:cc:dd:ee\n"
            "\tstatus: associated\n")
            << true << true << QStringLiteral("casa");
        QTest::newRow("up, searching") << QStringLiteral(
            "wlan0: flags=8843<UP,BROADCAST,RUNNING,SIMPLEX,MULTICAST> metric 0 mtu 1500\n"
            "\tssid \"\" channel 1 (2412 MHz 11b)\n"
            "\tstatus: no carrier\n")
            << true << true << QString();
        QTest::newRow("down") << QStringLiteral(
            "wlan0: flags=8802<BROADCAST,SIMPLEX,MULTICAST> metric 0 mtu 1500\n"
            "\tssid casa channel 6 (2437 MHz 11g ht/20) bssid 00:aa:bb:cc:dd:ee\n"
            "\tstatus: no carrier\n")
            << true << false << QString();
        // UPPER or the like must not read as UP.
        QTest::newRow("not UP") << QStringLiteral("wlan0: flags=8802<BROADCAST,UPPER> metric 0 mtu 1500\n")
            << true << false << QString();
    }

    void wifi()
    {
        QFETCH(QString, ifconfig);
        const System::WifiState state = System::parseWifi(ifconfig);
        QTEST(state.device, "device");
        QTEST(state.on, "on");
        QTEST(state.network, "network");
    }
};

QTEST_GUILESS_MAIN(TestSystem)
#include "tst_system.moc"
