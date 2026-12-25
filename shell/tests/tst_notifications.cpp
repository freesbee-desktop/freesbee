#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <freesbee/freesbeesettings.h>

#include "notifications.h"

class TestNotifications : public QObject
{
    Q_OBJECT

    QTemporaryDir m_config;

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
