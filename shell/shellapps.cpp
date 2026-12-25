#include "shellapps.h"

#include <freesbee/dbus.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#endif

ShellApps::ShellApps(QObject *parent)
    : QObject(parent)
{
#ifdef FREESBEE_HAVE_DBUS
    // The service name itself is taken by ShellMenus.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected())
        bus.registerObject(QString::fromLatin1(Freesbee::DBus::appsPath), this, QDBusConnection::ExportScriptableSlots);
#endif
}

void ShellApps::Raise(const QString &appId)
{
    if (!appId.isEmpty())
        emit raiseRequested(appId);
}
