#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QLocalServer>
#include <QPointer>
#include <QQueue>
#include <QHash>
#include <QStringList>

#include <memory>

#include "operations.h"

class QLocalSocket;
class QProcess;

namespace Freesbee::Helper {

struct Options
{
    QString socketPath = QStringLiteral("/var/run/freesbee-helperd.sock");
    QString group = QStringLiteral("wheel");     // who may connect (and root)
    QString pamService = QStringLiteral("freesbee-helper");
    bool dryRun = false;                         // run nothing, log instead
    // Dry run only, for tests: the wpa_supplicant.conf to edit, the Wi-Fi
    // interface to report, and a folder whose usr/sbin/wpa_cli (and so on)
    // are run instead of the real programs.
    QString wpaConf;
    QString wifiInterface;
    QString fakeRoot;
};

// What the server keeps across connections: password tries per user, so
// reconnecting does not reset the wait between wrong passwords, and whether
// a change to the system (pkg, bectl) is under way, so two never overlap.
struct UserState
{
    int connections = 0;
    int failures = 0;
    QDateTime nextAttempt;
    bool checking = false;          // a password check is running
};

struct SharedState
{
    QHash<uid_t, std::shared_ptr<UserState>> users;
    bool changing = false;
};

// One client: who it is, whether it typed its password, and its requests,
// handled one at a time in order.
class Connection : public QObject
{
    Q_OBJECT

public:
    Connection(QLocalSocket *socket, uid_t uid, const QString &user, const Options &options,
               SharedState &shared, QObject *parent);
    ~Connection() override;

private:
    void readLines();
    void handle(const QByteArray &line);
    void next();
    void reply(const QJsonObject &message);
    void replyError(const QJsonValue &id, const QString &error);
    void authenticate(const QJsonValue &id, const QString &password);
    Context context() const;
    void run(const QJsonValue &id, const QString &op, const QJsonObject &args);
    void runCommand();
    void start(const Command &command, const QStringList &argv);
    void launch(const Command &command, const QStringList &argv);
    void finish(bool ok, const QString &error);

    QLocalSocket *m_socket;
    uid_t m_uid;
    QString m_user;
    const Options &m_options;
    SharedState &m_shared;
    std::shared_ptr<UserState> m_state;

    QByteArray m_buffer;
    QQueue<QByteArray> m_pending;
    bool m_busy = false;

    QDateTime m_authorizedUntil;

    // The operation being run.
    QJsonValue m_id;
    QString m_op;
    QString m_args;                 // for the log
    bool m_quiet = false;
    QList<Command> m_commands;
    QStringList m_outputs;
    std::function<QJsonObject(const QStringList &)> m_result;
    QPointer<QProcess> m_process;
    bool m_keepRunning = false;     // m_process goes on if the client leaves
    bool m_changing = false;        // this operation holds m_shared.changing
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
    SharedState m_shared;
    QLocalServer m_server;
};

} // namespace Freesbee::Helper
