import QtQuick
import Freesbee.UI

// Stand-in for the window frame labwc draws: title on the left, minimize,
// maximize and close on the right.
// It is also the reference for the freesbee labwc theme.
Item {
    id: root

    property string title: ""
    // Maximized windows fill the space between the bars: square corners, no border.
    property bool maximized: false
    default property alias content: area.data

    readonly property int titleBarHeight: 40
    readonly property int cornerRadius: maximized ? 0 : 12

    ElevationShadow {
        visible: !root.maximized
        level: 3
        radius: root.cornerRadius
    }

    Rectangle {
        id: frame
        anchors.fill: parent
        radius: root.cornerRadius
        color: Theme.surface
        border.color: FreesbeeTheme.edge
        border.width: root.maximized ? 0 : 1
        clip: true

        Item {
            id: titleBar

            width: parent.width
            height: root.titleBarHeight

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                text: root.title
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Row {
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Button {
                    iconName: Icons.minus
                    iconOnly: true
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    Accessible.name: qsTr("Minimize")
                }

                Button {
                    iconName: root.maximized ? Icons.arrowsInSimple : Icons.arrowsOutSimple
                    iconOnly: true
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    Accessible.name: root.maximized ? qsTr("Restore") : qsTr("Maximize")
                }

                Button {
                    iconName: Icons.x
                    iconOnly: true
                    size: Button.Size.Sm
                    variant: Button.Variant.Ghost
                    Accessible.name: qsTr("Close")
                }
            }
        }

        Item {
            id: area

            anchors.top: titleBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
        }
    }
}
