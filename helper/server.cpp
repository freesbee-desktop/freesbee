#include "server.h"

#include "operations.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QLocalSocket>
#include <QNetworkInterface>
#include <QMetaObject>
#include <QProcess>
#include <QThread>
#include <QTimer>

#include <cerrno>
#include <memory>
#include <cstdlib>
#include <cstring>
#include <grp.h>
#include <pwd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <syslog.h>
#include <unistd.h>

#include <security/pam_appl.h>

namespace Freesbee::Helper {

namespace {

constexpr qsizetype maxLine = 64 * 1024;
constexpr int maxPending = 16;
constexpr int authorizedMinutes = 15;
constexpr int maxConnections = 8;   // per user

// Operations that change installed software or boot environments: one at a
// time for the whole system, as pkg and bectl expect.
bool exclusive(const QString &op)
{
    return op == QLatin1String("updates.install") || op == QLatin1String("packages.install")
           || op == QLatin1String("packages.remove") || op == QLatin1String("be.activate");
}

void log(int priority, const QString &message)
{
    syslog(priority, "%s", message.toLocal8Bit().constData());
}

// ------------------------------------------------------------------ PAM

struct Conversation {
    const char *password;
};

int converse(int count, const struct pam_message **messages, struct pam_response **responses, void *data)
{
    if (count <= 0 || count > PAM_MAX_NUM_MSG)
        return PAM_CONV_ERR;
    auto *replies = static_cast<pam_response *>(calloc(size_t(count), sizeof(pam_response)));
    if (!replies)
        return PAM_BUF_ERR;
    const auto *conv = static_cast<const Conversation *>(data);
    for (int i = 0; i < count; ++i) {
        if (messages[i]->msg_style == PAM_PROMPT_ECHO_OFF || messages[i]->msg_style == PAM_PROMPT_ECHO_ON) {
            replies[i].resp = strdup(conv->password);
            if (!replies[i].resp) {
                for (int j = 0; j < i; ++j)
                    free(replies[j].resp);
                free(replies);
                return PAM_BUF_ERR;
            }
        }
    }
    *responses = replies;
    return PAM_SUCCESS;
}

bool pamCheck(const QByteArray &service, const QByteArray &user, QByteArray password)
{
    Conversation conv{password.constData()};
    const struct pam_conv pamConv = {converse, &conv};
    pam_handle_t *handle = nullptr;
    int result = pam_start(service.constData(), user.constData(), &pamConv, &handle);
    if (result == PAM_SUCCESS)
        result = pam_authenticate(handle, PAM_DISALLOW_NULL_AUTHTOK);
    if (result == PAM_SUCCESS)
        result = pam_acct_mgmt(handle, 0);
    if (handle)
        pam_end(handle, result);
    std::memset(password.data(), 0, size_t(password.size()));
    return result == PAM_SUCCESS;
}

// ------------------------------------------------------------ Peers

// The uid of the process at the other end of a Unix socket, or -1.
bool peerUid(int fd, uid_t *uid)
{
#if defined(__FreeBSD__)
    gid_t gid;
    return getpeereid(fd, uid, &gid) == 0;
#elif defined(SO_PEERCRED)
    struct ucred cred = {};
    socklen_t size = sizeof(cred);
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &size) != 0)
        return false;
    *uid = cred.uid;
    return true;
#else
    Q_UNUSED(fd); Q_UNUSED(uid);
    return false;
#endif
}

bool inGroup(const struct passwd *pw, gid_t group)
{
    if (pw->pw_gid == group)
        return true;
    int count = 64;
    for (int attempt = 0; attempt < 4; ++attempt) {
        QList<gid_t> groups(count);
        int n = count;
#if defined(__APPLE__)
        const int ok = getgrouplist(pw->pw_name, int(pw->pw_gid), reinterpret_cast<int *>(groups.data()), &n);
#else
        const int ok = getgrouplist(pw->pw_name, pw->pw_gid, groups.data(), &n);
#endif
        if (ok >= 0) {
            for (int i = 0; i < n; ++i) {
                if (groups[i] == group)
                    return true;
            }
            return false;
        }
        count = n > count ? n : count * 2;
    }
    return false;
}

QString describe(const QJsonObject &args)
{
    QJsonObject shown = args;
    shown.remove(QStringLiteral("password"));
    return QString::fromUtf8(QJsonDocument(shown).toJson(QJsonDocument::Compact));
}

} // namespace

