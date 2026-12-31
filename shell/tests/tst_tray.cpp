#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include "tray.h"

// What an app sends: pixmaps, a(iiay), and dbusmenu's layout, (ia{sv}av).
struct Pixmap
{
    int width = 0, height = 0;
    QByteArray bytes;
};
Q_DECLARE_METATYPE(Pixmap)

QDBusArgument &operator<<(QDBusArgument &arg, const Pixmap &p)
{
    arg.beginStructure();
    arg << p.width << p.height << p.bytes;
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, Pixmap &p)
{
    arg.beginStructure();
    arg >> p.width >> p.height >> p.bytes;
    arg.endStructure();
    return arg;
}

struct MenuNode
{
    int id = 0;
    QVariantMap props;
    QList<MenuNode> children;
};
Q_DECLARE_METATYPE(MenuNode)

QDBusArgument &operator<<(QDBusArgument &arg, const MenuNode &node)
{
    arg.beginStructure();
    arg << node.id << node.props;
    arg.beginArray(QMetaType::fromType<QDBusVariant>());
    for (const MenuNode &child : node.children)
        arg << QDBusVariant(QVariant::fromValue(child));
    arg.endArray();
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, MenuNode &)
{
    return arg;   // only sent
}

// An app with a tray icon: the item and its menu, answered by hand.
class FakeApp : public QDBusVirtualObject
{
public:
    QVariantMap props;
    MenuNode menu;
    bool hasActivate = true;
    int activated = 0;
    int contextMenus = 0;
    QList<QPair<int, QString>> events;

    QString introspect(const QString &) const override { return {}; }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &bus) override
    {
        const QString member = m.member();
        if (member == QLatin1String("GetAll")) {
            bus.send(m.createReply(QVariant::fromValue(props)));
        } else if (member == QLatin1String("Activate")) {
            if (!hasActivate) {
                bus.send(m.createErrorReply(QDBusError::UnknownMethod, QStringLiteral("no Activate")));
                return true;
            }
            ++activated;
            bus.send(m.createReply());
        } else if (member == QLatin1String("ContextMenu")) {
            ++contextMenus;
            bus.send(m.createReply());
        } else if (member == QLatin1String("AboutToShow")) {
            bus.send(m.createReply(false));
        } else if (member == QLatin1String("GetLayout")) {
            bus.send(m.createReply(QVariantList{uint(1), QVariant::fromValue(menu)}));
        } else if (member == QLatin1String("Event")) {
            events.append({m.arguments().value(0).toInt(), m.arguments().value(1).toString()});
            bus.send(m.createReply());
        } else {
            return false;
        }
        return true;
    }
};

class TestTray : public QObject
{
    Q_OBJECT

    QProcess m_daemon;
    QString m_address;

    // A solid 16×16 pixmap in ARGB32, network byte order.
    static Pixmap solid(QRgb colour)
    {
        Pixmap p{16, 16, {}};
        for (int i = 0; i < 16 * 16; ++i)
            for (int shift : {24, 16, 8, 0})
                p.bytes.append(char((colour >> shift) & 0xff));
        return p;
    }

    static MenuNode entry(int id, const QString &label, const QVariantMap &more = {})
    {
        QVariantMap props = more;
        props.insert(QStringLiteral("label"), label);
        return {id, props, {}};
    }

    // An app on its own connection, registered the way libappindicator does
    // (an object path on its connection).
    QDBusConnection startApp(const QString &name, FakeApp &app)
    {
        QDBusConnection bus = QDBusConnection::connectToBus(m_address, name);
        bus.registerVirtualObject(QStringLiteral("/StatusNotifierItem"), &app);
        bus.registerVirtualObject(QStringLiteral("/Menu"), &app);
        QDBusMessage reg = QDBusMessage::createMethodCall(QStringLiteral("org.kde.StatusNotifierWatcher"),
                                                          QStringLiteral("/StatusNotifierWatcher"),
                                                          QStringLiteral("org.kde.StatusNotifierWatcher"),
                                                          QStringLiteral("RegisterStatusNotifierItem"));
        reg << QStringLiteral("/StatusNotifierItem");
        bus.call(reg, QDBus::NoBlock);
        return bus;
    }

