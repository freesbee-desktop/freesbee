#pragma once

#include <QJSValue>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Sends the app's menus to freesbee-shell, which shows them in the top bar
// (see freesbee/dbus.h), and runs an item's action when it is clicked there.
// FreesbeeWindow calls publish() with its `menus`; apps only set that property.
//
// Without a session bus or a running shell it does nothing, and the app
// works as before.
class MenuExport : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit MenuExport(QObject *parent = nullptr);

    // menus in Mahina MenuBar's format: [{label, items: [{label, shortcut,
    // action} or {separator: true}]}].
    Q_INVOKABLE void publish(const QJSValue &menus);

private slots:
    void activated(const QString &appId, int menu, int item);

private:
    void send();
    QString appId() const;

    QJSValue m_menus;
    QByteArray m_json;
};
