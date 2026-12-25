#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Checks the user's password with PAM, off the GUI thread.
//
// The PAM service is "freesbee-lock" (FREESBEE_LOCK_PAM_SERVICE overrides it,
// for testing). On FreeBSD it includes unix-selfauth, so a user can check
// their own password without the locker being setuid (see
// lock/pam/freesbee-lock).
class Authenticator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Given by freesbee-lock")

    Q_PROPERTY(QString userName READ userName CONSTANT)
    Q_PROPERTY(QString fullName READ fullName CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Authenticator(QObject *parent = nullptr);

    QString userName() const { return m_user; }
    QString fullName() const { return m_fullName; }
    bool busy() const { return m_busy; }

    // Starts a check; succeeded() or failed(message) follows. Ignored while
    // one is running.
    Q_INVOKABLE void check(const QString &password);

    // For --preview: any non-empty password passes, nothing calls PAM.
    void setFake(bool fake) { m_fake = fake; }

signals:
    void succeeded();
    void failed(const QString &message);
    void busyChanged();

private:
    void finish(bool ok, const QString &message);

    QString m_user;
    QString m_fullName;
    QString m_service;
    bool m_busy = false;
    bool m_fake = false;
};
