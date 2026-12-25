#include "authenticator.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QPointer>
#include <QThread>

#include <cstdlib>
#include <cstring>
#include <pwd.h>
#include <unistd.h>

#include <security/pam_appl.h>

namespace {

struct Conversation {
    const char *password;
};

// Answers PAM's prompts: the password for hidden ones, nothing for the rest.
int converse(int count, const struct pam_message **messages, struct pam_response **responses, void *data)
{
    if (count <= 0 || count > PAM_MAX_NUM_MSG)
        return PAM_CONV_ERR;
    auto *replies = static_cast<pam_response *>(calloc(size_t(count), sizeof(pam_response)));
    if (!replies)
        return PAM_BUF_ERR;
    const auto *conv = static_cast<const Conversation *>(data);
    for (int i = 0; i < count; ++i) {
        switch (messages[i]->msg_style) {
        case PAM_PROMPT_ECHO_OFF:
        case PAM_PROMPT_ECHO_ON:
            replies[i].resp = strdup(conv->password);
            if (!replies[i].resp) {
                for (int j = 0; j < i; ++j)
                    free(replies[j].resp);
                free(replies);
                return PAM_BUF_ERR;
            }
            break;
        default:   // PAM_ERROR_MSG, PAM_TEXT_INFO
            break;
        }
    }
    *responses = replies;
    return PAM_SUCCESS;
}

// The PAM check itself; true when the password is right and the account
// may log in.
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
    // No pam_setcred(PAM_REFRESH_CRED), which other lockers call for Kerberos
    // tickets: through unix-selfauth it reaches pam_exec, which has no
    // password at that point and logs "authentication token not available"
    // on every unlock, and that stack has no credentials to refresh anyway.
    if (handle)
        pam_end(handle, result);
    // Do not leave the password in this copy.
    std::memset(password.data(), 0, size_t(password.size()));
    return result == PAM_SUCCESS;
}

} // namespace

Authenticator::Authenticator(QObject *parent)
    : QObject(parent)
{
    if (const struct passwd *pw = getpwuid(getuid())) {
        m_user = QString::fromLocal8Bit(pw->pw_name);
        // GECOS: the full name, then other fields after commas.
        m_fullName = QString::fromLocal8Bit(pw->pw_gecos).section(u',', 0, 0).trimmed();
    }
    if (m_fullName.isEmpty())
        m_fullName = m_user;
    m_service = qEnvironmentVariable("FREESBEE_LOCK_PAM_SERVICE", QStringLiteral("freesbee-lock"));
}

void Authenticator::check(const QString &password)
{
    // An empty password never unlocks, even for an account without one.
    if (m_busy || (password.isEmpty() && !m_fake))
        return;
    m_busy = true;
    emit busyChanged();

    if (m_fake) {
        const bool ok = !password.isEmpty();
        QMetaObject::invokeMethod(this, [this, ok] {
            finish(ok, ok ? QString() : tr("Incorrect password"));
        }, Qt::QueuedConnection);
        return;
    }

    const QByteArray service = m_service.toLocal8Bit();
    const QByteArray user = m_user.toLocal8Bit();
    QByteArray secret = password.toUtf8();
    QPointer<Authenticator> self(this);
    QThread *thread = QThread::create([self, service, user, secret]() mutable {
        const bool ok = pamCheck(service, user, std::move(secret));
        if (!ok)
            QThread::sleep(1);   // slows down guessing; PAM may add its own delay
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, ok] {
            if (self)
                self->finish(ok, ok ? QString() : Authenticator::tr("Incorrect password"));
        }, Qt::QueuedConnection);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void Authenticator::finish(bool ok, const QString &message)
{
    m_busy = false;
    emit busyChanged();
    if (ok)
        emit succeeded();
    else
        emit failed(message);
}
