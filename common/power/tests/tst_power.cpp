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
