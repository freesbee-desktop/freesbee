import QtQuick
import Freesbee.UI

// Contents of the bottom bar: Apps button, open apps and workspaces.
// Only open apps are shown, so there is no open-app marker: apps are launched
// from the app grid or the desktop. Show Desktop minimizes every window; a
// second click brings back the ones it minimized.
// BottomBar puts it in a layer-shell window; the desktop preview uses it directly.
Rectangle {
    id: root

    property bool appGridOpen: false
    // App ids of the open apps (in freesbee-shell, from the compositor's
    // window list).
    property var running: []
    property int workspaceCount: 4
    property int workspace: 0
    property bool desktopShown: false

    signal launch(var app)
    // The owner acts on these and updates the properties above.
    signal appsClicked()
    signal showDesktopClicked()
    signal workspaceClicked(int index)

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
                .map(id => Apps.forWindow(id))

            delegate: Item {
                id: pin

                required property var modelData

                width: 40
                height: 40
                opacity: hover.hovered ? 0.85 : 1

                Accessible.role: Accessible.Button
                Accessible.name: pin.modelData.name

                AppIcon {
                    size: 40
                    icon: pin.modelData.icon
                    source: pin.modelData.iconSource ?? ""
                    plate: pin.modelData.plate ?? true
                    square: pin.modelData.square ?? false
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
            onClicked: root.showDesktopClicked()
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
            count: root.workspaceCount
            current: root.workspace
            onActivated: index => root.workspaceClicked(index)
        }
    }
}
