import QtQuick
import Freesbee.UI

// A package's icon: the app's own once installed, else a glyph for its kind
// (featured apps) or a box. App icons are not shipped with Freesbee: they are
// their projects' trademarks.
Item {
    id: root

    property string iconSource: ""
    property string glyph: ""
    property real size: 40

    implicitWidth: size
    implicitHeight: size

    Image {
        id: image
        anchors.fill: parent
        visible: status === Image.Ready
        source: root.iconSource
        sourceSize: Qt.size(root.size * 2, root.size * 2)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }
    Rectangle {
        anchors.fill: parent
        visible: !image.visible
        radius: root.size * 0.25
        color: Theme.surfaceVariant
        border.color: Theme.border

        Icon {
            anchors.centerIn: parent
            name: root.glyph !== "" && Icons[root.glyph] !== undefined ? Icons[root.glyph] : Icons.packageIcon
            size: root.size * 0.5
            color: Theme.textSecondary
        }
    }
}
