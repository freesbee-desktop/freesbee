#include "menuexport.h"

#include <freesbee/dbus.h>

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#endif

MenuExport::MenuExport(QObject *parent)
    : QObject(parent)
{
#ifdef FREESBEE_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    bus.connect(QString::fromLatin1(Freesbee::DBus::service),
                QString::fromLatin1(Freesbee::DBus::menusPath),
                QString::fromLatin1(Freesbee::DBus::menusInterface),
                QStringLiteral("Activated"), this, SLOT(activated(QString,int,int)));
    // The shell may start, or restart, after the app: send the menus again.
    auto *watcher = new QDBusServiceWatcher(QString::fromLatin1(Freesbee::DBus::service), bus,
                                            QDBusServiceWatcher::WatchForRegistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &MenuExport::send);
#endif
}

QString MenuExport::appId() const
{
    // The Wayland app_id, which is what the shell sees for the window.
    const QString id = QGuiApplication::desktopFileName();
    return id.isEmpty() ? QCoreApplication::applicationName() : id;
}

void MenuExport::publish(const QJSValue &menus)
{
    m_menus = menus;
    QJsonArray list;
    const int count = menus.property(QStringLiteral("length")).toInt();
    for (int i = 0; i < count; ++i) {
        const QJSValue menu = menus.property(quint32(i));
        const QJSValue items = menu.property(QStringLiteral("items"));
        QJsonArray entries;
        const int n = items.property(QStringLiteral("length")).toInt();
        for (int j = 0; j < n; ++j) {
            const QJSValue item = items.property(quint32(j));
            if (item.property(QStringLiteral("separator")).toBool()) {
                entries << QJsonObject{{QStringLiteral("separator"), true}};
                continue;
            }
            QJsonObject entry{{QStringLiteral("label"), item.property(QStringLiteral("label")).toString()}};
            const QJSValue shortcut = item.property(QStringLiteral("shortcut"));
            if (shortcut.isString())
                entry.insert(QStringLiteral("shortcut"), shortcut.toString());
            entries << entry;
        }
        list << QJsonObject{{QStringLiteral("label"), menu.property(QStringLiteral("label")).toString()},
                            {QStringLiteral("items"), entries}};
    }
    const QByteArray json = QJsonDocument(list).toJson(QJsonDocument::Compact);
    if (json == m_json)
        return;
    m_json = json;
    send();
}

void MenuExport::send()
{
#ifdef FREESBEE_HAVE_DBUS
    if (m_json.isEmpty())
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(
        QString::fromLatin1(Freesbee::DBus::service), QString::fromLatin1(Freesbee::DBus::menusPath),
        QString::fromLatin1(Freesbee::DBus::menusInterface), QStringLiteral("Publish"));
    call << appId() << QString::fromUtf8(m_json);
    call.setAutoStartService(false);
    QDBusConnection::sessionBus().send(call);  // no reply needed
#endif
}

void MenuExport::activated(const QString &appId, int menu, int item)
{
    if (appId != this->appId())
        return;
    QJSValue action = m_menus.property(quint32(menu))
                          .property(QStringLiteral("items"))
                          .property(quint32(item))
                          .property(QStringLiteral("action"));
    if (action.isCallable())
        action.call();
}
