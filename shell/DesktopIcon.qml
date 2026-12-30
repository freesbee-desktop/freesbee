import QtQuick
import Freesbee.UI

// An item on the desktop: its icon with the name underneath. An app (kind
// "app") is an AppIcon; a folder, file or the trash a PlaceIcon.
Item {
    id: root

    property string name: ""
    property string kind: "app"       // "app", "folder", "file" or "trash"
    // Apps: as AppIcon.
    property string icon: ""
    property url source: ""
    property bool plate: true
    property bool square: false
    // The rest: as PlaceIcon.
    property string emblem: ""
    property string glyph: ""
    property string badge: ""
    property color badgeColor: "#4A5462"
    property bool full: false
    property bool faded: false        // a shortcut whose app is gone
    property bool warning: false      // badge: broken, or not trusted yet
    property bool onLight: false      // dark label for light backgrounds
    // Right-click menu entries (Mahina ContextMenu items, plus an action).
    property var menu: []

    signal activated()
    signal menuTriggered(string action)

    width: 92
    height: column.implicitHeight
    opacity: faded ? 0.55 : 1

    Accessible.role: Accessible.Button
    Accessible.name: root.name

    Column {
        id: column
        width: parent.width
        spacing: 7

        Item {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 62
            height: 62

            // Hover feedback, behind the icon.
            Rectangle {
                anchors.fill: parent
                radius: 14
                color: root.onLight ? "#1A0B141F" : "#26FFFFFF"
                visible: hover.hovered
            }

            AppIcon {
                visible: root.kind === "app"
                anchors.centerIn: parent
                size: 54
                icon: root.icon
                source: visible ? root.source : ""
                plate: root.plate
                square: root.square
            }

            PlaceIcon {
                visible: root.kind !== "app"
                anchors.centerIn: parent
                size: 54
                kind: root.kind === "file" ? PlaceIcon.Kind.File
                    : root.kind === "trash" ? PlaceIcon.Kind.Trash : PlaceIcon.Kind.Folder
                emblem: root.emblem
                glyph: root.glyph
                badge: root.badge
                badgeColor: root.badgeColor
                full: root.full
            }

            Rectangle {
                visible: root.warning
                anchors.right: parent.right
                anchors.top: parent.top
                width: 20
                height: 20
                radius: 10
                color: "#B86E08"
                border.color: "#FFFFFF"
                border.width: 1.5

                Icon {
                    anchors.centerIn: parent
                    name: Icons.warning
                    size: FreesbeeTheme.iconXs
                    color: "#FFFFFF"
                }
            }
        }

        Text {
            width: parent.width
            text: root.name
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.family: Theme.fontFamily
            font.pixelSize: 12
            font.weight: Font.Medium
            color: root.onLight ? FreesbeeTheme.navy : "#FFFFFF"
            // A soft shadow keeps the white label readable on light photos.
            style: root.onLight ? Text.Normal : Text.Raised
            styleColor: "#99000000"
        }
    }

    HoverHandler { id: hover }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onDoubleTapped: root.activated()
    }

    ContextMenu {
        anchor: root
        model: root.menu
        onTriggered: (index, item) => root.menuTriggered(item.action)
    }
}
