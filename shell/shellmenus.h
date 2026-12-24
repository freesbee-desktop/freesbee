#pragma once

#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusContext>
#endif

class QDBusServiceWatcher;

// The menus apps send for the top bar, over D-Bus (freesbee/dbus.h). Apps
// built with FreesbeeUI send them through MenuExport; the top bar asks for the
// focused app's and reports clicks back with activate().
//
// Any client on the user's session bus can publish menus under any app id:
// they all run as the user already. The shell drops an app's menus when the
// client that sent them leaves the bus.
class ShellMenus : public QObject
#ifdef FREESBEE_HAVE_DBUS
    , protected QDBusContext
#endif
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.freesbee.Shell.Menus")

    // Changes whenever any app's menus change; bind to it to refresh.
    Q_PROPERTY(int revision READ revision NOTIFY changed)

public:
    explicit ShellMenus(QObject *parent = nullptr);

    int revision() const { return m_revision; }

    // The app's menus: [{label, items: [{label, shortcut} or {separator}]}].
    Q_INVOKABLE QVariantList menus(const QString &appId) const;
    // A click on item `item` of menu `menu`, sent back to the app.
    Q_INVOKABLE void activate(const QString &appId, int menu, int item);

public slots:
    Q_SCRIPTABLE void Publish(const QString &appId, const QString &menus);
    Q_SCRIPTABLE void Withdraw(const QString &appId);

signals:
    Q_SCRIPTABLE void Activated(const QString &appId, int menu, int item);
    void changed();

private:
    struct Entry
    {
        QString sender;
        QVariantList menus;
    };

    void senderLeft(const QString &sender);

    QHash<QString, Entry> m_apps;
    QDBusServiceWatcher *m_watcher = nullptr;
    int m_revision = 0;
};
