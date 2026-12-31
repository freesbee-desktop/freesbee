#include "notifications.h"
#include "sounds.h"

#include <sound.h>

#include <freesbee/desktopfile.h>
#include <freesbee/freesbeesettings.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#endif

namespace {

const QString dndKey = QStringLiteral("notifications/doNotDisturb");

// Long texts are cut: a banner is not a document.
QString clip(const QString &text, int max)
{
    const QString trimmed = text.trimmed();
    return trimmed.size() > max ? trimmed.left(max - 1) + QChar(0x2026) : trimmed;
}

} // namespace

// ------------------------------------------------------------------ Model

int NotificationModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QVariant NotificationModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const Item &item = m_items.at(index.row());
    switch (role) {
    case IdRole: return item.id;
    case AppNameRole: return item.appName;
    case SummaryRole: return item.summary;
    case BodyRole: return item.body;
    case IconRole: return item.iconSource;
    case ActionsRole: return item.actions;
    case HasDefaultRole: return item.hasDefault;
    case UrgencyRole: return item.urgency;
    case TimeRole: return item.time;
    default: return {};
    }
}

QHash<int, QByteArray> NotificationModel::roleNames() const
{
    return {{IdRole, "notificationId"}, {AppNameRole, "appName"}, {SummaryRole, "summary"},
            {BodyRole, "body"}, {IconRole, "iconSource"}, {ActionsRole, "actions"},
            {HasDefaultRole, "hasDefault"}, {UrgencyRole, "urgency"}, {TimeRole, "time"}};
}

qsizetype NotificationModel::indexOf(uint id) const
{
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id)
            return i;
    }
    return -1;
}

const NotificationModel::Item *NotificationModel::find(uint id) const
{
    const qsizetype i = indexOf(id);
    return i < 0 ? nullptr : &m_items.at(i);
}

void NotificationModel::prepend(const Item &item)
{
    beginInsertRows({}, 0, 0);
    m_items.prepend(item);
    endInsertRows();
    emit countChanged();
}

bool NotificationModel::remove(uint id)
{
    const qsizetype i = indexOf(id);
    if (i < 0)
        return false;
    beginRemoveRows({}, int(i), int(i));
    m_items.removeAt(i);
    endRemoveRows();
    emit countChanged();
    return true;
}

void NotificationModel::clear()
{
    if (m_items.isEmpty())
        return;
    beginResetModel();
    m_items.clear();
    endResetModel();
    emit countChanged();
}

QList<uint> NotificationModel::ids() const
{
    QList<uint> ids;
    for (const Item &item : m_items)
        ids << item.id;
    return ids;
}

// ---------------------------------------------------------------- D-Bus

#ifdef FREESBEE_HAVE_DBUS
class NotificationsAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    explicit NotificationsAdaptor(Notifications *parent)
        : QDBusAbstractAdaptor(parent), m_server(parent)
    {
        connect(parent, &Notifications::notificationClosed, this, &NotificationsAdaptor::NotificationClosed);
        connect(parent, &Notifications::actionInvoked, this, &NotificationsAdaptor::ActionInvoked);
    }

public slots:
    QStringList GetCapabilities() { return Notifications::capabilities(); }
    uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout)
    {
        return m_server->notify(app_name, replaces_id, app_icon, summary, body, actions, hints, expire_timeout);
    }
    void CloseNotification(uint id) { m_server->closeFromApp(id); }
    QString GetServerInformation(QString &vendor, QString &version, QString &spec_version)
    {
        vendor = QStringLiteral("Freesbee");
        version = QStringLiteral(FREESBEE_VERSION);
        spec_version = QStringLiteral("1.2");
        return QStringLiteral("freesbee-shell");
    }

signals:
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString &action_key);

private:
    Notifications *m_server;
};
#endif

// ---------------------------------------------------------------- Server

Notifications::Notifications(QObject *parent)
    : QObject(parent)
{
    auto *settings = Freesbee::Settings::instance();
    m_dnd = settings->value(dndKey, false).toBool();
    connect(settings, &Freesbee::Settings::changed, this, [this, settings] {
        const bool dnd = settings->value(dndKey, false).toBool();
        if (dnd == m_dnd)
            return;
        m_dnd = dnd;
        // Turned on: the banners showing step aside (critical ones stay).
        if (dnd) {
            const QList<uint> showing = m_banners.ids();
            for (uint id : showing) {
                const NotificationModel::Item *item = m_banners.find(id);
                if (item && item->urgency < 2) {
                    stopTimer(id);
                    m_banners.remove(id);
                }
            }
        }
        emit doNotDisturbChanged();
    });
}

