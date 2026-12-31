#include "devicesounds.h"

#include <QTest>

// devd's events, as FreeBSD 15.1 writes them for a USB stick.
static const QByteArray attach =
    "!system=USB subsystem=DEVICE type=ATTACH ugen=ugen0.2 cdev=ugen0.2 vendor=0x46f4 product=0x0001 "
    "devclass=0x00 devsubclass=0x00 sernum=\"1-0000:00:04.0-1\" release=0x0000 mode=host port=1 parent=ugen0.1";
static const QByteArray detach =
    "!system=USB subsystem=DEVICE type=DETACH ugen=ugen0.2 cdev=ugen0.2 vendor=0x46f4 product=0x0001 "
    "devclass=0x00 devsubclass=0x00 sernum=\"1-0000:00:04.0-1\" release=0x0000 mode=host port=1 parent=ugen0.1";

class TestDeviceSounds : public QObject
{
    Q_OBJECT

private slots:
    void plugAndUnplug()
    {
        DeviceSounds sounds;
        QCOMPARE(sounds.handle(attach, 1000), QStringLiteral("device-added"));
        QCOMPARE(sounds.handle(detach, 2000), QStringLiteral("device-removed"));
    }

    // One sound a device: its interfaces, the driver and the disk say nothing.
    void otherEventsAreQuiet()
    {
        DeviceSounds sounds;
        QVERIFY(sounds.handle(QByteArray(attach).replace("subsystem=DEVICE", "subsystem=INTERFACE"), 1000).isEmpty());
        QVERIFY(sounds.handle("+umass0 at bus=0 hubaddr=1 port=1 devaddr=2 interface=0 ugen=ugen0.2 on uhub0", 1000).isEmpty());
        QVERIFY(sounds.handle("-umass0 at   on uhub0", 1000).isEmpty());
        QVERIFY(sounds.handle("!system=DEVFS subsystem=CDEV type=CREATE cdev=da0", 1000).isEmpty());
        QVERIFY(sounds.handle("!system=GEOM subsystem=DEV type=CREATE cdev=da0", 1000).isEmpty());
        QVERIFY(sounds.handle("", 1000).isEmpty());
    }

    void hubsAreQuiet()
    {
        DeviceSounds sounds;
        QVERIFY(sounds.handle(QByteArray(attach).replace("devclass=0x00", "devclass=0x09"), 1000).isEmpty());
    }

    // Between suspend and a while after resume, devices attaching again
    // are not news.
    void quietAroundSleep()
    {
        DeviceSounds sounds;
        sounds.handle("!system=ACPI subsystem=Suspend type=3", 1000);
        QVERIFY(sounds.handle(detach, 1500).isEmpty());
        sounds.handle("!system=ACPI subsystem=Resume type=3", 60000);
        QVERIFY(sounds.handle(attach, 60000 + DeviceSounds::resumeQuietMs - 1).isEmpty());
        QCOMPARE(sounds.handle(attach, 60000 + DeviceSounds::resumeQuietMs), QStringLiteral("device-added"));
    }
};

QTEST_GUILESS_MAIN(TestDeviceSounds)
#include "tst_devicesounds.moc"
