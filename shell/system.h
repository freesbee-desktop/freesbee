#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Bridge between the QML shell and FreeBSD: system status and launching apps.
class System : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Battery charge in percent, or -1 when there is no battery (or outside FreeBSD).
    Q_PROPERTY(int battery READ battery NOTIFY batteryChanged)

public:
    explicit System(QObject *parent = nullptr);

    int battery() const { return m_battery; }

    // Starts a program from a command line ("foot", "firefox --new-window").
    Q_INVOKABLE bool launch(const QString &command);
    // Starts a program from its argument list (program first), as read from a
    // .desktop file: no splitting, so arguments with spaces stay whole.
    Q_INVOKABLE bool run(const QStringList &argv);

signals:
    void batteryChanged();

private:
    void refresh();

    int m_battery = -1;
    QTimer m_timer;
};
