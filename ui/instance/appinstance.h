#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QLocalServer;
class QQmlEngine;

// One window per app and user (Freesbee::openedElsewhere, freesbee/application.h).
// The running app listens on a socket in the user's runtime folder; a later
// launch sends its arguments there and exits. The running app then brings its
// window forward and, in QML, gets AppInstance.opened(request), the arguments,
// to show what
// was asked for (a page, a package).
class AppInstance : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static AppInstance *instance();
    static AppInstance *create(QQmlEngine *, QJSEngine *engine);

    // True when a running copy took `arguments`; else listens and returns false.
    bool handOver(const QStringList &arguments);

signals:
    void opened(const QStringList &request);

private:
    explicit AppInstance(QObject *parent = nullptr);
    void accept();
    void received(const QStringList &arguments);
    void raise();

    QLocalServer *m_server = nullptr;
};
