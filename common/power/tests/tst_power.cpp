#include <QTest>

#include <power.h>

class TestPower : public QObject
{
    Q_OBJECT

private slots:
    void batteryHealth()
    {
        // acpiconf -i 0 on FreeBSD 15.
        const QString worn = QStringLiteral(
            "Design capacity:\t52000 mWh\n"
            "Last full capacity:\t44200 mWh\n"
            "Technology:\tsecondary (rechargeable)\n"
            "Design voltage:\t15360 mV\n"
            "State:\t\tdischarging\n"
            "Remaining capacity:\t64%\n");
        QCOMPARE(Freesbee::Power::batteryHealth(worn), 85);
        // A new battery may hold a little more than designed: never over 100.
        QCOMPARE(Freesbee::Power::batteryHealth(QStringLiteral("Design capacity:\t4000 mAh\nLast full capacity:\t4100 mAh\n")), 100);
        QCOMPARE(Freesbee::Power::batteryHealth(QStringLiteral("Design capacity:\tunknown\nLast full capacity:\t4100 mWh\n")), -1);
        QCOMPARE(Freesbee::Power::batteryHealth(QStringLiteral("Design capacity:\t0 mWh\nLast full capacity:\t0 mWh\n")), -1);
        QCOMPARE(Freesbee::Power::batteryHealth(QString()), -1);
    }

    void batteryFromAcpi()
    {
        using Freesbee::Power::batteryFromAcpi;
        // Charging: as ACPI says, whatever the percentage.
        auto b = batteryFromAcpi(99, 1, 0x02, -1);
        QCOMPARE(b.percent, 99);
        QVERIFY(b.onAC);
        QVERIFY(b.charging);
        // The firmware stopped at 99: that is full, not charging.
        b = batteryFromAcpi(99, 1, 0, -1);
        QCOMPARE(b.percent, 100);
        QVERIFY(!b.charging);
        // A charge limit (conservation mode) stays where it is.
        b = batteryFromAcpi(60, 1, 0, -1);
        QCOMPARE(b.percent, 60);
        QVERIFY(!b.charging);
        // State unknown: the percentage as it is, never called charging.
        b = batteryFromAcpi(99, 1, -1, -1);
        QCOMPARE(b.percent, 99);
        QVERIFY(!b.charging);
        // On battery: the time left, never charging nor rounded up.
        b = batteryFromAcpi(97, 0, 0x01, 245);
        QCOMPARE(b.percent, 97);
        QVERIFY(!b.onAC);
        QVERIFY(!b.charging);
        QCOMPARE(b.minutesLeft, 245);
        // No battery.
        b = batteryFromAcpi(-1, 1, -1, -1);
        QCOMPARE(b.percent, -1);
        QVERIFY(!b.onAC);
    }

    void unavailableOutsideFreeBSD()
    {
#ifndef __FreeBSD__
        QCOMPARE(Freesbee::Power::battery().percent, -1);
        QCOMPARE(Freesbee::Power::brightness(), -1);
        QVERIFY(!Freesbee::Power::setBrightness(50));
        QVERIFY(!Freesbee::Power::canSuspend());
#endif
    }
};

QTEST_GUILESS_MAIN(TestPower)
#include "tst_power.moc"
