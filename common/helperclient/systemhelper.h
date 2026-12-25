#pragma once

#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QQueue>
#include <QVariantMap>

// The client side of freesbee-helperd, the privileged helper (helper/): asks it
// for system changes. A change the helper wants a password for is kept until
// authenticate() (the page shows the password sheet on authNeeded) or
// cancelAuth(). One connection, opened on the first request; the helper's
// authorization lasts for that connection (15 minutes).
//
//   SystemHelper.run("timezone.set", { zone: "Europe/Lisbon" })
//   → finished("timezone.set", ok, error, data)
// `data` is the reply's own fields (wifi.status: ssid, name, saved…).
class SystemHelper : public QObject
{
    Q_OBJECT

    // The helper is installed and running (its socket answers).
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    // A request is on its way.
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit SystemHelper(QObject *parent = nullptr);
    ~SystemHelper() override;

    bool available() const { return m_available; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void run(const QString &op, const QVariantMap &args = {});
    // The same, for reads a page repeats (wifi.status): not counted in busy.
    Q_INVOKABLE void query(const QString &op, const QVariantMap &args = {});
    Q_INVOKABLE void authenticate(const QString &password);
    Q_INVOKABLE void cancelAuth();
    // Checks whether the helper is there again.
    Q_INVOKABLE void probe();

signals:
    void availableChanged();
    void busyChanged();
    // The helper wants the user's password for the change waiting.
    void authNeeded();
    // The password was right: the change waiting goes ahead.
    void authorized();
    // The password was wrong (or the helper asks to wait): why, for the sheet.
    void authFailed(const QString &error);
    void finished(const QString &op, bool ok, const QString &error, const QVariantMap &data);
    // A line of output from a long operation still running (updates.install).
    void progress(const QString &op, const QString &line);

private:
    struct Request {
        int id;
        QString op;
        QJsonObject args;
        bool quiet = false;
    };

    bool ensureConnected();
    void send(const Request &request);
    void readReplies();
    void handle(const QJsonObject &reply);
    void setBusy(bool busy);
    void updateBusy();
    void setAvailable(bool available);
    void dropAll(const QString &error);

    QString m_path;
    QLocalSocket m_socket;
    QByteArray m_buffer;
    int m_nextId = 1;
    bool m_available = false;
    bool m_busy = false;

    QList<Request> m_sent;        // waiting for their reply
    QList<Request> m_waitingAuth; // sent back for a password
    int m_authId = 0;
};
