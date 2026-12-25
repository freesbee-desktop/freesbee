#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// Opens Help (freesbee-help) on a page: FreesbeeWindow's helpPage, behind F1
// and the Help menu. Apps rarely call it themselves.
class AppHelp : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // page: an app id ("calculator") or a help page ("topics/updates.md").
    Q_INVOKABLE bool open(const QString &page = {}) const;
};
