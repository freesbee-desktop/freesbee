import QtQuick
import Freesbee.UI

// Workspace buttons for the bottom bar: one small tile per workspace, the
// current one filled. Mahina's SegmentedControl draws a single pill, which
// reads as a setting rather than as places to go, so the shell has its own.
// The owner sets count and current (in freesbee-shell, from labwc's
// workspaces) and switches on activated.
Row {
    id: root

    property int count: 4
    property int current: 0

    signal activated(int index)

    spacing: 6

    Accessible.role: Accessible.PageTabList
    Accessible.name: qsTr("Workspaces")

    Repeater {
        model: root.count

        delegate: Rectangle {
            id: tile

            required property int index
            readonly property bool active: index === root.current

            width: 28
            height: 26
            radius: 6
            color: active ? Theme.textPrimary
                 : hover.hovered ? Theme.borderStrong
                 : Theme.hover

            Accessible.role: Accessible.PageTab
            Accessible.name: qsTr("Workspace %1").arg(index + 1)
            Accessible.selected: active

            Text {
                anchors.centerIn: parent
                text: tile.index + 1
                font.family: Theme.fontFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: tile.active ? Theme.panel : Theme.textPrimary
            }

            HoverHandler { id: hover }
            TapHandler {
                onTapped: root.activated(tile.index)
            }
        }
    }
}
