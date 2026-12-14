#pragma once

#include <freesbee/export.h>

class QQuickWindow;

// Freesbee's DTrace probes (provider `freesbee`, see ui/probes/freesbee.d).
// On FreeBSD they are static probes (USDT): a probe that no DTrace script has
// enabled is a few no-op instructions, so they stay in release builds and can
// be used on any user's machine. Elsewhere they compile to nothing.
//
// Apps rarely call these: Freesbee::prepareEngine() fires the startup probes
// and watches the engine's windows. QML fires events through the Probes
// singleton of Freesbee.UI: `Probes.event("app-grid-opened")`.
namespace Freesbee::Probe {

// A startup phase of this process, such as "engine" or "first-frame".
FREESBEE_UI_EXPORT void startup(const char *phase);

// A named event, such as "app-grid-opened".
FREESBEE_UI_EXPORT void event(const char *name);

// Fires `frame` for every frame `window` presents, with the time since the
// previous one, and `startup("first-frame")` once.
FREESBEE_UI_EXPORT void watchFrames(QQuickWindow *window);

} // namespace Freesbee::Probe
