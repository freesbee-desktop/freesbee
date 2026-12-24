import QtQuick
import Freesbee.UI

// Contents of the bottom bar: Apps button, open apps and workspaces.
// Only open apps are shown: apps are launched from the app grid or the desktop.
// The dot marks the focused app. Show Desktop minimizes every window; a second
// click brings back the ones it minimized.
// BottomBar puts it in a layer-shell window; the desktop preview uses it directly.
Rectangle {
    id: root

    property bool appGridOpen: false
    // TODO: fill both from the foreign-toplevel protocol.
    property var running: []
    property string active: ""
    property int workspace: 0
    // TODO: minimize and restore through foreign-toplevel, remembering which
    // windows this minimized; also on Super+D.
    property bool desktopShown: false

    signal launch(var app)
    // The Apps button: the owner opens or closes the app grid (appGridOpen).
    signal appsClicked()

    implicitHeight: 56
    color: Theme.panel

    Rectangle {
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.border
    }

    Button {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: qsTr("Apps")
        iconName: Icons.dotsNine
        variant: root.appGridOpen ? Button.Variant.Filled : Button.Variant.Ghost
        onClicked: root.appsClicked()
    }

    Row {
        anchors.centerIn: parent
        spacing: 10

        Repeater {
            model: root.running
                .map(id => Apps.byId(id))
                .filter(app => app !== undefined)

            delegate: Column {
                id: pin

                required property var modelData

                spacing: 3
                opacity: hover.hovered ? 0.85 : 1

                Accessible.role: Accessible.Button
                Accessible.name: pin.modelData.name

                AppIcon {
                    size: 40
                    icon: pin.modelData.icon
                    tint: pin.modelData.tint
                    source: pin.modelData.iconSource ?? ""
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 5
                    height: 5
                    radius: 2.5
                    color: pin.modelData.id === root.active ? Theme.primary : "transparent"
                }

                HoverHandler { id: hover }
                TapHandler { onTapped: root.launch(pin.modelData) }
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12

        Button {
            anchors.verticalCenter: parent.verticalCenter
            iconOnly: true
            iconName: Icons.desktop
            variant: root.desktopShown ? Button.Variant.Filled : Button.Variant.Ghost
            Accessible.name: root.desktopShown ? qsTr("Restore Windows") : qsTr("Show Desktop")
            onClicked: root.desktopShown = !root.desktopShown
        }

        // Keeps Show Desktop from reading as one more workspace tile.
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 1
            height: 20
            color: Theme.border
        }

        WorkspaceSwitcher {
            anchors.verticalCenter: parent.verticalCenter
            current: root.workspace
            onActivated: index => root.workspace = index
        }
    }
}
