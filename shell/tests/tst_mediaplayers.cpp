#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTest>

#include "mediaplayers.h"

// A media player on the bus (MPRIS), answered by hand.
class FakePlayer : public QDBusVirtualObject
{
public:
    QString identity = QStringLiteral("Fake Player");
    QString status = QStringLiteral("Paused");
    QVariantMap metadata;
    QStringList calls;

    QString introspect(const QString &) const override { return {}; }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &bus) override
    {
        if (m.member() == QLatin1String("GetAll")) {
            const QString interface = m.arguments().value(0).toString();
            QVariantMap v;
            if (interface == QLatin1String("org.mpris.MediaPlayer2")) {
                v = {{QStringLiteral("Identity"), identity},
                     {QStringLiteral("DesktopEntry"), QStringLiteral("fake")},
                     {QStringLiteral("CanRaise"), true}};
            } else {
                v = {{QStringLiteral("PlaybackStatus"), status},
                     {QStringLiteral("Metadata"), metadata},
                     {QStringLiteral("CanPlay"), true},
                     {QStringLiteral("CanPause"), true},
                     {QStringLiteral("CanGoNext"), true},
                     {QStringLiteral("CanGoPrevious"), false},
                     {QStringLiteral("CanControl"), true}};
            }
            bus.send(m.createReply(QVariant::fromValue(v)));
            return true;
        }
        calls.append(m.member());
        bus.send(m.createReply());
        return true;
    }

    // Says its properties changed, as players do.
    void announce(const QDBusConnection &bus)
    {
        QDBusMessage signal = QDBusMessage::createSignal(QStringLiteral("/org/mpris/MediaPlayer2"),
                                                         QStringLiteral("org.freedesktop.DBus.Properties"),
                                                         QStringLiteral("PropertiesChanged"));
        signal << QStringLiteral("org.mpris.MediaPlayer2.Player") << QVariantMap() << QStringList();
        bus.send(signal);
    }
};

class TestMediaPlayers : public QObject
{
    Q_OBJECT

    QProcess m_daemon;
    QString m_address;

    QDBusConnection startPlayer(const QString &name, FakePlayer &player)
    {
        QDBusConnection bus = QDBusConnection::connectToBus(m_address, name);
        bus.registerVirtualObject(QStringLiteral("/org/mpris/MediaPlayer2"), &player);
        bus.registerService(QStringLiteral("org.mpris.MediaPlayer2.") + name);
        return bus;
    }

private slots:
    void initTestCase()
    {
        // A bus of our own: CI runs the tests without one.
        const QString daemon = QStandardPaths::findExecutable(QStringLiteral("dbus-daemon"));
        if (daemon.isEmpty())
            QSKIP("no dbus-daemon");
        m_daemon.start(daemon, {QStringLiteral("--session"), QStringLiteral("--nofork"), QStringLiteral("--print-address")});
        QVERIFY(m_daemon.waitForReadyRead(5000));
        m_address = QString::fromLocal8Bit(m_daemon.readLine()).trimmed();
        QVERIFY(!m_address.isEmpty());
        qputenv("DBUS_SESSION_BUS_ADDRESS", m_address.toLocal8Bit());
    }

    void cleanupTestCase()
    {
        m_daemon.kill();
        m_daemon.waitForFinished();
    }

    void showsAndControls()
    {
        QTemporaryFile cover;
        QVERIFY(cover.open());

        // One already running when the shell starts.
        FakePlayer player;
        player.metadata = {{QStringLiteral("xesam:title"), QStringLiteral("Song")},
                           {QStringLiteral("xesam:artist"), QStringList{QStringLiteral("A"), QStringLiteral("B")}},
                           {QStringLiteral("mpris:artUrl"), QUrl::fromLocalFile(cover.fileName()).toString()}};
        QDBusConnection bus = startPlayer(QStringLiteral("fake"), player);

        MediaPlayers media;
        media.start();
        QTRY_COMPARE(media.count(), 1);
        QTRY_COMPARE(media.title(), QStringLiteral("Song"));
        QTRY_COMPARE(media.identity(), QStringLiteral("Fake Player"));
        QCOMPARE(media.artist(), QStringLiteral("A, B"));
        QCOMPARE(media.artUrl(), QUrl::fromLocalFile(cover.fileName()));
        QVERIFY(!media.playing());
        QVERIFY(media.canPlayPause());
        QVERIFY(media.canNext());
        QVERIFY(!media.canPrevious());

        media.playPause();
        media.next();
        media.raise();
        QTRY_COMPARE(player.calls, (QStringList{QStringLiteral("PlayPause"), QStringLiteral("Next"),
                                                QStringLiteral("Raise")}));

        // Art from the network is never loaded.
        player.metadata.insert(QStringLiteral("mpris:artUrl"), QStringLiteral("https://example.org/cover.jpg"));
        player.status = QStringLiteral("Playing");
        player.announce(bus);
        QTRY_VERIFY(media.playing());
        QCOMPARE(media.artUrl(), QUrl());

        // A second player that starts playing becomes current; switching
        // goes back to the first until another starts.
        FakePlayer other;
        other.identity = QStringLiteral("Other");
        QDBusConnection otherBus = startPlayer(QStringLiteral("other"), other);
        QTRY_COMPARE(media.count(), 2);
        QCOMPARE(media.identity(), QStringLiteral("Fake Player"));
        other.status = QStringLiteral("Playing");
        other.announce(otherBus);
        QTRY_COMPARE(media.identity(), QStringLiteral("Other"));
        media.switchPlayer();
        QCOMPARE(media.identity(), QStringLiteral("Fake Player"));

        // Players that quit go. (A connection closes once no copy holds it.)
        otherBus = QDBusConnection(QStringLiteral("none"));
        QDBusConnection::disconnectFromBus(QStringLiteral("other"));
        QTRY_COMPARE(media.count(), 1);
        bus = QDBusConnection(QStringLiteral("none"));
        QDBusConnection::disconnectFromBus(QStringLiteral("fake"));
        QTRY_COMPARE(media.count(), 0);
        QCOMPARE(media.title(), QString());
    }
};

QTEST_GUILESS_MAIN(TestMediaPlayers)
#include "tst_mediaplayers.moc"
