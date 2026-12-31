#include "tray.h"

#include <QCoreApplication>
#include <algorithm>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QIcon>
#include <QQuickImageProvider>
#include <QtEndian>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#endif

namespace {

Tray *s_instance = nullptr;

const QString itemInterface = QStringLiteral("org.kde.StatusNotifierItem");
const QString menuInterface = QStringLiteral("com.canonical.dbusmenu");
const QString watcherService = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString watcherPath = QStringLiteral("/StatusNotifierWatcher");

// Pixmaps and menus come from other programs: keep what is drawn or walked
// within reason.
constexpr int maxPixmapSide = 512;
constexpr int maxMenuDepth = 8;

class TrayImageProvider : public QQuickImageProvider
{
public:
    TrayImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    // id: <key>/<revision>; the revision only makes QML ask again.
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override
    {
        const QSize want = requested.isValid() ? requested : QSize(32, 32);
        QImage image = Tray::instance() ? Tray::instance()->image(id.section(u'/', 0, 0).toInt(), want) : QImage();
        if (image.isNull()) {
            image = QImage(want, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        }
        if (size)
            *size = image.size();
        return image;
    }
};

// A pixmap from the list an item sent, closest to `size` (the smallest at
// least as big, else the biggest), scaled to it.
QImage pickPixmap(const QList<QImage> &pixmaps, const QSize &size)
{
    const QImage *best = nullptr;
    for (const QImage &p : pixmaps) {
        if (!best) {
            best = &p;
            continue;
        }
        const bool fits = p.width() >= size.width();
        const bool bestFits = best->width() >= size.width();
        if ((fits && (!bestFits || p.width() < best->width())) || (!fits && !bestFits && p.width() > best->width()))
            best = &p;
    }
    if (!best)
        return {};
    return best->size() == size ? *best : best->scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
}

// An icon by name: a file, the app's own folder (IconThemePath), then the
// icon theme.
QImage themedIcon(const QString &name, const QString &themePath, const QSize &size)
{
    if (name.isEmpty())
        return {};
    if (QFileInfo(name).isAbsolute() && QFileInfo::exists(name))
        return QIcon(name).pixmap(size).toImage();
    if (!themePath.isEmpty() && QFileInfo(themePath).isDir()) {
        // Its own little theme (hicolor/22x22/apps/name.png) or a flat folder.
        QString found;
        int foundSide = 0;
        QDirIterator it(themePath, {name + QStringLiteral(".svg"), name + QStringLiteral(".png")}, QDir::Files,
                        QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString file = it.next();
            if (file.endsWith(QLatin1String(".svg")))
                return QIcon(file).pixmap(size).toImage();
            const int side = QImage(file).width();
            if (found.isEmpty() || (side >= size.width() && (foundSide < size.width() || side < foundSide))
                || (foundSide < size.width() && side > foundSide)) {
                found = file;
                foundSide = side;
            }
        }
        if (!found.isEmpty())
            return QImage(found).scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    const QIcon icon = QIcon::fromTheme(name);
    return icon.isNull() ? QImage() : icon.pixmap(size).toImage();
}

} // namespace

#ifdef FREESBEE_HAVE_DBUS

// org.kde.StatusNotifierWatcher, which apps register their icons with.
// Exported as it is: slots, signals and properties.
class StatusNotifierWatcher : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ registeredItems)
    Q_PROPERTY(bool IsStatusNotifierHostRegistered READ hostRegistered)
    Q_PROPERTY(int ProtocolVersion READ protocolVersion)

public:
    explicit StatusNotifierWatcher(Tray *tray) : QObject(tray), m_tray(tray) {}

    QStringList registeredItems() const { return m_items; }
    bool hostRegistered() const { return true; }   // the shell is one
    int protocolVersion() const { return 0; }

