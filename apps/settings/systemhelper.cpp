#include "systemhelper.h"

#include <QFileInfo>
#include <QJsonDocument>

#include <functional>

SystemHelper::SystemHelper(QObject *parent)
    : QObject(parent)
    , m_path(qEnvironmentVariable("FREESBEE_HELPER_SOCKET", QStringLiteral("/var/run/freesbee-helperd.sock")))
{
    connect(&m_socket, &QLocalSocket::readyRead, this, &SystemHelper::readReplies);
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        // The helper went away (or refused us): whatever was asked is lost.
        dropAll(tr("The system helper stopped."));
        probe();
    });
    probe();
}

void SystemHelper::probe()
{
    // Only whether the socket is there: connecting is left for the first
    // request, so opening Settings costs nothing.
    setAvailable(m_socket.state() == QLocalSocket::ConnectedState || QFileInfo(m_path).exists());
}

bool SystemHelper::ensureConnected()
{
    if (m_socket.state() == QLocalSocket::ConnectedState)
        return true;
    m_socket.abort();
    m_buffer.clear();
    m_socket.connectToServer(m_path);
    if (!m_socket.waitForConnected(1000)) {
        setAvailable(false);
        return false;
    }
    setAvailable(true);
    return true;
}

void SystemHelper::run(const QString &op, const QVariantMap &args)
{
    const Request request{m_nextId++, op, QJsonObject::fromVariantMap(args)};
    if (!ensureConnected()) {
        emit finished(op, false, tr("The system helper is not running."));
        return;
    }
    send(request);
}

void SystemHelper::send(const Request &request)
{
    m_sent.append(request);
    const QJsonObject message{{QStringLiteral("id"), request.id}, {QStringLiteral("op"), request.op},
                              {QStringLiteral("args"), request.args}};
    m_socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    m_socket.flush();
    setBusy(true);
}

void SystemHelper::authenticate(const QString &password)
{
    if (!ensureConnected()) {
        emit authFailed(tr("The system helper is not running."));
        return;
    }
    m_authId = m_nextId++;
    const QJsonObject message{{QStringLiteral("id"), m_authId}, {QStringLiteral("op"), QStringLiteral("auth")},
                              {QStringLiteral("args"), QJsonObject{{QStringLiteral("password"), password}}}};
    QByteArray line = QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
    m_socket.write(line);
    m_socket.flush();
    line.fill('\0');
    setBusy(true);
}

void SystemHelper::cancelAuth()
{
    const QList<Request> dropped = std::exchange(m_waitingAuth, {});
    for (const Request &request : dropped)
        emit finished(request.op, false, tr("Cancelled."));
}

void SystemHelper::readReplies()
{
    m_buffer += m_socket.readAll();
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QJsonDocument document = QJsonDocument::fromJson(m_buffer.left(newline));
        m_buffer.remove(0, newline + 1);
        if (document.isObject())
            handle(document.object());
    }
}

void SystemHelper::handle(const QJsonObject &reply)
{
    const int id = reply.value(QStringLiteral("id")).toInt();
    const bool ok = reply.value(QStringLiteral("ok")).toBool();
    const QString error = reply.value(QStringLiteral("error")).toString();

    // Signals go out after busy is right, so a handler sees the new state.
    std::function<void()> notify;
    if (id != 0 && id == m_authId) {
        m_authId = 0;
        if (ok) {
            const QList<Request> again = std::exchange(m_waitingAuth, {});
            for (const Request &request : again)
                send(request);
        } else {
            const QString why = error == QLatin1String("incorrect password") ? tr("Incorrect password.") : error;
            notify = [this, why] { emit authFailed(why); };
        }
    } else {
        for (qsizetype i = 0; i < m_sent.size(); ++i) {
            if (m_sent[i].id != id)
                continue;
            const Request request = m_sent.takeAt(i);
            if (!ok && reply.value(QStringLiteral("auth")).toBool()) {
                m_waitingAuth.append(request);
                if (m_waitingAuth.size() == 1)
                    notify = [this] { emit authNeeded(); };
            } else {
                notify = [this, op = request.op, ok, error] { emit finished(op, ok, error); };
            }
            break;
        }
    }
    setBusy(!m_sent.isEmpty() || m_authId != 0);
    if (notify)
        notify();
}

void SystemHelper::dropAll(const QString &error)
{
    m_authId = 0;
    QList<Request> dropped = std::exchange(m_sent, {});
    dropped += std::exchange(m_waitingAuth, {});
    setBusy(false);
    for (const Request &request : std::as_const(dropped))
        emit finished(request.op, false, error);
}

void SystemHelper::setBusy(bool busy)
{
    if (busy != m_busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void SystemHelper::setAvailable(bool available)
{
    if (available != m_available) {
        m_available = available;
        emit availableChanged();
    }
}
