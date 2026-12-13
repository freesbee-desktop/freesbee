import QtQuick
import Freesbee.UI

// An app's icon: a rounded tile in the app's tint with a Phosphor glyph.
// TODO: use the icon from the app's .desktop file when it has one.
Rectangle {
    id: root

    property string icon: ""
    property color tint: "#3D4B5C"
    property real size: 40

    width: size
    height: size
    radius: Math.round(size * 0.25)
    color: tint

    Icon {
        anchors.centerIn: parent
        name: root.icon
        size: Math.round(root.size * 0.55)
        color: "#FFFFFF"
    }
}