    void itemRemoved(const QString &item)
    {
        if (m_items.removeAll(item))
            emit StatusNotifierItemUnregistered(item);
    }

public slots:
    // `service` is a bus name, or an object path on the caller's connection
    // (libappindicator does that).
    Q_SCRIPTABLE void RegisterStatusNotifierItem(const QString &service)
    {
        QString name = service, path = QStringLiteral("/StatusNotifierItem");
        if (service.startsWith(u'/')) {
            name = message().service();
            path = service;
        }
        const QString item = name + path;
        if (m_items.contains(item))
            return;
        m_items.append(item);
        m_tray->addItem(name, path);
        emit StatusNotifierItemRegistered(item);
    }

    Q_SCRIPTABLE void RegisterStatusNotifierHost(const QString &) { emit StatusNotifierHostRegistered(); }

signals:
    Q_SCRIPTABLE void StatusNotifierItemRegistered(const QString &item);
    Q_SCRIPTABLE void StatusNotifierItemUnregistered(const QString &item);
    Q_SCRIPTABLE void StatusNotifierHostRegistered();
    Q_SCRIPTABLE void StatusNotifierHostUnregistered();

private:
    Tray *m_tray;
    QStringList m_items;
};

namespace {

// a(iiay), read from where `arg` stands.
QList<QImage> readPixmaps(const QDBusArgument &arg)
{
    QList<QImage> out;
    arg.beginArray();
    while (!arg.atEnd()) {
        int w = 0, h = 0;
        QByteArray bytes;
        arg.beginStructure();
        arg >> w >> h >> bytes;
        arg.endStructure();
        if (w <= 0 || h <= 0 || w > maxPixmapSide || h > maxPixmapSide || bytes.size() < qsizetype(w) * h * 4)
            continue;
        // ARGB32 in network byte order.
        QImage image(w, h, QImage::Format_ARGB32);
        const auto *src = reinterpret_cast<const uchar *>(bytes.constData());
        for (int y = 0; y < h; ++y) {
            auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < w; ++x)
                line[x] = qFromBigEndian<quint32>(src + (qsizetype(y) * w + x) * 4);
        }
        out.append(image);
    }
    arg.endArray();
    return out;
}

QList<QImage> readPixmaps(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>())
        return {};
    const QDBusArgument arg = value.value<QDBusArgument>();
    if (arg.currentSignature() != QLatin1String("a(iiay)"))
        return {};
    return readPixmaps(arg);
}

// ToolTip is (icon name, pixmaps, title, text): the title.
QString readToolTipTitle(const QVariant &value)
{
    if (!value.canConvert<QDBusArgument>())
        return {};
    const QDBusArgument arg = value.value<QDBusArgument>();
    if (arg.currentSignature() != QLatin1String("(sa(iiay)ss)"))
        return {};
    QString icon, title, text;
    arg.beginStructure();
    arg >> icon;
    readPixmaps(arg);   // steps over the pixmaps
    arg >> title >> text;
    arg.endStructure();
    return title;
}

// "_File" → "File", "a__b" → "a_b": dbusmenu labels mark mnemonics with "_".
QString stripMnemonic(QString label)
{
    label.replace(QLatin1String("__"), QStringLiteral("\x01"));
    label.remove(u'_');
    label.replace(u'\x01', u'_');
    return label;
}

QVariantList tidySeparators(const QVariantList &entries)
{
    QVariantList out;
    for (const QVariant &e : entries) {
        const bool separator = e.toMap().value(QStringLiteral("separator")).toBool();
        if (separator && (out.isEmpty() || out.last().toMap().value(QStringLiteral("separator")).toBool()))
            continue;
        out.append(e);
    }
    while (!out.isEmpty() && out.last().toMap().value(QStringLiteral("separator")).toBool())
        out.removeLast();
    return out;
}

