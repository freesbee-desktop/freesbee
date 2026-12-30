import QtQuick
import Freesbee.UI

// Stand-in for the window frame labwc draws: title on the left, minimize,
// maximize and close on the right.
// It is also the reference for the freesbee labwc theme, and matches it:
// 26 px buttons 2 px apart with Phosphor Regular at FreesbeeTheme.iconMd
// (20 px), in the colours tools/labwc-theme-icons.py gives the focused
// window's buttons.
Item {
    id: root

    component TitleButton: Rectangle {
        id: button

        property string glyph: ""
        property real glyphOffset: 0
        readonly property bool hovered: hover.hovered

        width: 26
        height: 26
        radius: 6
        color: button.hovered ? (Theme.dark ? "#2A3A50" : "#D5DAE1") : "transparent"
        Accessible.role: Accessible.Button

        Icon {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: button.glyphOffset
            name: button.glyph
            size: FreesbeeTheme.iconMd
            color: button.hovered ? (Theme.dark ? "#EEF1F4" : "#2E3846")
                                  : (Theme.dark ? "#C3CBD5" : "#2E3846")
        }

        HoverHandler { id: hover }
    }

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

                TitleButton {
                    glyph: Icons.minus
                    // As in labwc's theme: down at the bottom, where the
                    // window goes.
                    glyphOffset: 7  // 352 font units at 20 px
                    Accessible.name: qsTr("Minimize")
                }

                TitleButton {
                    glyph: root.maximized ? Icons.arrowsInSimple : Icons.arrowsOutSimple
                    Accessible.name: root.maximized ? qsTr("Restore") : qsTr("Maximize")
                }

                TitleButton {
                    glyph: Icons.x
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
