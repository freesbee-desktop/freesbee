#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QtQml/qqmlregistration.h>

namespace Freesbee {

// Probes in QML (singleton of Freesbee.UI):
//     onOpened: Probes.event("app-grid-opened")
// Free when no DTrace script listens: the name is only converted then.
class Probes : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE void event(const QString &name);
    // For windows the engine did not create itself (prepareEngine watches those).
    Q_INVOKABLE void watch(QQuickWindow *window);
protected:
    // event(QString) is the QML API; this keeps QObject's event(QEvent *)
    // visible beside it instead of hiding it (and stays protected).
    using QObject::event;
};

} // namespace Freesbee