// One node of a GetLayout reply, (ia{sv}av), as an entry; empty if hidden.
QVariantMap readMenuNode(const QDBusArgument &arg, int depth)
{
    int id = 0;
    QVariantMap props;
    QVariantList children;
    arg.beginStructure();
    arg >> id >> props;
    arg.beginArray();
    while (!arg.atEnd()) {
        QDBusVariant child;
        arg >> child;
        if (depth < maxMenuDepth && child.variant().canConvert<QDBusArgument>()) {
            const QVariantMap entry = readMenuNode(child.variant().value<QDBusArgument>(), depth + 1);
            if (!entry.isEmpty())
                children.append(entry);
        }
    }
    arg.endArray();
    arg.endStructure();

    if (!props.value(QStringLiteral("visible"), true).toBool())
        return {};
    QVariantMap entry{{QStringLiteral("id"), id}};
    if (props.value(QStringLiteral("type")).toString() == QLatin1String("separator")) {
        entry.insert(QStringLiteral("separator"), true);
        return entry;
    }
    entry.insert(QStringLiteral("label"), stripMnemonic(props.value(QStringLiteral("label")).toString()));
    entry.insert(QStringLiteral("enabled"), props.value(QStringLiteral("enabled"), true).toBool());
    entry.insert(QStringLiteral("toggle"), props.value(QStringLiteral("toggle-type")).toString());
    entry.insert(QStringLiteral("checked"), props.value(QStringLiteral("toggle-state")).toInt() == 1);
    if (!children.isEmpty() || props.value(QStringLiteral("children-display")).toString() == QLatin1String("submenu"))
        entry.insert(QStringLiteral("submenu"), tidySeparators(children));
    return entry;
}

} // namespace

#else
class StatusNotifierWatcher : public QObject
{
};
#endif

Tray::Tray(QObject *parent) : QAbstractListModel(parent)
{
    s_instance = this;
}

Tray::~Tray()
{
#ifdef FREESBEE_HAVE_DBUS
    // Give the names back (a shell that restarts, the tests).
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (m_watcher) {
        bus.unregisterObject(watcherPath);
        bus.unregisterService(watcherService);
    }
    if (!m_host.isEmpty())
        bus.unregisterService(m_host);
#endif
    if (s_instance == this)
        s_instance = nullptr;
}

Tray *Tray::instance()
{
    return s_instance;
}

QQuickImageProvider *Tray::imageProvider()
{
    return new TrayImageProvider;
}

int Tray::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant Tray::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case KeyRole:
        return item.key;
    case TitleRole:
        return item.title.isEmpty() ? item.id : item.title;
    case IconRole:
        return QStringLiteral("image://tray/%1/%2").arg(item.key).arg(item.revision);
    case StatusRole:
        return item.status;
    }
    return {};
}

QHash<int, QByteArray> Tray::roleNames() const
{
    return {{KeyRole, "key"}, {TitleRole, "title"}, {IconRole, "iconSource"}, {StatusRole, "status"}};
}

Tray::Item *Tray::find(int key)
{
    for (Item &item : m_items)
        if (item.key == key)
            return &item;
    return nullptr;
}

const Tray::Item *Tray::find(int key) const
{
    return const_cast<Tray *>(this)->find(key);
}

QImage Tray::image(int key, const QSize &size) const
{
    const Item *item = find(key);
    if (!item)
        return {};
    // Needing attention: its attention icon, when it has one.
    if (item->status == QLatin1String("NeedsAttention")) {
        QImage image = themedIcon(item->attentionIconName, item->themePath, size);
        if (image.isNull())
            image = pickPixmap(item->attentionPixmaps, size);
        if (!image.isNull())
            return image;
    }
    QImage image = themedIcon(item->iconName, item->themePath, size);
    return image.isNull() ? pickPixmap(item->pixmaps, size) : image;
}

#ifdef FREESBEE_HAVE_DBUS

