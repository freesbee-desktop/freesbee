#pragma once

class QQmlEngine;

namespace Freesbee {

// Prepares a QML engine for a freesbee app: registers the fonts bundled with
// Mahina (Inter, JetBrains Mono) and adds the import path of the static QML
// modules. Call it once per engine, before loading any QML.
void prepareEngine(QQmlEngine &engine);

} // namespace Freesbee