Notifications::~Notifications() = default;

bool Notifications::doNotDisturb() const
{
    return m_dnd;
}

void Notifications::setDoNotDisturb(bool on)
{
    Freesbee::Settings::instance()->setValue(dndKey, on, false);
}

void Notifications::start()
{
#ifdef FREESBEE_HAVE_DBUS
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning("freesbee: notifications: no session bus");
        return;
    }
    new NotificationsAdaptor(this);
    if (!bus.registerObject(QStringLiteral("/org/freedesktop/Notifications"), this)) {
        qWarning("freesbee: notifications: could not register the object");
        return;
    }
    if (!bus.registerService(QStringLiteral("org.freedesktop.Notifications"))) {
        // Another daemon (mako, dunst) has it: theirs show, ours stay internal.
        qWarning("freesbee: notifications: org.freedesktop.Notifications is taken (another notification daemon?)");
        return;
    }
    m_serving = true;
    emit servingChanged();
#endif
}

QStringList Notifications::capabilities()
{
    // No body-markup, no images from hints: plain text and an icon.
    return {QStringLiteral("body"), QStringLiteral("actions"), QStringLiteral("persistence"),
            QStringLiteral("icon-static")};
}

QString Notifications::resolveIcon(const QString &appIcon, const QVariantMap &hints)
{
    const QStringList dataDirs = QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    auto fromName = [&dataDirs](const QString &icon) -> QString {
        if (icon.isEmpty())
            return {};
        if (icon.startsWith(QLatin1String("file://"))) {
            const QString path = QUrl(icon).toLocalFile();
            return QFileInfo(path).isFile() ? QUrl::fromLocalFile(path).toString() : QString();
        }
        if (QDir::isAbsolutePath(icon))
            return QFileInfo(icon).isFile() ? QUrl::fromLocalFile(icon).toString() : QString();
        const QString found = Freesbee::DesktopFile::findIcon(icon, dataDirs);
        return found.isEmpty() ? QString() : QUrl::fromLocalFile(found).toString();
    };
    for (const QString &key : {QStringLiteral("image-path"), QStringLiteral("image_path")}) {
        const QString found = fromName(hints.value(key).toString());
        if (!found.isEmpty())
            return found;
    }
    if (const QString found = fromName(appIcon); !found.isEmpty())
        return found;
    // The app's own icon, from its .desktop file.
    const QString entry = hints.value(QStringLiteral("desktop-entry")).toString();
    static const QRegularExpression safe(QStringLiteral("^[A-Za-z0-9._-]+$"));
    if (!entry.isEmpty() && safe.match(entry).hasMatch()) {
        const QStringList appDirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
        for (const QString &dir : appDirs) {
            const QString path = QDir(dir).filePath(entry + QStringLiteral(".desktop"));
            if (QFileInfo(path).isFile())
                return fromName(Freesbee::DesktopFile::read(path).value(QStringLiteral("Icon")));
        }
    }
    return {};
}

uint Notifications::notify(const QString &appName, uint replacesId, const QString &appIcon, const QString &summary,
                           const QString &body, const QStringList &actions, const QVariantMap &hints,
                           int expireTimeout)
{
    NotificationModel::Item item;
    item.appName = clip(appName, 80);
    item.summary = clip(summary, 200);
    item.body = clip(body, 1000);
    item.iconSource = resolveIcon(appIcon, hints);
    // Actions come in pairs: key, label.
    for (qsizetype i = 0; i + 1 < actions.size(); i += 2) {
        if (actions.at(i) == QLatin1String("default")) {
            item.hasDefault = true;
            continue;
        }
        if (item.actions.size() < 3)
            item.actions.append(QVariantMap{{QStringLiteral("key"), actions.at(i)},
                                            {QStringLiteral("label"), clip(actions.at(i + 1), 30)}});
    }
    bool ok = false;
    const int urgency = hints.value(QStringLiteral("urgency")).toInt(&ok);
    item.urgency = ok ? qBound(0, urgency, 2) : 1;
    item.resident = hints.value(QStringLiteral("resident")).toBool();
    item.transient = hints.value(QStringLiteral("transient")).toBool();
    item.timeoutMs = expireTimeout < 0 ? (item.urgency == 2 ? 0 : defaultTimeoutMs) : expireTimeout;
    item.sound = soundFor(item.urgency, hints);
    return show(item, replacesId);
}