// ------------------------------------------------------------ Connection

Connection::Connection(QLocalSocket *socket, uid_t uid, const QString &user, const Options &options,
                       SharedState &shared, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
    , m_uid(uid)
    , m_user(user)
    , m_options(options)
    , m_shared(shared)
{
    std::shared_ptr<UserState> &state = m_shared.users[uid];
    if (!state)
        state = std::make_shared<UserState>();
    m_state = state;
    m_state->connections += 1;
    m_socket->setParent(this);
    connect(m_socket, &QLocalSocket::readyRead, this, &Connection::readLines);
    connect(m_socket, &QLocalSocket::disconnected, this, &QObject::deleteLater);
}

Connection::~Connection()
{
    m_state->connections -= 1;
    if (!m_process || !m_keepRunning) {
        if (m_process)
            m_process->kill();
        if (m_changing)
            m_shared.changing = false;
        return;
    }
    // The client went away halfway through an update: let pkg finish, alone,
    // still holding the system until it is done.
    QProcess *process = m_process;
    const QString user = m_user, op = m_op;
    const bool changing = m_changing;
    SharedState *shared = &m_shared;
    process->disconnect(this);
    process->setParent(QCoreApplication::instance());
    log(LOG_NOTICE, QStringLiteral("%1: %2 goes on without the client").arg(user, op));
    connect(process, &QProcess::finished, process,
            [process, user, op, changing, shared](int code, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && code == 0;
        log(ok ? LOG_NOTICE : LOG_WARNING,
            QStringLiteral("%1: %2 %3").arg(user, op, ok ? QStringLiteral("done") : QStringLiteral("failed (exit %1)").arg(code)));
        if (changing)
            shared->changing = false;
        process->deleteLater();
    });
}

void Connection::readLines()
{
    m_buffer += m_socket->readAll();
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newline);
        m_buffer.remove(0, newline + 1);
        if (m_pending.size() >= maxPending) {
            replyError(QJsonValue(), QStringLiteral("too many requests"));
            continue;
        }
        m_pending.enqueue(line);
    }
    if (m_buffer.size() > maxLine) {
        log(LOG_WARNING, QStringLiteral("%1: request too long, disconnected").arg(m_user));
        m_socket->abort();
        return;
    }
    next();
}

void Connection::next()
{
    while (!m_busy && !m_pending.isEmpty())
        handle(m_pending.dequeue());
}

void Connection::reply(const QJsonObject &message)
{
    if (m_socket->state() != QLocalSocket::ConnectedState)
        return;
    m_socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
    m_socket->flush();
}

void Connection::replyError(const QJsonValue &id, const QString &error)
{
    reply({{QStringLiteral("id"), id}, {QStringLiteral("ok"), false}, {QStringLiteral("error"), error}});
}

void Connection::handle(const QByteArray &line)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(line, &parseError);
    if (!document.isObject()) {
        replyError(QJsonValue(), QStringLiteral("not a JSON object"));
        return;
    }
    const QJsonObject request = document.object();
    const QJsonValue id = request.value(QStringLiteral("id"));
    const QString op = request.value(QStringLiteral("op")).toString();
    const QJsonObject args = request.value(QStringLiteral("args")).toObject();

    if (op == QLatin1String("status")) {
        const bool authorized = m_authorizedUntil.isValid() && QDateTime::currentDateTimeUtc() < m_authorizedUntil;
        reply({{QStringLiteral("id"), id}, {QStringLiteral("ok"), true},
               {QStringLiteral("user"), m_user}, {QStringLiteral("authorized"), authorized}});
        return;
    }
    if (op == QLatin1String("auth")) {
        authenticate(id, args.value(QStringLiteral("password")).toString());
        return;
    }
    if (op == QLatin1String("deauth")) {
        m_authorizedUntil = QDateTime();
        reply({{QStringLiteral("id"), id}, {QStringLiteral("ok"), true}});
        return;
    }
    if (!known(op)) {
        replyError(id, QStringLiteral("unknown operation"));
        return;
    }
    run(id, op, args);
}