    static void fill(FakeApp &app)
    {
        app.props = {
            {QStringLiteral("Id"), QStringLiteral("fake")},
            {QStringLiteral("Title"), QStringLiteral("Fake App")},
            {QStringLiteral("Status"), QStringLiteral("Active")},
            {QStringLiteral("IconPixmap"), QVariant::fromValue(QList<Pixmap>{solid(0xffff0000)})},
            {QStringLiteral("Menu"), QVariant::fromValue(QDBusObjectPath(QStringLiteral("/Menu")))},
        };
        MenuNode more = entry(4, QStringLiteral("More"), {{QStringLiteral("children-display"), QStringLiteral("submenu")}});
        more.children = {entry(5, QStringLiteral("Deeper"))};
        app.menu = {0, {}, {
            entry(1, QStringLiteral("_Show"), {{QStringLiteral("toggle-type"), QStringLiteral("checkmark")},
                                               {QStringLiteral("toggle-state"), 1}}),
            {2, {{QStringLiteral("type"), QStringLiteral("separator")}}, {}},
            {3, {{QStringLiteral("type"), QStringLiteral("separator")}}, {}},
            entry(6, QStringLiteral("Hidden"), {{QStringLiteral("visible"), false}}),
            more,
            entry(7, QStringLiteral("Save__As"), {{QStringLiteral("enabled"), false}}),
        }};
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
        qDBusRegisterMetaType<Pixmap>();
        qDBusRegisterMetaType<QList<Pixmap>>();
        qDBusRegisterMetaType<MenuNode>();
    }

    void cleanupTestCase()
    {
        m_daemon.kill();
        m_daemon.waitForFinished();
    }

    void showsClicksAndMenus()
    {
        Tray tray;
        tray.start();
        QVERIFY(QDBusConnection::sessionBus().interface()->isServiceRegistered(
            QStringLiteral("org.kde.StatusNotifierWatcher")));

        FakeApp app;
        fill(app);
        QDBusConnection bus = startApp(QStringLiteral("app"), app);
        QTRY_COMPARE(tray.count(), 1);

        const QModelIndex row = tray.index(0);
        const int key = row.data(Tray::KeyRole).toInt();
        QCOMPARE(row.data(Tray::TitleRole).toString(), QStringLiteral("Fake App"));
        QCOMPARE(row.data(Tray::StatusRole).toString(), QStringLiteral("Active"));
        // Its pixels, in the right byte order.
        QCOMPARE(tray.image(key, QSize(16, 16)).pixelColor(8, 8), QColor(Qt::red));

        tray.activate(key, 10, 32);
        QTRY_COMPARE(app.activated, 1);

        // The menu: mnemonics gone, hidden entries and doubled separators
        // left out, the submenu kept.
        QVERIFY(tray.openMenu(key, 10, 32));
        QTRY_COMPARE(tray.menu().size(), 4);
        const QVariantList menu = tray.menu();
        QCOMPARE(menu.at(0).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Show"));
        QCOMPARE(menu.at(0).toMap().value(QStringLiteral("checked")).toBool(), true);
        QCOMPARE(menu.at(1).toMap().value(QStringLiteral("separator")).toBool(), true);
        QCOMPARE(menu.at(2).toMap().value(QStringLiteral("submenu")).toList().size(), 1);
        QCOMPARE(menu.at(3).toMap().value(QStringLiteral("label")).toString(), QStringLiteral("Save_As"));
        QCOMPARE(menu.at(3).toMap().value(QStringLiteral("enabled")).toBool(), false);
        tray.clicked(5);
        QTRY_VERIFY(app.events.contains(qMakePair(5, QStringLiteral("clicked"))));
        tray.closeMenu();
        QCOMPARE(tray.menuKey(), -1);

        // A change it announces is read again.
        app.props.insert(QStringLiteral("Title"), QStringLiteral("Renamed"));
        bus.send(QDBusMessage::createSignal(QStringLiteral("/StatusNotifierItem"),
                                            QStringLiteral("org.kde.StatusNotifierItem"), QStringLiteral("NewTitle")));
        QTRY_COMPARE(tray.index(0).data(Tray::TitleRole).toString(), QStringLiteral("Renamed"));

        // No Activate, only a menu: a left click asks for the menu.
        app.hasActivate = false;
        QSignalSpy wanted(&tray, &Tray::menuWanted);
        tray.activate(key, 10, 32);
        QTRY_COMPARE(wanted.size(), 1);

        // Another host, now that the shell is the watcher: it is only a host,
        // and shows the same icon.
        Tray second;
        second.start();
        QTRY_COMPARE(second.count(), 1);

        // The app quits: its icon goes. (The connection closes once no copy holds it.)
        bus = QDBusConnection(QStringLiteral("none"));
        QDBusConnection::disconnectFromBus(QStringLiteral("app"));
        QTRY_COMPARE(tray.count(), 0);
        QTRY_COMPARE(second.count(), 0);
    }

    void noMenuAsksTheApp()
    {
        Tray tray;
        tray.start();
        FakeApp app;
        fill(app);
        app.props.remove(QStringLiteral("Menu"));
        startApp(QStringLiteral("plain"), app);
        QTRY_COMPARE(tray.count(), 1);
        // No dbusmenu: the app is asked to show its own.
        QVERIFY(!tray.openMenu(tray.index(0).data(Tray::KeyRole).toInt(), 10, 32));
        QTRY_COMPARE(app.contextMenus, 1);
        QDBusConnection::disconnectFromBus(QStringLiteral("plain"));
        QTRY_COMPARE(tray.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TestTray)
#include "tst_tray.moc"
