#pragma once

#include <QtQml/qqmlregistration.h>

#include <displays.h>

// Freesbee::Displays (common/displays) as the QML singleton `Displays`.
struct DisplaysForeign
{
    Q_GADGET
    QML_FOREIGN(Freesbee::Displays)
    QML_NAMED_ELEMENT(Displays)
    QML_SINGLETON
};