void Connection::authenticate(const QJsonValue &id, const QString &password)
{
    // The wait after wrong passwords, and one check at a time, are per user:
    // another connection gets no more tries.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (m_state->nextAttempt.isValid() && now < m_state->nextAttempt) {
        replyError(id, QStringLiteral("wait %1 s before trying again").arg(now.secsTo(m_state->nextAttempt) + 1));
        return;
    }
    if (m_state->checking) {
        replyError(id, QStringLiteral("a password check is already running"));
        return;
    }
    if (password.isEmpty()) {
        replyError(id, QStringLiteral("no password"));
        return;
    }

    m_busy = true;
    m_state->checking = true;
    const std::shared_ptr<UserState> state = m_state;
    const QByteArray service = m_options.pamService.toLocal8Bit();
    const QByteArray user = m_user.toLocal8Bit();
    QByteArray secret = password.toUtf8();
    QPointer<Connection> self(this);
    const QString name = m_user;
    QThread *thread = QThread::create([self, state, name, service, user, secret, id]() mutable {
        const bool ok = pamCheck(service, user, std::move(secret));
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, state, name, ok, id] {
            // Counted even when the client left before the answer.
            state->checking = false;
            if (ok) {
                state->failures = 0;
                state->nextAttempt = QDateTime();
            } else {
                // 1, 2, 4… up to 30 seconds before the next try.
                state->failures += 1;
                const int wait = qMin(30, 1 << qMin(state->failures - 1, 5));
                state->nextAttempt = QDateTime::currentDateTimeUtc().addSecs(wait);
                log(LOG_WARNING, QStringLiteral("%1: wrong password (%2 in a row)").arg(name).arg(state->failures));
            }
            if (!self)
                return;
            self->m_busy = false;
            if (ok) {
                self->m_authorizedUntil = QDateTime::currentDateTimeUtc().addSecs(authorizedMinutes * 60);
                log(LOG_NOTICE, QStringLiteral("%1: authorized").arg(self->m_user));
                self->reply({{QStringLiteral("id"), id}, {QStringLiteral("ok"), true}});
            } else {
                self->replyError(id, QStringLiteral("incorrect password"));
            }
            self->next();
        }, Qt::QueuedConnection);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

Context Connection::context() const
{
    Context context;
    if (m_options.dryRun && !m_options.wpaConf.isEmpty())
        context.wpaConf = m_options.wpaConf;
    if (m_options.dryRun && !m_options.wifiInterface.isEmpty()) {
        context.wifiInterface = m_options.wifiInterface;
        context.wifiUp = true;
        return context;
    }
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    // The cable ports.
    for (const QNetworkInterface &interface : interfaces) {
        if (interface.type() == QNetworkInterface::Ethernet && wiredName(interface.name()))
            context.wiredInterfaces.append(interface.name());
    }
    // The first wlan(4) interface.
    for (const QNetworkInterface &interface : interfaces) {
        if (interface.name().startsWith(QLatin1String("wlan"))) {
            context.wifiInterface = interface.name();
            context.wifiUp = interface.flags().testFlag(QNetworkInterface::IsUp);
            for (const QNetworkAddressEntry &entry : interface.addressEntries()) {
                if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    context.wifiAddress = entry.ip().toString();
                    break;
                }
            }
            break;
        }
    }
    return context;
}

void Connection::run(const QJsonValue &id, const QString &op, const QJsonObject &args)
{
    Plan p = plan(op, args, context());
    // Quiet for the reads the Wi-Fi page repeats every few seconds.
    const bool quiet = !p.apply && p.needsAuth == false && op != QLatin1String("wifi.power");
    if (!p.error.isEmpty()) {
        log(LOG_WARNING, QStringLiteral("%1: %2 %3 refused: %4").arg(m_user, op, describe(args), p.error));
        replyError(id, p.error);
        return;
    }
    if (p.needsAuth && (!m_authorizedUntil.isValid() || QDateTime::currentDateTimeUtc() >= m_authorizedUntil)) {
        reply({{QStringLiteral("id"), id}, {QStringLiteral("ok"), false},
               {QStringLiteral("error"), QStringLiteral("not authorized")}, {QStringLiteral("auth"), true}});
        return;
    }
    if (exclusive(op)) {
        if (m_shared.changing) {
            replyError(id, QStringLiteral("another change to the system is under way; try again when it is done"));
            return;
        }
        m_shared.changing = true;
        m_changing = true;
    }
    if (p.apply) {
        const QString error = p.apply();
        if (!error.isEmpty()) {
            log(LOG_WARNING, QStringLiteral("%1: %2 %3 failed: %4").arg(m_user, op, describe(args), error));
            if (m_changing) {
                m_changing = false;
                m_shared.changing = false;
            }
            replyError(id, error);
            return;
        }
    }
    m_id = id;
    m_op = op;
    m_args = describe(args);
    m_quiet = quiet;
    m_commands = p.commands;
    m_outputs.clear();
    m_result = p.result;
    m_busy = true;
    runCommand();
}

