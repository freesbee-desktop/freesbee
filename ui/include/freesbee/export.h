#pragma once

#include <QtCore/qglobal.h>

// FREESBEE_UI_EXPORT marks what FreesbeeUI exports when it is a shared library
// (FREESBEE_SHARED); everything else is hidden.
#if defined(FREESBEE_UI_SHARED)
#  if defined(FREESBEE_UI_BUILDING)
#    define FREESBEE_UI_EXPORT Q_DECL_EXPORT
#  else
#    define FREESBEE_UI_EXPORT Q_DECL_IMPORT
#  endif
#else
#  define FREESBEE_UI_EXPORT
#endif