void Tray::start()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning("freesbee: tray: no session bus");
        return;
    }

    // An item's program leaving the bus takes its icons with it.
    m_services = new QDBusServiceWatcher(this);
    m_services->setConnection(bus);
    m_services->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_services, &QDBusServiceWatcher::serviceUnregistered, this, &Tray::removeService);

    auto *watcher = new StatusNotifierWatcher(this);
    const bool registered = bus.registerObject(watcherPath, watcher, QDBusConnection::ExportScriptableContents
                                                                         | QDBusConnection::ExportAllProperties);
    if (registered && bus.registerService(watcherService)) {
        m_watcher = watcher;
    } else {
        // Another watcher (from another desktop's daemon): be a host of it.
        if (registered)
            bus.unregisterObject(watcherPath);
        delete watcher;
        qInfo("freesbee: tray: another program is the StatusNotifierWatcher; showing its icons");
        bus.connect(watcherService, watcherPath, QStringLiteral("org.kde.StatusNotifierWatcher"),
                    QStringLiteral("StatusNotifierItemRegistered"), this, SLOT(itemSignal(QDBusMessage)));
        QDBusMessage get = QDBusMessage::createMethodCall(watcherService, watcherPath,
                                                          QStringLiteral("org.freedesktop.DBus.Properties"),
                                                          QStringLiteral("Get"));
        get << QStringLiteral("org.kde.StatusNotifierWatcher") << QStringLiteral("RegisteredStatusNotifierItems");
        auto *call = new QDBusPendingCallWatcher(bus.asyncCall(get), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QDBusVariant> reply = *call;
            if (reply.isError())
                return;
            for (const QString &item : reply.value().variant().toStringList()) {
                const qsizetype slash = item.indexOf(u'/');
                addItem(slash < 0 ? item : item.left(slash), slash < 0 ? QStringLiteral("/StatusNotifierItem")
                                                                       : item.mid(slash));
            }
        });
    }

    // The host: its own name, which apps look for, and registered with the watcher.
    m_host = QStringLiteral("org.kde.StatusNotifierHost-%1").arg(QCoreApplication::applicationPid());
    const QString &host = m_host;
    bus.registerService(host);
    if (!m_watcher) {
        QDBusMessage reg = QDBusMessage::createMethodCall(watcherService, watcherPath,
                                                          QStringLiteral("org.kde.StatusNotifierWatcher"),
                                                          QStringLiteral("RegisterStatusNotifierHost"));
        reg << host;
        bus.asyncCall(reg);
    } else {
        emit m_watcher->StatusNotifierHostRegistered();
    }
}

void Tray::addItem(const QString &service, const QString &path)
{
    for (const Item &item : std::as_const(m_items))
        if (item.service == service && item.path == path)
            return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    Item item;
    item.key = m_nextKey++;
    item.service = service;
    item.path = path;
    item.owner = service.startsWith(u':') ? service : bus.interface()->serviceOwner(service).value();
    if (item.owner.isEmpty())
        return;   // already gone
    m_items.append(item);
    if (m_services)
        m_services->addWatchedService(service);
    watchItemSignals(item, true);
    fetch(item.key);
}

void Tray::removeService(const QString &service)
{
    for (qsizetype i = m_items.size() - 1; i >= 0; --i) {
        const Item item = m_items.at(i);
        if (item.service != service)
            continue;
        if (item.key == m_menuKey)
            closeMenu();
        watchItemSignals(item, false);
        if (m_watcher)
            m_watcher->itemRemoved(item.service + item.path);
        const int row = int(std::count_if(m_items.cbegin(), m_items.cbegin() + i, [](const Item &it) { return it.shown; }));
        if (item.shown)
            beginRemoveRows({}, row, row);
        m_items.removeAt(i);
        if (item.shown) {
            endRemoveRows();
            emit countChanged();
        }
    }
    if (m_services)
        m_services->removeWatchedService(service);
}

void Tray::watchItemSignals(const Item &item, bool on)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *name : {"NewTitle", "NewIcon", "NewAttentionIcon", "NewOverlayIcon", "NewToolTip", "NewStatus",
                             "NewIconThemePath", "NewMenu"}) {
        if (on)
            bus.connect(item.service, item.path, itemInterface, QLatin1String(name), this, SLOT(itemSignal(QDBusMessage)));
        else
            bus.disconnect(item.service, item.path, itemInterface, QLatin1String(name), this,
                           SLOT(itemSignal(QDBusMessage)));
    }
}

