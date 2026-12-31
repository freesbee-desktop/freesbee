#include "shellsounds.h"

#include <QTest>

// What apps may ask the shell to play (org.freesbee.Shell.Sounds.Play).
class TestShellSounds : public QObject
{
    Q_OBJECT

private slots:
    void appsSounds()
    {
        for (const char *name : {"screen-capture", "trash-empty", "complete-download", "complete", "bell",
                                 "dialog-error", "message-new-instant", "audio-test-signal"})
            QVERIFY2(ShellSounds::allowed(QLatin1String(name)), name);
    }

    // The shell's own, and what falls back to them: battery-low through Do
    // Not Disturb, the volume, devices, locking, login.
    void shellsOwn()
    {
        for (const char *name : {"battery-low", "battery-caution", "battery-low-critical", "audio-volume-change",
                                 "power-plug", "power-unplug", "device-added", "device-removed",
                                 "desktop-screen-lock", "desktop-login", "desktop-logout"})
            QVERIFY2(!ShellSounds::allowed(QLatin1String(name)), name);
    }

    void invalidNames()
    {
        for (const char *name : {"", "../etc/passwd", "Screen-Capture", "screen capture", "/usr/share/sounds/x.oga"})
            QVERIFY2(!ShellSounds::allowed(QLatin1String(name)), name);
    }

    // "batteryfoo" is not battery's.
    void prefixIsAWholePart()
    {
        QVERIFY(ShellSounds::allowed(QStringLiteral("devices-are-fine")));
        QVERIFY(ShellSounds::allowed(QStringLiteral("powerful")));
    }
};

QTEST_GUILESS_MAIN(TestShellSounds)
#include "tst_shellsounds.moc"
