#pragma once

#include <freesbee/export.h>

#include <QString>

namespace Freesbee {

// Plays a sound of the theme by its freedesktop name, for an event the app
// shows too ("screen-capture", "trash-empty", "complete-download"): the
// shell plays it, following Settings and Do Not Disturb. Without the shell
// (or D-Bus), nothing plays. It does not wait for an answer.
FREESBEE_UI_EXPORT void playSound(const QString &name);

} // namespace Freesbee
