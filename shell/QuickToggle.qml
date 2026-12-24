import QtQuick
import Freesbee.UI

// A quick settings tile: icon, name and state, filled when on.
// Mahina's Toggle is a switch with a label; a tile reads faster in a grid of four.
Rectangle {
    id: root

    property string icon: ""
    property string name: ""
    property string onText: qsTr("On")
    property string offText: qsTr("Off")
    property bool checked: false
    // False shows the state without letting it be changed here.
    property bool interactive: true

    signal toggled()

    implicitHeight: 60
    radius: 12
    color: checked ? Theme.primary
         : hover.hovered && interactive ? Theme.hover
         : Theme.surfaceVariant

    Accessible.role: Accessible.Button
    Accessible.checkable: true
    Accessible.checked: checked
    Accessible.name: name

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Icon {
            name: root.icon
            size: 20
            color: root.checked ? Theme.textOnPrimary : Theme.textPrimary
            anchors.verticalCenter: parent.verticalCenter
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 1

            Text {
                text: root.name
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: root.checked ? Theme.textOnPrimary : Theme.textPrimary
            }

            Text {
                text: root.checked ? root.onText : root.offText
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                color: root.checked ? Theme.textOnPrimary : Theme.textSecondary
                opacity: root.checked ? 0.75 : 1
            }
        }
    }

    HoverHandler { id: hover }
    TapHandler {
        enabled: root.interactive
        onTapped: {
            root.checked = !root.checked
            root.toggled()
        }
    }
}
