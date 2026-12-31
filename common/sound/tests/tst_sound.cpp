#include "mixer.h"
#include "sound.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Freesbee::Sound;

class TestSound : public QObject
{
    Q_OBJECT

private:
    // <dir>/sounds/<theme>/index.theme, with the given Inherits, and empty
    // sound files (lookup only looks at names).
    static void makeTheme(const QString &dir, const QString &theme, const QString &inherits,
                          const QStringList &sounds)
    {
        const QString base = dir + QStringLiteral("/sounds/") + theme;
        QDir().mkpath(base + QStringLiteral("/stereo"));
        QFile index(base + QStringLiteral("/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Sound Theme]\nName=" + theme.toUtf8() + "\nDirectories=stereo\n");
        if (!inherits.isEmpty())
            index.write("Inherits=" + inherits.toUtf8() + "\n");
        index.write("\n[stereo]\nOutputProfile=stereo\n");
        for (const QString &sound : sounds) {
            QFile file(base + QStringLiteral("/stereo/") + sound + QStringLiteral(".oga"));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
    }

private slots:
    void names()
    {
        QVERIFY(validName(QStringLiteral("message-new-instant")));
        QVERIFY(validName(QStringLiteral("bell")));
        QVERIFY(!validName(QString()));
        QVERIFY(!validName(QStringLiteral("../../etc/passwd")));
        QVERIFY(!validName(QStringLiteral("/tmp/x")));
        QVERIFY(!validName(QStringLiteral("Bell")));
        QVERIFY(!validName(QStringLiteral("bell terminal")));
        QVERIFY(!validName(QString(65, QLatin1Char('a'))));
    }

    void lookup()
    {
        QTemporaryDir dir;
        makeTheme(dir.path(), QStringLiteral("nectar"), QStringLiteral("parent"),
                  {QStringLiteral("bell"), QStringLiteral("message-new-instant")});
        makeTheme(dir.path(), QStringLiteral("parent"), {}, {QStringLiteral("complete"), QStringLiteral("bell")});
        const Theme theme(QStringLiteral("nectar"), {dir.path()});
        const QString nectar = dir.path() + QStringLiteral("/sounds/nectar/stereo/");
        const QString parent = dir.path() + QStringLiteral("/sounds/parent/stereo/");

        // Its own first, then what it inherits.
        QCOMPARE(theme.find(QStringLiteral("bell")), nectar + QStringLiteral("bell.oga"));
        QCOMPARE(theme.find(QStringLiteral("complete")), parent + QStringLiteral("complete.oga"));
        // A longer name falls back by dropping its last part.
        QCOMPARE(theme.find(QStringLiteral("bell-terminal")), nectar + QStringLiteral("bell.oga"));
        QCOMPARE(theme.find(QStringLiteral("complete-download")), parent + QStringLiteral("complete.oga"));
        QCOMPARE(theme.find(QStringLiteral("message-new-instant")), nectar + QStringLiteral("message-new-instant.oga"));
        // Nothing for unknown or invalid names.
        QVERIFY(theme.find(QStringLiteral("dialog-error")).isEmpty());
        QVERIFY(theme.find(QStringLiteral("../parent/stereo/complete")).isEmpty());
    }

    void inheritanceLoop()
    {
        QTemporaryDir dir;
        makeTheme(dir.path(), QStringLiteral("a"), QStringLiteral("b"), {});
        makeTheme(dir.path(), QStringLiteral("b"), QStringLiteral("a"), {QStringLiteral("bell")});
        const Theme theme(QStringLiteral("a"), {dir.path()});
        QVERIFY(theme.find(QStringLiteral("bell")).endsWith(QStringLiteral("/b/stereo/bell.oga")));
    }

    void decodesNectar()
    {
        if (!canDecode())
            QSKIP("built without libvorbisfile");
        const QString file = QStringLiteral(FREESBEE_SOURCE_DIR "/config/sound-theme/stereo/bell.oga");
        const QVector<qint16> pcm = decode(file);
        // Stereo frames, about as long as the bell's file (0.47 s).
        QVERIFY(pcm.size() % 2 == 0);
        QVERIFY(pcm.size() > 48000 * 2 * 0.3);
        QVERIFY(pcm.size() < 48000 * 2 * 1.0);
        QVERIFY(decode(QStringLiteral(FREESBEE_SOURCE_DIR "/README.md")).isEmpty());
    }

    void outputName()
    {
        // As FreeBSD 15.1 writes /dev/sndstat: the default device's
        // description, without hardware ids.
        const QString sndstat = QStringLiteral(
            "Installed devices:\n"
            "pcm0: <Generic (0x1af40012) (Analog Line-out)> (play)\n"
            "pcm1: <Realtek ALC257 (0x10ec0257) (Analog)> (play/rec) default\n"
            "No devices installed from userspace.\n");
        QCOMPARE(Mixer::outputNameFromSndstat(sndstat), QStringLiteral("Realtek ALC257 (Analog)"));
        QVERIFY(Mixer::outputNameFromSndstat(QStringLiteral("Installed devices:\n")).isEmpty());
    }

    void plays()
    {
        QTemporaryDir dir;
        makeTheme(dir.path(), QStringLiteral("nectar"), {}, {QStringLiteral("bell"), QStringLiteral("complete")});
        Player player;
        player.setTheme(QStringLiteral("nectar"), {dir.path()});
        // No device: it starts, plays nothing, and says nothing.
        player.setDevice(dir.path() + QStringLiteral("/no-dsp"));
        QSignalSpy started(&player, &Player::started);

        QVERIFY(!player.play(QStringLiteral("bell")));   // off until turned on
        player.setEnabled(true);
        QVERIFY(player.play(QStringLiteral("bell-terminal")));
        QCOMPARE(started.size(), 1);
        QCOMPARE(started.at(0).at(1).toString(), dir.path() + QStringLiteral("/sounds/nectar/stereo/bell.oga"));
        // The same name again within the cooldown: one sound for a burst.
        QVERIFY(!player.play(QStringLiteral("bell-terminal")));
        // Another name is not held back.
        QVERIFY(player.play(QStringLiteral("complete")));
        QTest::qWait(Player::cooldownMs + 50);
        QVERIFY(player.play(QStringLiteral("bell-terminal")));
        // Nothing for what is not in the theme, an invalid name, or volume 0.
        QVERIFY(!player.play(QStringLiteral("dialog-error")));
        QVERIFY(!player.play(QStringLiteral("../bell")));
        player.setVolume(0);
        QTest::qWait(Player::cooldownMs + 50);
        QVERIFY(!player.play(QStringLiteral("bell")));
        player.waitForDone();
        QCOMPARE(started.size(), 3);
    }
};

QTEST_GUILESS_MAIN(TestSound)
#include "tst_sound.moc"
