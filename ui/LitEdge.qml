import QtQuick
import Freesbee.UI

// The lit top edge of a raised surface in dark mode: a line of light just
// inside the border, between the rounded corners, as if lit from above. With
// FreesbeeTheme.raised it lifts the layer where a shadow cannot be seen on
// navy. Place it as the surface's child; light mode does without.
Rectangle {
    id: root

    // The surface's corner radius: the line stops where the corners begin.
    property real cornerRadius: 12

    visible: Theme.dark
    x: cornerRadius
    y: 1
    width: parent ? Math.max(0, parent.width - 2 * cornerRadius) : 0
    height: 1
    color: Qt.rgba(1, 1, 1, 0.10)
    enabled: false
}
