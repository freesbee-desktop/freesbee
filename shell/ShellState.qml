pragma Singleton
import QtQuick

// State shared by the shell's windows: the bottom bar's Apps button opens the
// app grid, which lives in its own window (AppGridWindow).
QtObject {
    property bool appGridOpen: false
}