uint Notifications::post(const QString &appName, const QString &summary, const QString &body,
                         const QString &iconName, const QStringList &argv, int urgency)
{
    NotificationModel::Item item;
    item.appName = appName;
    item.summary = summary;
    item.body = body;
    item.iconSource = resolveIcon(iconName, {});
    item.argv = argv;
    item.hasDefault = !argv.isEmpty();
    item.urgency = qBound(0, urgency, 2);
    item.timeoutMs = item.urgency == 2 ? 0 : defaultTimeoutMs;
    item.sound = soundFor(item.urgency, {});
    return show(item, 0);
}

uint Notifications::show(NotificationModel::Item item, uint replacesId)
{
    item.time = QDateTime::currentDateTime();
    const bool replacing = replacesId != 0 && (m_history.find(replacesId) || m_banners.find(replacesId));
    item.id = replacing ? replacesId : m_nextId++;
    if (m_nextId == 0)
        m_nextId = 1;

    // A replaced one moves to the top, as a new one would.
    m_history.remove(item.id);
    if (!item.transient) {
        m_history.prepend(item);
        while (m_history.count() > maxHistory) {
            const uint oldest = m_history.ids().constLast();
            m_history.remove(oldest);
            if (!m_banners.find(oldest))
                emit notificationClosed(oldest, Undefined);
        }
    }

    stopTimer(item.id);
    m_banners.remove(item.id);
    if (m_dnd && item.urgency < 2) {
        if (item.transient)
            emit notificationClosed(item.id, Expired);
        return item.id;
    }
    m_banners.prepend(item);
    // Too many: the oldest leaves the screen (it stays in the center).
    while (m_banners.count() > maxBanners) {
        const uint oldest = m_banners.ids().constLast();
        stopTimer(oldest);
        m_banners.remove(oldest);
        if (!m_history.find(oldest))
            emit notificationClosed(oldest, Expired);
    }
    startTimer(item);
    if (!replacing && !item.sound.isEmpty())
        Sounds::instance()->play(item.sound);
    return item.id;
}

QString Notifications::soundFor(int urgency, const QVariantMap &hints)
{
    if (hints.value(QStringLiteral("suppress-sound")).toBool() || urgency == 0)
        return {};
    const QString name = hints.value(QStringLiteral("sound-name")).toString();
    if (Freesbee::Sound::validName(name))
        return name;
    return urgency == 2 ? QStringLiteral("dialog-warning") : QStringLiteral("message-new-instant");
}

void Notifications::startTimer(const NotificationModel::Item &item)
{
    stopTimer(item.id);
    if (item.timeoutMs <= 0)
        return;
    auto *timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(item.timeoutMs);
    const uint id = item.id;
    const bool transient = item.transient;
    connect(timer, &QTimer::timeout, this, [this, id, transient] {
        stopTimer(id);
        m_banners.remove(id);
        // Kept in the center: not closed yet, unless it was never kept.
        if (transient || !m_history.find(id))
            emit notificationClosed(id, Expired);
    });
    m_timers.insert(id, timer);
    timer->start();
}

void Notifications::stopTimer(uint id)
{
    if (QTimer *timer = m_timers.take(id))
        timer->deleteLater();
}

void Notifications::hold(uint id, bool held)
{
    QTimer *timer = m_timers.value(id);
    if (!timer)
        return;
    if (held)
        timer->stop();
    else
        timer->start();  // the full time again, as on macOS
}

void Notifications::close(uint id, Reason reason)
{
    stopTimer(id);
    const bool wasBanner = m_banners.remove(id);
    const bool wasKept = m_history.remove(id);
    if (wasBanner || wasKept)
        emit notificationClosed(id, reason);
}

void Notifications::invoke(uint id, const QString &key)
{
    const NotificationModel::Item *found = m_history.find(id);
    if (!found)
        found = m_banners.find(id);
    if (!found)
        return;
    const NotificationModel::Item item = *found;
    if (!item.argv.isEmpty()) {
        if (key == QLatin1String("default"))
            QProcess::startDetached(item.argv.first(), item.argv.mid(1), QDir::homePath());
    } else {
        emit actionInvoked(id, key);
    }
    if (!item.resident)
        close(id, Dismissed);
}

void Notifications::dismiss(uint id)
{
    close(id, Dismissed);
}

void Notifications::closeFromApp(uint id)
{
    close(id, ClosedByApp);
}

void Notifications::clearHistory()
{
    const QList<uint> kept = m_history.ids();
    for (uint id : kept)
        close(id, Dismissed);
}

#include "notifications.moc"