void Tray::itemSignal(const QDBusMessage &message)
{
    // From another watcher: a new item.
    if (message.member() == QLatin1String("StatusNotifierItemRegistered")) {
        const QString item = message.arguments().value(0).toString();
        const qsizetype slash = item.indexOf(u'/');
        addItem(slash < 0 ? item : item.left(slash),
                slash < 0 ? QStringLiteral("/StatusNotifierItem") : item.mid(slash));
        return;
    }
    // From an item: something changed, read it again.
    for (const Item &item : std::as_const(m_items))
        if (item.owner == message.service() && item.path == message.path())
            fetch(item.key);
}

void Tray::fetch(int key)
{
    const Item *item = find(key);
    if (!item)
        return;
    QDBusMessage get = QDBusMessage::createMethodCall(item->service, item->path,
                                                      QStringLiteral("org.freedesktop.DBus.Properties"),
                                                      QStringLiteral("GetAll"));
    get << itemInterface;
    auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(get), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, key](QDBusPendingCallWatcher *call) {
        fetched(key, call);
        call->deleteLater();
    });
}

void Tray::fetched(int key, QDBusPendingCallWatcher *call)
{
    const QDBusPendingReply<QVariantMap> reply = *call;
    Item *item = find(key);
    if (!item || reply.isError())
        return;
    const QVariantMap p = reply.value();
    item->id = p.value(QStringLiteral("Id")).toString();
    item->title = p.value(QStringLiteral("Title")).toString();
    if (item->title.isEmpty())
        item->title = readToolTipTitle(p.value(QStringLiteral("ToolTip")));
    item->status = p.value(QStringLiteral("Status"), QStringLiteral("Active")).toString();
    item->iconName = p.value(QStringLiteral("IconName")).toString();
    item->attentionIconName = p.value(QStringLiteral("AttentionIconName")).toString();
    item->themePath = p.value(QStringLiteral("IconThemePath")).toString();
    item->pixmaps = readPixmaps(p.value(QStringLiteral("IconPixmap")));
    item->attentionPixmaps = readPixmaps(p.value(QStringLiteral("AttentionIconPixmap")));
    const QVariant menu = p.value(QStringLiteral("Menu"));
    item->menuPath = menu.canConvert<QDBusObjectPath>() ? menu.value<QDBusObjectPath>().path() : menu.toString();
    if (item->menuPath == QLatin1String("/"))
        item->menuPath.clear();
    item->itemIsMenu = p.value(QStringLiteral("ItemIsMenu")).toBool();
    ++item->revision;

    int row = 0;
    for (const Item &other : std::as_const(m_items)) {
        if (other.key == key)
            break;
        row += other.shown ? 1 : 0;
    }
    if (!item->shown) {
        beginInsertRows({}, row, row);
        item->shown = true;
        endInsertRows();
        emit countChanged();
    } else {
        emit dataChanged(index(row), index(row));
    }
}

void Tray::callItem(int key, const QString &method, const QVariantList &args, bool menuOnFailure, int x)
{
    const Item *item = find(key);
    if (!item)
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(item->service, item->path, itemInterface, method);
    call.setArguments(args);
    auto *pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this,
            [this, key, menuOnFailure, x](QDBusPendingCallWatcher *pending) {
                pending->deleteLater();
                // Apps that have no Activate, only a menu.
                const Item *item = find(key);
                if (menuOnFailure && pending->isError() && item && !item->menuPath.isEmpty())
                    emit menuWanted(key, x);
            });
}

void Tray::activate(int key, int x, int y)
{
    const Item *item = find(key);
    if (!item)
        return;
    if (item->itemIsMenu && !item->menuPath.isEmpty()) {
        emit menuWanted(key, x);
        return;
    }
    callItem(key, QStringLiteral("Activate"), {x, y}, true, x);
}

void Tray::secondaryActivate(int key, int x, int y)
{
    callItem(key, QStringLiteral("SecondaryActivate"), {x, y});
}

