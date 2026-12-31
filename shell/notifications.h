#pragma once

#include <QAbstractListModel>
#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QTimer;

// Notifications in a list for QML: the banners showing now, or the
// notification center's history (newest first).
class NotificationModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    struct Item
    {
        uint id = 0;
        QString appName, summary, body;
        QString iconSource;        // file URL, or "" (QML shows a bell)
        QVariantList actions;      // [{ key, label }], "default" left out
        bool hasDefault = false;   // clicking the notification does something
        int urgency = 1;           // 0 low, 1 normal, 2 critical
        bool resident = false;     // stays after an action
        bool transient = false;    // not kept in the history
        QStringList argv;          // freesbee's own: what "default" runs
        QDateTime time;
        int timeoutMs = 0;         // banner time; 0 never goes by itself
        QString sound;             // played when it shows (soundFor()); "" none
    };

    enum Role { IdRole = Qt::UserRole + 1, AppNameRole, SummaryRole, BodyRole, IconRole, ActionsRole,
                HasDefaultRole, UrgencyRole, TimeRole };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_items.size()); }
    const Item *find(uint id) const;
    void prepend(const Item &item);
    bool remove(uint id);
    void clear();
    QList<uint> ids() const;

signals:
    void countChanged();

private:
    qsizetype indexOf(uint id) const;
    QList<Item> m_items;
};

// freesbee's notification server: org.freedesktop.Notifications on the
// session bus (Desktop Notifications spec 1.2), so any app's notifications
// show, plus freesbee's own (post()). A notification shows as a banner under
// the top bar, goes away by itself after a few seconds (critical ones stay)
// and waits in the notification center under the clock until dismissed.
// Do Not Disturb (settings.ini, notifications/doNotDisturb) keeps all but
// critical ones out of sight.
//
// Plain text only: apps are told there is no body markup, so a notification
// can load nothing from anywhere.
//
// A notification that shows makes a sound (soundFor(), through Sounds); an
// update to one already showing (replaces_id) doesn't.
class Notifications : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(NotificationModel *banners READ banners CONSTANT)
    Q_PROPERTY(NotificationModel *history READ history CONSTANT)
    // The session bus name is ours (no other notification daemon has it).
    Q_PROPERTY(bool serving READ serving NOTIFY servingChanged)
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY doNotDisturbChanged)

public:
    explicit Notifications(QObject *parent = nullptr);
    ~Notifications() override;

    NotificationModel *banners() { return &m_banners; }
    NotificationModel *history() { return &m_history; }
    bool serving() const { return m_serving; }
    bool doNotDisturb() const;
    void setDoNotDisturb(bool on);

    // Takes org.freedesktop.Notifications on the session bus (the shell does
    // at login; previews do not).
    void start();

    // freesbee's own (updates found, say). `argv` runs when it is clicked.
    Q_INVOKABLE uint post(const QString &appName, const QString &summary, const QString &body,
                          const QString &iconName = {}, const QStringList &argv = {}, int urgency = 1);

    // From QML: an action button, or "default" for a click on it.
    Q_INVOKABLE void invoke(uint id, const QString &key);
    // Closed by the user (X, or removed from the center).
    Q_INVOKABLE void dismiss(uint id);
    // Mouse over a banner: it waits.
    Q_INVOKABLE void hold(uint id, bool held);
    Q_INVOKABLE void clearHistory();

    // The D-Bus methods (NotificationsAdaptor calls these).
    uint notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int expireTimeout);
    void closeFromApp(uint id);
    static QStringList capabilities();

    // Closed reasons (spec): 1 expired, 2 dismissed by the user, 3 closed by
    // the app, 4 other.
    enum Reason : uint { Expired = 1, Dismissed = 2, ClosedByApp = 3, Undefined = 4 };

    static constexpr int defaultTimeoutMs = 5000;
    static constexpr int maxBanners = 3;
    static constexpr int maxHistory = 50;

    // An icon for app_icon / image-path / desktop-entry: a file URL or "".
    static QString resolveIcon(const QString &appIcon, const QVariantMap &hints);
    // The sound a notification plays, by its hints: none for suppress-sound
    // or low urgency, the app's sound-name when it is a valid theme name,
    // dialog-warning when critical, else message-new-instant. sound-file is
    // ignored: no app makes the shell read a file it names.
    static QString soundFor(int urgency, const QVariantMap &hints);

signals:
    void servingChanged();
    void doNotDisturbChanged();
    // For the D-Bus adaptor.
    void notificationClosed(uint id, uint reason);
    void actionInvoked(uint id, const QString &key);

private:
    uint show(NotificationModel::Item item, uint replacesId);
    void startTimer(const NotificationModel::Item &item);
    void stopTimer(uint id);
    void close(uint id, Reason reason);

    NotificationModel m_banners;
    NotificationModel m_history;
    QHash<uint, QTimer *> m_timers;
    uint m_nextId = 1;
    bool m_serving = false;
    bool m_dnd = false;
};
