#include "mediaplayers.h"

#include <QFileInfo>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

namespace {

const QString prefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString objectPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString rootInterface = QStringLiteral("org.mpris.MediaPlayer2");
const QString playerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString playingStatus = QStringLiteral("Playing");

} // namespace

MediaPlayers::MediaPlayers(QObject *parent) : QObject(parent) {}

const MediaPlayers::Player *MediaPlayers::current() const
{
    const Player *best = nullptr;
    for (const Player &p : m_players) {
        if (!m_pinned.isEmpty() && p.service == m_pinned)
            return &p;
        const bool on = p.status == playingStatus;
        const bool bestOn = best && best->status == playingStatus;
        if (!best || (on && !bestOn) || (on == bestOn && p.lastPlayed > best->lastPlayed))
            best = &p;
    }
    return best;
}

MediaPlayers::Player *MediaPlayers::find(const QString &service)
{
    for (Player &p : m_players)
        if (p.service == service)
            return &p;
    return nullptr;
}

void MediaPlayers::switchPlayer()
{
    const Player *now = current();
    if (!now || m_players.size() < 2)
        return;
    for (qsizetype i = 0; i < m_players.size(); ++i) {
        if (m_players.at(i).service == now->service) {
            m_pinned = m_players.at((i + 1) % m_players.size()).service;
            emit changed();
            return;
        }
    }
}

void MediaPlayers::playPause()
{
    call(playerInterface, QStringLiteral("PlayPause"));
}

void MediaPlayers::next()
{
    call(playerInterface, QStringLiteral("Next"));
}

void MediaPlayers::previous()
{
    call(playerInterface, QStringLiteral("Previous"));
}

void MediaPlayers::raise()
{
    call(rootInterface, QStringLiteral("Raise"));
}

#ifdef FREESBEE_HAVE_DBUS

void MediaPlayers::start()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    // Players come and go with their bus names.
    bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), this,
                SLOT(nameOwnerChanged(QString, QString, QString)));
    // Any player's properties changing (the owner tells which).
    bus.connect(QString(), objectPath, QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"), this, SLOT(propertiesChanged(QDBusMessage)));

    // The ones already running.
    QDBusMessage list = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
                                                       QStringLiteral("/org/freedesktop/DBus"),
                                                       QStringLiteral("org.freedesktop.DBus"),
                                                       QStringLiteral("ListNames"));
    auto *call = new QDBusPendingCallWatcher(bus.asyncCall(list), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QStringList> reply = *call;
        if (reply.isError())
            return;
        for (const QString &name : reply.value()) {
            if (!name.startsWith(prefix))
                continue;
            QDBusMessage owner = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
                                                                QStringLiteral("/org/freedesktop/DBus"),
                                                                QStringLiteral("org.freedesktop.DBus"),
                                                                QStringLiteral("GetNameOwner"));
            owner << name;
            auto *ownerCall = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(owner), this);
            connect(ownerCall, &QDBusPendingCallWatcher::finished, this, [this, name](QDBusPendingCallWatcher *c) {
                c->deleteLater();
                const QDBusPendingReply<QString> r = *c;
                if (!r.isError())
                    add(name, r.value());
            });
        }
    });
}

void MediaPlayers::nameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner)
{
    if (!name.startsWith(prefix))
        return;
    if (!oldOwner.isEmpty())
        remove(name);
    if (!newOwner.isEmpty())
        add(name, newOwner);
}

void MediaPlayers::add(const QString &service, const QString &owner)
{
    if (find(service))
        return;
    Player p;
    p.service = service;
    p.owner = owner;
    p.identity = service.mid(prefix.size()).section(u'.', 0, 0);
    m_players.append(p);
    fetch(service);
}

void MediaPlayers::remove(const QString &service)
{
    for (qsizetype i = 0; i < m_players.size(); ++i) {
        if (m_players.at(i).service == service) {
            m_players.removeAt(i);
            if (m_pinned == service)
                m_pinned.clear();
            emit changed();
            return;
        }
    }
}

void MediaPlayers::propertiesChanged(const QDBusMessage &message)
{
    for (const Player &p : std::as_const(m_players))
        if (p.owner == message.service())
            fetch(p.service);
}

void MediaPlayers::fetch(const QString &service)
{
    for (const QString &interface : {rootInterface, playerInterface}) {
        QDBusMessage get = QDBusMessage::createMethodCall(service, objectPath,
                                                          QStringLiteral("org.freedesktop.DBus.Properties"),
                                                          QStringLiteral("GetAll"));
        get << interface;
        auto *call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(get), this);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, service, interface](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QVariantMap> reply = *call;
            Player *p = find(service);
            if (!p || reply.isError())
                return;
            const QVariantMap v = reply.value();
            if (interface == rootInterface) {
                const QString identity = v.value(QStringLiteral("Identity")).toString();
                if (!identity.isEmpty())
                    p->identity = identity;
                p->desktopEntry = v.value(QStringLiteral("DesktopEntry")).toString();
                p->canRaise = v.value(QStringLiteral("CanRaise")).toBool();
                emit changed();
                return;
            }

            const QString status = v.value(QStringLiteral("PlaybackStatus")).toString();
            if (status == playingStatus && p->status != playingStatus) {
                p->lastPlayed = ++m_clock;
                // Another player starting takes over from the one chosen by hand.
                if (m_pinned != service)
                    m_pinned.clear();
            }
            p->status = status;
            p->canControl = v.value(QStringLiteral("CanControl"), true).toBool();
            p->canPlay = p->canControl && v.value(QStringLiteral("CanPlay")).toBool();
            p->canPause = p->canControl && v.value(QStringLiteral("CanPause")).toBool();
            p->canNext = p->canControl && v.value(QStringLiteral("CanGoNext")).toBool();
            p->canPrevious = p->canControl && v.value(QStringLiteral("CanGoPrevious")).toBool();

            QVariantMap meta;
            const QVariant m = v.value(QStringLiteral("Metadata"));
            if (m.canConvert<QDBusArgument>())
                meta = qdbus_cast<QVariantMap>(m.value<QDBusArgument>());
            else
                meta = m.toMap();
            p->title = meta.value(QStringLiteral("xesam:title")).toString();
            const QVariant artist = meta.value(QStringLiteral("xesam:artist"));
            p->artist = artist.canConvert<QStringList>() ? artist.toStringList().join(QStringLiteral(", "))
                                                         : artist.toString();
            // Local art only: nothing is fetched from the network.
            const QUrl art(meta.value(QStringLiteral("mpris:artUrl")).toString());
            p->artUrl = art.isLocalFile() && QFileInfo(art.toLocalFile()).isFile() ? art : QUrl();
            emit changed();
        });
    }
}

void MediaPlayers::call(const QString &interface, const QString &method)
{
    const Player *p = current();
    if (!p)
        return;
    QDBusConnection::sessionBus().call(
        QDBusMessage::createMethodCall(p->service, objectPath, interface, method), QDBus::NoBlock);
}

#else

void MediaPlayers::start() {}
void MediaPlayers::add(const QString &, const QString &) {}
void MediaPlayers::remove(const QString &) {}
void MediaPlayers::fetch(const QString &) {}
void MediaPlayers::call(const QString &, const QString &) {}

#endif