void Connection::finish(bool ok, const QString &error)
{
    if (!m_quiet || !ok) {
        log(ok ? LOG_NOTICE : LOG_WARNING,
            QStringLiteral("%1: %2 %3 %4").arg(m_user, m_op, m_args, ok ? QStringLiteral("done") : QStringLiteral("failed: ") + error));
    }
    if (ok) {
        QJsonObject message = m_result ? m_result(m_outputs) : QJsonObject();
        message.insert(QStringLiteral("id"), m_id);
        message.insert(QStringLiteral("ok"), true);
        reply(message);
    } else {
        replyError(m_id, error);
    }
    m_busy = false;
    if (m_changing) {
        m_changing = false;
        m_shared.changing = false;
    }
    m_commands.clear();
    m_outputs.clear();
    m_result = nullptr;
    next();
}

void Connection::runCommand()
{
    if (m_commands.isEmpty()) {
        finish(true, {});
        return;
    }
    const Command command = m_commands.takeFirst();
    start(command, command.argv);
}

void Connection::start(const Command &command, const QStringList &argv)
{
    if (m_options.dryRun) {
        if (!m_options.fakeRoot.isEmpty()) {
            // Tests: the program of that name under the fake root.
            Command fake = command;
            QStringList fakeArgv = argv;
            fakeArgv[0] = m_options.fakeRoot + argv[0];
            if (!fake.fallback.isEmpty())
                fake.fallback[0] = m_options.fakeRoot + fake.fallback[0];
            launch(fake, fakeArgv);
            return;
        }
        log(LOG_INFO, QStringLiteral("%1: would run %2").arg(m_user, argv.join(u' ')));
        m_outputs.append(QString());
        if (command.then)
            m_commands = command.then(true, QString()) + m_commands;
        QMetaObject::invokeMethod(this, &Connection::runCommand, Qt::QueuedConnection);
        return;
    }
    launch(command, argv);
}

void Connection::launch(const Command &command, const QStringList &argv)
{
    auto *process = new QProcess(this);
    m_process = process;
    m_keepRunning = command.keepRunning;
    QProcessEnvironment environment;
    environment.insert(QStringLiteral("PATH"), QStringLiteral("/sbin:/bin:/usr/sbin:/usr/bin:/usr/local/sbin:/usr/local/bin"));
    environment.insert(QStringLiteral("LANG"), QStringLiteral("C"));
    process->setProcessEnvironment(environment);
    process->setWorkingDirectory(QStringLiteral("/"));
    process->setStandardInputFile(QProcess::nullDevice());

    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    connect(timeout, &QTimer::timeout, process, &QProcess::kill);
    timeout->start(command.timeoutMinutes * 60 * 1000);

    // Its standard output, kept whole and, for a streaming command, sent to
    // the client a line at a time.
    auto output = std::make_shared<QByteArray>();
    auto sent = std::make_shared<qsizetype>(0);
    auto take = [this, process, output, sent, streams = command.streams](bool all) {
        *output += process->readAllStandardOutput();
        if (!streams)
            return;
        qsizetype newline;
        while ((newline = output->indexOf('\n', *sent)) >= 0 || (all && *sent < output->size())) {
            const qsizetype end = newline >= 0 ? newline : output->size();
            const QString line = QString::fromLocal8Bit(output->mid(*sent, end - *sent)).trimmed();
            *sent = end + 1;
            if (!line.isEmpty())
                reply({{QStringLiteral("id"), m_id}, {QStringLiteral("progress"), line.left(500)}});
        }
    };
    connect(process, &QProcess::readyReadStandardOutput, this, [take] { take(false); });

    // Failed: the fallback when there is one, else go on (mayFail) or stop.
    auto failed = [this, command, argv](const QString &why, const QString &output) {
        if (!command.fallback.isEmpty() && argv != command.fallback) {
            launch(command, command.fallback);
            return;
        }
        if (command.mayFail) {
            m_outputs.append(QString());
            if (command.then)
                m_commands = command.then(false, output) + m_commands;
            runCommand();
            return;
        }
        finish(false, why);
    };

    connect(process, &QProcess::finished, this,
            [this, process, command, argv, failed, take, output](int code, QProcess::ExitStatus status) {
        take(true);
        const QString text = QString::fromLocal8Bit(*output);
        const QString errors = QString::fromLocal8Bit(process->readAllStandardError()).trimmed();
        process->deleteLater();
        m_keepRunning = false;
        // wpa_cli answers "FAIL…" with a zero status.
        const bool refused = argv.first().endsWith(QLatin1String("/wpa_cli")) && text.startsWith(QLatin1String("FAIL"));
        const bool success = status == QProcess::NormalExit && (code == 0 || command.okCodes.contains(code));
        if (!success || refused) {
            QString why = (errors.isEmpty() ? text.trimmed() : errors).section(u'\n', -3).left(500);
            if (why.isEmpty())
                why = QStringLiteral("%1 failed").arg(argv.first());
            failed(why, text);
            return;
        }
        m_outputs.append(text);
        if (command.then)
            m_commands = command.then(true, text) + m_commands;
        runCommand();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process, argv, failed](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            process->deleteLater();
            m_keepRunning = false;
            failed(QStringLiteral("%1 could not be started").arg(argv.first()), QString());
        }
    });
    process->start(argv.first(), argv.mid(1));
}

