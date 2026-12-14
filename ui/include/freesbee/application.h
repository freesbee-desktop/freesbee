#pragma once

#include <QtCore/qglobal.h>

#if defined(FREESBEE_UI_SHARED)
#  if defined(FREESBEE_UI_BUILDING)
#    define FREESBEE_UI_EXPORT Q_DECL_EXPORT
#  else
#    define FREESBEE_UI_EXPORT Q_DECL_IMPORT
#  endif
#else
#  define FREESBEE_UI_EXPORT
#endif

class QQmlEngine;

namespace Freesbee {

// Prepares a QML engine for a freesbee app: registers the fonts bundled with
// Mahina (Inter, JetBrains Mono) and adds the import path of the static QML
// modules. Call it once per engine, before loading any QML.
FREESBEE_UI_EXPORT void prepareEngine(QQmlEngine &engine);

} // namespace Freesbee
