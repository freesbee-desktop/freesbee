#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class SystemHelper;

// Looks for updates once a day, through freesbee-helperd (updates.check):
// a few minutes after login, then whenever a day has passed since the last
// look that worked (failures try again within the hour). Nothing is
// installed here; Settings → Updates does that. The number found goes to
// settings.ini (updates/available, updates/lastCheck), so quick settings and
// Settings show the same.
//
// Also tells whether FreeBSD runs from a boot environment other than the one
// it boots by default (picked in the loader menu, or for one boot), for the
// top bar.
class UpdateChecker : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Updates)
    QML_SINGLETON

    // The boot environment running when it is not the default one, else "".
    Q_PROPERTY(QString otherBootEnvironment READ otherBootEnvironment NOTIFY otherBootEnvironmentChanged)

public:
    explicit UpdateChecker(QObject *parent = nullptr);

    QString otherBootEnvironment() const { return m_otherBootEnvironment; }

    // Starts the schedule (the shell does, at login; not in previews).
    void start();
    // Looks now, whatever the schedule says.
    Q_INVOKABLE void check();

    static constexpr int firstCheckMinutes = 5;

signals:
    void otherBootEnvironmentChanged();
    // A look found more updates than the last one knew of (for a notification).
    void found(int count);

private:
    void checkIfDue();
    SystemHelper *helper();

    SystemHelper *m_helper = nullptr;
    QTimer m_timer;
    bool m_checking = false;
    QString m_otherBootEnvironment;
};