bool Tray::openMenu(int key, int x, int y)
{
    const Item *item = find(key);
    if (!item)
        return false;
    if (item->menuPath.isEmpty()) {
        callItem(key, QStringLiteral("ContextMenu"), {x, y});
        return false;
    }
    closeMenu();
    m_menuKey = key;
    m_menuOwner = item->owner;
    m_menuPath = item->menuPath;
    watchMenuSignals(true);
    emit menuChanged();
    menuEvent(0, QStringLiteral("opened"));

    // Some apps fill the menu when told it is about to show: ask, then read.
    QDBusMessage call = QDBusMessage::createMethodCall(m_menuOwner, m_menuPath, menuInterface,
                                                       QStringLiteral("AboutToShow"));
    call << 0;
    const int generation = ++m_menuGeneration;
    auto *pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *pending) {
        pending->deleteLater();
        if (generation == m_menuGeneration)
            fetchMenu();
    });
    return true;
}

void Tray::closeMenu()
{
    if (m_menuKey < 0)
        return;
    menuEvent(0, QStringLiteral("closed"));
    watchMenuSignals(false);
    m_menuKey = -1;
    m_menuOwner.clear();
    m_menuPath.clear();
    m_menu.clear();
    ++m_menuGeneration;
    emit menuChanged();
}

void Tray::fetchMenu()
{
    if (m_menuKey < 0)
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(m_menuOwner, m_menuPath, menuInterface,
                                                       QStringLiteral("GetLayout"));
    call << 0 << -1 << QStringList();
    const int generation = m_menuGeneration;
    auto *pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *pending) {
        pending->deleteLater();
        const QDBusMessage reply = pending->reply();
        if (generation != m_menuGeneration || reply.type() != QDBusMessage::ReplyMessage
            || reply.arguments().size() < 2 || !reply.arguments().at(1).canConvert<QDBusArgument>())
            return;
        const QDBusArgument layout = reply.arguments().at(1).value<QDBusArgument>();
        if (layout.currentSignature() != QLatin1String("(ia{sv}av)"))
            return;
        m_menu = readMenuNode(layout, 0).value(QStringLiteral("submenu")).toList();
        emit menuChanged();
    });
}

void Tray::watchMenuSignals(bool on)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    for (const char *name : {"LayoutUpdated", "ItemsPropertiesUpdated"}) {
        if (on)
            bus.connect(m_menuOwner, m_menuPath, menuInterface, QLatin1String(name), this, SLOT(menuSignal(QDBusMessage)));
        else
            bus.disconnect(m_menuOwner, m_menuPath, menuInterface, QLatin1String(name), this,
                           SLOT(menuSignal(QDBusMessage)));
    }
}

void Tray::menuSignal(const QDBusMessage &message)
{
    if (message.service() == m_menuOwner && message.path() == m_menuPath)
        fetchMenu();
}

void Tray::menuEvent(int id, const QString &event)
{
    if (m_menuOwner.isEmpty())
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(m_menuOwner, m_menuPath, menuInterface, QStringLiteral("Event"));
    call << id << event << QVariant::fromValue(QDBusVariant(QVariant(0))) << uint(QDateTime::currentSecsSinceEpoch());
    QDBusConnection::sessionBus().call(call, QDBus::NoBlock);
}

void Tray::clicked(int id)
{
    menuEvent(id, QStringLiteral("clicked"));
}

void Tray::aboutToShow(int id)
{
    if (m_menuKey < 0)
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(m_menuOwner, m_menuPath, menuInterface,
                                                       QStringLiteral("AboutToShow"));
    call << id;
    const int generation = m_menuGeneration;
    auto *pending = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this, generation](QDBusPendingCallWatcher *pending) {
        pending->deleteLater();
        const QDBusPendingReply<bool> reply = *pending;
        if (generation == m_menuGeneration && !reply.isError() && reply.value())
            fetchMenu();
    });
}

#include "tray.moc"

#else

void Tray::start() {}
void Tray::addItem(const QString &, const QString &) {}
void Tray::removeService(const QString &) {}
void Tray::activate(int, int, int) {}
void Tray::secondaryActivate(int, int, int) {}
bool Tray::openMenu(int, int, int) { return false; }
void Tray::closeMenu() {}
void Tray::clicked(int) {}
void Tray::aboutToShow(int) {}

#endif
