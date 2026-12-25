#pragma once

#include <QtQml/qqmlregistration.h>

#include <systemhelper.h>

// SystemHelper (common/helperclient) as the QML singleton `SystemHelper`.
struct SystemHelperForeign
{
    Q_GADGET
    QML_FOREIGN(SystemHelper)
    QML_NAMED_ELEMENT(SystemHelper)
    QML_SINGLETON
};