// ------------------------------------------------------------ Server

Server::Server(const Options &options, QObject *parent)
    : QObject(parent)
    , m_options(options)
{
    connect(&m_server, &QLocalServer::newConnection, this, &Server::accept);
}

bool Server::start()
{
    // Another helper already answering there: do not take its socket.
    {
        QLocalSocket probe;
        probe.connectToServer(m_options.socketPath);
        if (probe.waitForConnected(500)) {
            std::fprintf(stderr, "freesbee-helperd: already running on %s\n", qPrintable(m_options.socketPath));
            return false;
        }
    }
    QLocalServer::removeServer(m_options.socketPath);
    // The process umask (077, set in main) keeps the socket private until
    // its owner and mode are set below.
    if (!m_server.listen(m_options.socketPath)) {
        std::fprintf(stderr, "freesbee-helperd: cannot listen on %s: %s\n",
                     qPrintable(m_options.socketPath), qPrintable(m_server.errorString()));
        return false;
    }
    const QByteArray path = QFile::encodeName(m_options.socketPath);
    if (!m_options.dryRun) {
        const struct group *gr = getgrnam(m_options.group.toLocal8Bit().constData());
        if (!gr || chown(path.constData(), 0, gr->gr_gid) != 0 || chmod(path.constData(), 0660) != 0) {
            std::fprintf(stderr, "freesbee-helperd: cannot give %s to group %s\n",
                         path.constData(), qPrintable(m_options.group));
            return false;
        }
    }
    log(LOG_INFO, QStringLiteral("listening on %1%2").arg(m_options.socketPath,
                                                           m_options.dryRun ? QStringLiteral(" (dry run)") : QString()));
    return true;
}

void Server::accept()
{
    while (QLocalSocket *socket = m_server.nextPendingConnection()) {
        uid_t uid = 0;
        if (!peerUid(int(socket->socketDescriptor()), &uid)) {
            log(LOG_WARNING, QStringLiteral("connection with no peer credentials refused"));
            socket->abort();
            socket->deleteLater();
            continue;
        }
        const struct passwd *pw = getpwuid(uid);
        if (!pw) {
            log(LOG_WARNING, QStringLiteral("uid %1 has no account: refused").arg(uid));
            socket->abort();
            socket->deleteLater();
            continue;
        }
        const QString user = QString::fromLocal8Bit(pw->pw_name);
        if (uid != 0 && !m_options.dryRun) {
            const struct group *gr = getgrnam(m_options.group.toLocal8Bit().constData());
            if (!gr || !inGroup(pw, gr->gr_gid)) {
                log(LOG_WARNING, QStringLiteral("%1: not in group %2, refused").arg(user, m_options.group));
                socket->abort();
                socket->deleteLater();
                continue;
            }
        }
        if (const auto it = m_shared.users.constFind(uid);
            it != m_shared.users.constEnd() && (*it)->connections >= maxConnections) {
            log(LOG_WARNING, QStringLiteral("%1: too many connections, refused").arg(user));
            socket->abort();
            socket->deleteLater();
            continue;
        }
        new Connection(socket, uid, user, m_options, m_shared, this);
    }
}

} // namespace Freesbee::Helper
