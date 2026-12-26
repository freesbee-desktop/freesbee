#pragma once

#include <freesbee/export.h>

#include <QStringList>

class QQmlEngine;

namespace Freesbee {

// Prepares a QML engine for a freesbee app: registers the fonts bundled with
// Mahina (Inter, JetBrains Mono) and adds the import path of the static QML
// modules. Call it once per engine, before loading any QML.
//
// With a QQmlApplicationEngine it also watches every window the engine creates
// for the DTrace probes (freesbee/probes.h).
FREESBEE_UI_EXPORT void prepareEngine(QQmlEngine &engine);

// For an app that opens a single window (Help, Packages, Settings): when it
// is already running for this user, hands `arguments` (the page to show) to
// that copy, which comes forward, and returns true: exit then. Otherwise
// returns false and listens; later launches arrive in QML as
// AppInstance.opened(request), the arguments. Call it after setting the application's
// desktop file name, before loading QML. FREESBEE_NEW_INSTANCE=1 (and
// FREESBEE_SCREENSHOT) always start a copy of their own.
FREESBEE_UI_EXPORT bool openedElsewhere(const QStringList &arguments);

// The languages Freesbee is translated into, as locale names ("pt_BR"):
// those with a freesbee_<name>.qm where the apps look for translations.
// English, the source language, is not among them.
FREESBEE_UI_EXPORT QStringList translations();

} // namespace Freesbee
