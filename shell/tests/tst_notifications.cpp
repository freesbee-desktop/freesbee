#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <freesbee/freesbeesettings.h>

#include "notifications.h"
#include "sounds.h"

#include <sound.h>

class TestNotifications : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;
    QTemporaryDir m_data;

    uint send(Notifications &n, const QString &summary, const QStringList &actions = {},
              const QVariantMap &hints = {}, int timeout = -1, uint replaces = 0)
    {
        return n.notify(QStringLiteral("App"), replaces, QString(), summary, QStringLiteral("body"), actions, hints,
                        timeout);
    }

private slots:
    void initTestCase()
    {
        // settings.ini in a folder of our own, before anything reads it.
        qputenv("XDG_CONFIG_HOME", m_config.path().toLocal8Bit());
        // A sound theme of empty files (the player looks them up by name; no
        // device, so nothing plays).
        qputenv("XDG_DATA_HOME", m_data.path().toLocal8Bit());
        qputenv("FREESBEE_SOUND_DEVICE", m_data.filePath(QStringLiteral("no-dsp")).toLocal8Bit());
        const QString theme = m_data.filePath(QStringLiteral("sounds/nectar"));
        QDir().mkpath(theme + QStringLiteral("/stereo"));
        QFile index(theme + QStringLiteral("/index.theme"));
        QVERIFY(index.open(QIODevice::WriteOnly));
        index.write("[Sound Theme]\nName=Nectar\nDirectories=stereo\n\n[stereo]\nOutputProfile=stereo\n");
        for (const char *name : {"message-new-instant", "dialog-warning", "complete"}) {
            QFile file(theme + QStringLiteral("/stereo/") + QLatin1String(name) + QStringLiteral(".oga"));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
    }

    void init()
    {
        Freesbee::Settings::instance()->setValue(QStringLiteral("notifications/doNotDisturb"), false, false);
    }

    void showsAndKeeps()
    {
        Notifications n;
        const uint a = send(n, QStringLiteral("a"));
        const uint b = send(n, QStringLiteral("b"));
        QVERIFY(a != 0 && b != a);
        QCOMPARE(n.banners()->count(), 2);
        QCOMPARE(n.history()->count(), 2);
        QCOMPARE(n.history()->ids().first(), b);   // newest first
    }

    void actions()
    {
        Notifications n;
        QSignalSpy invoked(&n, &Notifications::actionInvoked);
        QSignalSpy closed(&n, &Notifications::notificationClosed);
        const uint id = send(n, QStringLiteral("mail"),
                             {QStringLiteral("default"), QStringLiteral("Open"), QStringLiteral("reply"), QStringLiteral("Reply")});
        const NotificationModel::Item *item = n.banners()->find(id);
        QVERIFY(item);
        QVERIFY(item->hasDefault);
        QCOMPARE(item->actions.size(), 1);   // "default" is the click, not a button
        n.invoke(id, QStringLiteral("reply"));
        QCOMPARE(invoked.size(), 1);
        QCOMPARE(invoked.at(0).at(1).toString(), QStringLiteral("reply"));
        QCOMPARE(closed.size(), 1);
        QCOMPARE(closed.at(0).at(1).toUInt(), uint(Notifications::Dismissed));
        QVERIFY(!n.history()->find(id));

        // resident: stays after an action.
        const uint r = send(n, QStringLiteral("player"), {QStringLiteral("pause"), QStringLiteral("Pause")},
                            {{QStringLiteral("resident"), true}});
        n.invoke(r, QStringLiteral("pause"));
        QVERIFY(n.history()->find(r));
    }

    void closing()
    {
        Notifications n;
        QSignalSpy closed(&n, &Notifications::notificationClosed);
        const uint id = send(n, QStringLiteral("x"));
        n.closeFromApp(id);
        QCOMPARE(closed.size(), 1);
        QCOMPARE(closed.at(0).at(1).toUInt(), uint(Notifications::ClosedByApp));
        n.closeFromApp(id);              // already gone: nothing
        QCOMPARE(closed.size(), 1);
        send(n, QStringLiteral("y"));
        send(n, QStringLiteral("z"));
        n.clearHistory();
        QCOMPARE(n.history()->count(), 0);
        QCOMPARE(n.banners()->count(), 0);
        QCOMPARE(closed.size(), 3);
    }

    void replaces()
    {
        Notifications n;
        const uint a = send(n, QStringLiteral("first"));
        send(n, QStringLiteral("other"));
        QCOMPARE(send(n, QStringLiteral("second"), {}, {}, -1, a), a);
        QCOMPARE(n.history()->count(), 2);
        QCOMPARE(n.history()->ids().first(), a);  // moved to the top
        QCOMPARE(n.history()->find(a)->summary, QStringLiteral("second"));
        // Unknown id to replace: a new one.
        QVERIFY(send(n, QStringLiteral("third"), {}, {}, -1, 9999) != 9999);
    }

    void bannersExpireButStayInTheCenter()
    {
        Notifications n;
        QSignalSpy closed(&n, &Notifications::notificationClosed);
        const uint kept = send(n, QStringLiteral("kept"), {}, {}, 50);
        const uint gone = send(n, QStringLiteral("gone"), {}, {{QStringLiteral("transient"), true}}, 50);
        QTRY_COMPARE(n.banners()->count(), 0);
        QVERIFY(n.history()->find(kept));
        QVERIFY(!n.history()->find(gone));
        QCOMPARE(closed.size(), 1);               // only the transient one
        QCOMPARE(closed.at(0).at(0).toUInt(), gone);
        QCOMPARE(closed.at(0).at(1).toUInt(), uint(Notifications::Expired));

        // Critical ones stay on screen; 0 means never too.
        send(n, QStringLiteral("critical"), {}, {{QStringLiteral("urgency"), QVariant::fromValue<uchar>(2)}});
        send(n, QStringLiteral("forever"), {}, {}, 0);
        QTest::qWait(100);
        QCOMPARE(n.banners()->count(), 2);
    }

    void atMostThreeBanners()
    {
        Notifications n;
        for (int i = 0; i < 5; ++i)
            send(n, QString::number(i));
        QCOMPARE(n.banners()->count(), Notifications::maxBanners);
        QCOMPARE(n.history()->count(), 5);
    }

    void doNotDisturb()
    {
        Notifications n;
        const uint showing = send(n, QStringLiteral("showing"));
        n.setDoNotDisturb(true);
        QVERIFY(n.doNotDisturb());
        QVERIFY(!n.banners()->find(showing));     // stepped aside
        QVERIFY(n.history()->find(showing));
        send(n, QStringLiteral("quiet"));
        QCOMPARE(n.banners()->count(), 0);
        send(n, QStringLiteral("critical"), {}, {{QStringLiteral("urgency"), QVariant::fromValue<uchar>(2)}});
        QCOMPARE(n.banners()->count(), 1);
        QCOMPARE(n.history()->count(), 3);
        n.setDoNotDisturb(false);
    }

    void soundForHints()
    {
        QCOMPARE(Notifications::soundFor(1, {}), QStringLiteral("message-new-instant"));
        QCOMPARE(Notifications::soundFor(2, {}), QStringLiteral("dialog-warning"));
        QCOMPARE(Notifications::soundFor(0, {}), QString());   // low urgency: silent
        QCOMPARE(Notifications::soundFor(1, {{QStringLiteral("suppress-sound"), true}}), QString());
        QCOMPARE(Notifications::soundFor(1, {{QStringLiteral("sound-name"), QStringLiteral("complete-download")}}),
                 QStringLiteral("complete-download"));
        // Not a name: the usual sound, never a path.
        QCOMPARE(Notifications::soundFor(1, {{QStringLiteral("sound-name"), QStringLiteral("../../x")}}),
                 QStringLiteral("message-new-instant"));
        // sound-file is ignored.
        QCOMPARE(Notifications::soundFor(1, {{QStringLiteral("sound-file"), QStringLiteral("/etc/passwd")}}),
                 QStringLiteral("message-new-instant"));
    }

    void soundsWhenShown()
    {
        Sounds::instance()->start();
        auto *player = Freesbee::Sound::Player::instance();
        QSignalSpy started(player, &Freesbee::Sound::Player::started);
        const auto rest = [] { QTest::qWait(Freesbee::Sound::Player::cooldownMs + 50); };
        Notifications n;

        const uint id = send(n, QStringLiteral("one"));
        QCOMPARE(started.size(), 1);
        QCOMPARE(started.last().at(0).toString(), QStringLiteral("message-new-instant"));
        // An update to it (a download's progress) is silent.
        rest();
        send(n, QStringLiteral("one, updated"), {}, {}, -1, id);
        QCOMPARE(started.size(), 1);

        // Do Not Disturb: silent, even when critical.
        n.setDoNotDisturb(true);
        send(n, QStringLiteral("quiet"));
        send(n, QStringLiteral("critical"), {}, {{QStringLiteral("urgency"), 2}});
        QCOMPARE(started.size(), 1);
        n.setDoNotDisturb(false);

        send(n, QStringLiteral("critical"), {}, {{QStringLiteral("urgency"), 2}});
        QCOMPARE(started.size(), 2);
        QCOMPARE(started.last().at(0).toString(), QStringLiteral("dialog-warning"));
        send(n, QStringLiteral("done"), {}, {{QStringLiteral("sound-name"), QStringLiteral("complete-download")}});
        QCOMPARE(started.size(), 3);
        QVERIFY(started.last().at(1).toString().endsWith(QStringLiteral("/stereo/complete.oga")));
        player->waitForDone();
    }

    void plainTextOnly()
    {
        QVERIFY(!Notifications::capabilities().contains(QStringLiteral("body-markup")));
        Notifications n;
        const uint id = n.notify(QStringLiteral("App"), 0, QString(), QString(QStringLiteral("x")).repeated(500),
                                 QString(), {QStringLiteral("odd")}, {}, -1);   // a key without a label
        QCOMPARE(n.history()->find(id)->summary.size(), 200);
        QVERIFY(n.history()->find(id)->actions.isEmpty());
    }

    void icons()
    {
        QTemporaryDir dir;
        const QString png = dir.filePath(QStringLiteral("i.png"));
        QFile f(png);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("x");
        f.close();
        QCOMPARE(Notifications::resolveIcon(png, {}), QUrl::fromLocalFile(png).toString());
        QCOMPARE(Notifications::resolveIcon(QUrl::fromLocalFile(png).toString(), {}), QUrl::fromLocalFile(png).toString());
        QCOMPARE(Notifications::resolveIcon(QString(), {{QStringLiteral("image-path"), png}}), QUrl::fromLocalFile(png).toString());
        QCOMPARE(Notifications::resolveIcon(dir.filePath(QStringLiteral("missing.png")), {}), QString());
        QCOMPARE(Notifications::resolveIcon(QString(), {{QStringLiteral("desktop-entry"), QStringLiteral("../../etc/passwd")}}), QString());
    }
};

QTEST_MAIN(TestNotifications)
#include "tst_notifications.moc"
