#pragma once

#include <QAbstractListModel>
#include <QImage>
#include <QList>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusMessage>
#endif

class QDBusPendingCallWatcher;
class QDBusServiceWatcher;
class QQuickImageProvider;
class StatusNotifierWatcher;

// The system tray: the icons apps put there (Telegram, KeePassXC, Nextcloud,
// Steam), shown in the top bar, with their menus.
//
// Apps speak StatusNotifierItem over D-Bus. The shell is the watcher
// (org.kde.StatusNotifierWatcher), which apps register their icons with, and
// the host, which shows them. If another watcher already runs, the shell is
// only a host and reads its icons from it. An icon's menu comes over
// com.canonical.dbusmenu.
//
// For QML, a list model of the icons (key, title, iconSource, status), what
// clicks do, and the open menu as data. Icons are drawn by the "tray" image
// provider (main.cpp adds it): image://tray/<key>/<revision>.
class Tray : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    // The item whose menu is open (-1: none) and the menu: [{ id, label,
    // enabled, toggle ("", "checkmark", "radio"), checked, submenu: [...] }
    // or { id, separator: true }]. Empty while it loads.
    Q_PROPERTY(int menuKey READ menuKey NOTIFY menuChanged)
    Q_PROPERTY(QVariantList menu READ menu NOTIFY menuChanged)

public:
    enum Role { KeyRole = Qt::UserRole + 1, TitleRole, IconRole, StatusRole };

    explicit Tray(QObject *parent = nullptr);
    ~Tray() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_items.size()); }
    int menuKey() const { return m_menuKey; }
    QVariantList menu() const { return m_menu; }

    // On the session bus: the watcher's name if free, and the host's.
    void start();

    // A left click at (x, y) on the screen: the app shows its window, or
    // its menu if that is all it has (menuWanted).
    Q_INVOKABLE void activate(int key, int x, int y);
    // A middle click.
    Q_INVOKABLE void secondaryActivate(int key, int x, int y);
    // A right click: false if the item has no menu of the kind the shell
    // draws, in which case the app was asked to show its own.
    Q_INVOKABLE bool openMenu(int key, int x, int y);
    Q_INVOKABLE void closeMenu();
    // A menu entry clicked, and a submenu about to show (apps that fill
    // their submenus when asked).
    Q_INVOKABLE void clicked(int id);
    Q_INVOKABLE void aboutToShow(int id);

    // The icon for image://tray/<key>/..., at about `size`.
    QImage image(int key, const QSize &size) const;
    static QQuickImageProvider *imageProvider();
    static Tray *instance();

    // For the watcher.
    void addItem(const QString &service, const QString &path);
    void removeService(const QString &service);

signals:
    void countChanged();
    void menuChanged();
    // A left click that only the menu answers: open it under x.
    void menuWanted(int key, int x);

#ifdef FREESBEE_HAVE_DBUS
private slots:
    void itemSignal(const QDBusMessage &message);
    void menuSignal(const QDBusMessage &message);
#endif

private:
    struct Item
    {
        int key = 0;
        QString service;     // as registered: a bus name
        QString owner;       // its unique name, which signals come from
        QString path;
        bool shown = false;  // in the model (properties read)
        int revision = 0;
        QString id, title, status;
        QString iconName, attentionIconName, themePath;
        QList<QImage> pixmaps, attentionPixmaps;
        QString menuPath;
        bool itemIsMenu = false;
    };

    Item *find(int key);
    const Item *find(int key) const;
    void fetch(int key);
    void fetched(int key, QDBusPendingCallWatcher *call);
    void callItem(int key, const QString &method, const QVariantList &args,
                  bool menuOnFailure = false, int x = 0);
    void fetchMenu();
    void watchItemSignals(const Item &item, bool on);
    void watchMenuSignals(bool on);
    void menuEvent(int id, const QString &event);

    QList<Item> m_items;
    int m_nextKey = 1;
    StatusNotifierWatcher *m_watcher = nullptr;   // ours, or null: another's
    QDBusServiceWatcher *m_services = nullptr;    // the items' programs
    QString m_host;                               // our host name, once started

    int m_menuKey = -1;
    QString m_menuOwner, m_menuPath;
    QVariantList m_menu;
    int m_menuGeneration = 0;
};
