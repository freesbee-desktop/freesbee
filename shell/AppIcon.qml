import QtQuick
import QtQuick.Window
import Freesbee.UI

// An app's icon: the image from its .desktop file (source) when it has one,
// otherwise a rounded tile in the app's tint with a Phosphor glyph.
Rectangle {
    id: root

    property string icon: ""
    property color tint: "#3D4B5C"
    property url source: ""
    property real size: 40

    readonly property bool hasImage: source.toString() !== "" && image.status !== Image.Error

    width: size
    height: size
    radius: Math.round(size * 0.25)
    color: hasImage ? "transparent" : tint

    Icon {
        anchors.centerIn: parent
        visible: !root.hasImage
        name: root.icon
        size: Math.round(root.size * 0.55)
        color: "#FFFFFF"
    }

    Image {
        id: image
        anchors.fill: parent
        visible: root.hasImage
        source: root.source
        sourceSize.width: Math.ceil(root.size * Screen.devicePixelRatio)
        sourceSize.height: Math.ceil(root.size * Screen.devicePixelRatio)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        smooth: true
        mipmap: true
    }
}
