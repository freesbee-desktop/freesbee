#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// org.freesbee.Shell.Apps on the session bus (freesbee/dbus.h): a
// single-window app opened again asks the shell to bring its window
// forward, which a Wayland client cannot do by itself. QML acts on
// raiseRequested (Windows.focusApp).
class ShellApps : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.freesbee.Shell.Apps")

public:
    explicit ShellApps(QObject *parent = nullptr);

public slots:
    Q_SCRIPTABLE void Raise(const QString &appId);

signals:
    void raiseRequested(const QString &appId);
};
