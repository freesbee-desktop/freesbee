#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QLocalServer>
#include <QPointer>
#include <QQueue>
#include <QStringList>

class QLocalSocket;
class QProcess;

namespace Freesbee::Helper {

struct Options
{
    QString socketPath = QStringLiteral("/var/run/freesbee-helperd.sock");
    QString group = QStringLiteral("wheel");     // who may connect (and root)
    QString pamService = QStringLiteral("freesbee-helper");
    bool dryRun = false;                         // run nothing, log instead
};

// One client: who it is, whether it typed its password, and its requests,
// handled one at a time in order.
class Connection : public QObject
{
    Q_OBJECT

public:
    Connection(QLocalSocket *socket, uid_t uid, const QString &user, const Options &options, QObject *parent);
    ~Connection() override;

private:
    void readLines();
    void handle(const QByteArray &line);
    void next();
    void reply(const QJsonObject &message);
    void replyError(const QJsonValue &id, const QString &error);
    void authenticate(const QJsonValue &id, const QString &password);
    void run(const QJsonValue &id, const QString &op, const QJsonObject &args);
    void runCommand();

    QLocalSocket *m_socket;
    uid_t m_uid;
    QString m_user;
    const Options &m_options;

    QByteArray m_buffer;
    QQueue<QByteArray> m_pending;
    bool m_busy = false;

    QDateTime m_authorizedUntil;
    int m_failures = 0;
    QDateTime m_nextAttempt;

    // The operation being run.
    QJsonValue m_id;
    QString m_op;
    QString m_args;                 // for the log
    QList<QStringList> m_commands;
    QPointer<QProcess> m_process;
};

class Server : public QObject
{
    Q_OBJECT

public:
    explicit Server(const Options &options, QObject *parent = nullptr);

    // Listens on the socket; false (and why, on stderr) when it cannot.
    bool start();

private:
    void accept();

    Options m_options;
    QLocalServer m_server;
};

} // namespace Freesbee::Helper
