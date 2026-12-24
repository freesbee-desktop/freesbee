#include "shellmenus.h"

#include <freesbee/dbus.h>

#include <QJsonArray>
#include <QJsonDocument>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#endif

ShellMenus::ShellMenus(QObject *parent)
    : QObject(parent)
{
#ifdef FREESBEE_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return;
    bus.registerObject(QString::fromLatin1(Freesbee::DBus::menusPath), this,
                       QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals);
    if (!bus.registerService(QString::fromLatin1(Freesbee::DBus::service)))
        qWarning("freesbee-shell: %s is taken; app menus stay out of the top bar",
                 Freesbee::DBus::service);
    m_watcher = new QDBusServiceWatcher(this);
    m_watcher->setConnection(bus);
    m_watcher->setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, &ShellMenus::senderLeft);
#endif
}

QVariantList ShellMenus::menus(const QString &appId) const
{
    return m_apps.value(appId).menus;
}

void ShellMenus::activate(const QString &appId, int menu, int item)
{
    emit Activated(appId, menu, item);
}

void ShellMenus::Publish(const QString &appId, const QString &menus)
{
    if (appId.isEmpty())
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(menus.toUtf8());
    if (!doc.isArray())
        return;
    Entry entry;
    entry.menus = doc.array().toVariantList();
#ifdef FREESBEE_HAVE_DBUS
    if (calledFromDBus()) {
        entry.sender = message().service();
        if (m_watcher && !m_watcher->watchedServices().contains(entry.sender))
            m_watcher->addWatchedService(entry.sender);
    }
#endif
    m_apps.insert(appId, entry);
    ++m_revision;
    emit changed();
}

void ShellMenus::Withdraw(const QString &appId)
{
    if (m_apps.remove(appId)) {
        ++m_revision;
        emit changed();
    }
}

void ShellMenus::senderLeft(const QString &sender)
{
#ifdef FREESBEE_HAVE_DBUS
    if (m_watcher)
        m_watcher->removeWatchedService(sender);
#endif
    bool removed = false;
    for (auto it = m_apps.begin(); it != m_apps.end();) {
        if (it->sender == sender) {
            it = m_apps.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (removed) {
        ++m_revision;
        emit changed();
    }
}
