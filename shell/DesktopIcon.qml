import QtQuick
import Freesbee.UI

// A shortcut on the desktop: app icon with its name underneath.
Column {
    id: root

    property string name: ""
    property string icon: ""
    property color tint: "#3D4B5C"
    property bool onLight: false      // dark label for light backgrounds

    signal activated()

    width: 92
    spacing: 7

    Accessible.role: Accessible.Button
    Accessible.name: root.name

    AppIcon {
        anchors.horizontalCenter: parent.horizontalCenter
        size: 54
        icon: root.icon
        tint: root.tint
    }

    Text {
        width: parent.width
        text: root.name
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        font.family: Theme.fontFamily
        font.pixelSize: 12
        font.weight: Font.Medium
        color: root.onLight ? FreesbeeTheme.navy : "#FFFFFF"
        // A soft shadow keeps the white label readable on light photos.
        style: root.onLight ? Text.Normal : Text.Raised
        styleColor: "#99000000"
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onDoubleTapped: root.activated()
    }
}
