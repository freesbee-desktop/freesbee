import QtQuick
import Freesbee.UI

// The bars' shadows on the wallpaper: a faint fade just below the top bar and
// just above the bottom one, the lowest raised level (menus, popovers and
// windows cast more). Drawn by the desktop, behind every window, so the bars
// stay exactly their own size: a shadow of their own would need room beyond
// them, and that room would have to let clicks through to the windows below.
// A window against a bar casts nothing on it, which reads as touching it.
Item {
    id: root

    // Heights of the bars.
    property int topInset: 0
    property int bottomInset: 0

    readonly property int depth: 10
    readonly property color shade: Theme.dark ? Qt.rgba(0, 0, 0, 0.32)
                                              : Qt.rgba(8 / 255, 18 / 255, 30 / 255, 0.09)

    enabled: false

    Rectangle {
        visible: root.topInset > 0
        y: root.topInset
        width: parent.width
        height: root.depth
        gradient: Gradient {
            GradientStop { position: 0; color: root.shade }
            GradientStop { position: 1; color: "transparent" }
        }
    }

    Rectangle {
        visible: root.bottomInset > 0
        y: parent.height - root.bottomInset - root.depth
        width: parent.width
        height: root.depth
        gradient: Gradient {
            GradientStop { position: 0; color: "transparent" }
            GradientStop { position: 1; color: root.shade }
        }
    }
}
