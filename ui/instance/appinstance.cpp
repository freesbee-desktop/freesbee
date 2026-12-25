#include "appinstance.h"

#include <freesbee/application.h>
#include <freesbee/dbus.h>

#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPointer>
#include <QStandardPaths>
#include <QWindow>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#endif

namespace {

constexpr int waitMs = 2000;
constexpr qsizetype maxMessage = 64 * 1024;

QString socketPath()
{
    // XDG_RUNTIME_DIR, or a private folder Qt makes in /tmp.
    QString name = QGuiApplication::desktopFileName();
    if (name.isEmpty())
        name = QCoreApplication::applicationName();
    return QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + u'/' + name
           + QStringLiteral(".instance");
}

} // namespace

AppInstance::AppInstance(QObject *parent)
    : QObject(parent)
{
}

AppInstance *AppInstance::instance()
{
    static QPointer<AppInstance> self;
    if (!self)
        self = new AppInstance(QCoreApplication::instance());
    return self;
}

AppInstance *AppInstance::create(QQmlEngine *, QJSEngine *engine)
{
    AppInstance *self = instance();
    engine->setObjectOwnership(self, QJSEngine::CppOwnership);
    return self;
}

bool AppInstance::handOver(const QStringList &arguments)
{
    const QString path = socketPath();
    {
        QLocalSocket socket;
        socket.connectToServer(path);
        if (socket.waitForConnected(waitMs)) {
            socket.write(QJsonDocument(QJsonArray::fromStringList(arguments)).toJson(QJsonDocument::Compact) + '\n');
            socket.flush();
            // Its answer means it took them; a copy that hangs does not count.
            if (socket.waitForReadyRead(waitMs) && socket.readLine().trimmed() == "ok")
                return true;
        }
    }

    m_server = new QLocalServer(this);
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    if (!m_server->listen(path)) {
        // Left behind by a copy that crashed: nobody answered there.
        QLocalServer::removeServer(path);
        if (!m_server->listen(path)) {
            qWarning("freesbee: cannot listen on %s: later launches open another window",
                     qPrintable(path));
            return false;
        }
    }
    connect(m_server, &QLocalServer::newConnection, this, &AppInstance::accept);
    return false;
}

void AppInstance::accept()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        connect(socket, &QLocalSocket::readyRead, socket, [this, socket] {
            if (!socket->canReadLine()) {
                if (socket->bytesAvailable() > maxMessage)
                    socket->abort();
                return;
            }
            const QJsonDocument doc = QJsonDocument::fromJson(socket->readLine(maxMessage));
            QStringList arguments;
            for (const QJsonValue &value : doc.array())
                arguments << value.toString();
            socket->write("ok\n");
            socket->disconnectFromServer();
            received(arguments);
        });
    }
}

void AppInstance::received(const QStringList &arguments)
{
    raise();
    emit opened(arguments);
}

void AppInstance::raise()
{
    // The shell brings the window forward, from another workspace or
    // minimized: a Wayland app cannot focus itself.
#ifdef FREESBEE_HAVE_DBUS
    QDBusMessage call = QDBusMessage::createMethodCall(
        QString::fromLatin1(Freesbee::DBus::service), QString::fromLatin1(Freesbee::DBus::appsPath),
        QString::fromLatin1(Freesbee::DBus::appsInterface), QStringLiteral("Raise"));
    call << QGuiApplication::desktopFileName();
    QDBusConnection::sessionBus().send(call);
#endif
    // Elsewhere (another compositor), ask for focus ourselves.
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        if (window->isVisible() && window->type() == Qt::Window) {
            window->requestActivate();
        }
    }
}

namespace Freesbee {

bool openedElsewhere(const QStringList &arguments)
{
    // Screenshots and tests run alone.
    if (qEnvironmentVariableIsSet("FREESBEE_SCREENSHOT") || qEnvironmentVariableIsSet("FREESBEE_NEW_INSTANCE"))
        return false;
    return AppInstance::instance()->handOver(arguments);
}

} // namespace Freesbee
