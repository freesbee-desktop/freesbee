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
    // A chevron on the right that opens more (the Wi-Fi page in Settings).
    property bool hasDetail: false
    property string detailName: ""

    signal toggled()
    signal detailRequested()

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
        anchors.right: detail.visible ? detail.left : parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10
        clip: true

        Icon {
            name: root.icon
            size: FreesbeeTheme.iconMd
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
        enabled: root.interactive || root.hasDetail
        onTapped: eventPoint => {
            // The chevron opens more; the rest of the tile switches.
            if (detail.visible && detail.contains(detail.mapFromItem(root, eventPoint.position))) {
                root.detailRequested()
                return
            }
            if (!root.interactive)
                return
            root.checked = !root.checked
            root.toggled()
        }
    }

    Rectangle {
        id: detail

        visible: root.hasDetail
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        width: 26
        height: 26
        radius: 13
        color: detailHover.hovered ? (root.checked ? Qt.rgba(1, 1, 1, 0.2) : Theme.hover) : "transparent"

        Accessible.role: Accessible.Button
        Accessible.name: root.detailName

        Icon {
            anchors.centerIn: parent
            name: Icons.caretRight
            size: FreesbeeTheme.iconSm
            color: root.checked ? Theme.textOnPrimary : Theme.textSecondary
        }

        HoverHandler { id: detailHover }
    }
}
