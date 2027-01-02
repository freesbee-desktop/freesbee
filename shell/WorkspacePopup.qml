import QtQuick
import QtQuick.Window
import Freesbee.UI

// The popup shown in the middle of the screen when the workspace changes, by
// the bottom bar, Super+1..4 or a window moved with Super+Ctrl+1..4: a tile
// per workspace, the current one filled, and its name. It fades out after a
// moment. labwc's own popup is off (rc.xml <desktops><popupTime>).
//
// main.cpp puts it on the overlay layer, centered, without the keyboard.
Window {
    id: win

    // Kept on screen (the smoke test's screenshot).
    property bool held: false
    // The workspace last seen; -1 until labwc has told us, so the first one
    // (at login) shows nothing.
    property int last: -1

    function flash(index) {
        panel.current = index
        hideTimer.restart()
        fadeOut.stop()
        if (!win.visible) {
            panel.opacity = 0
            win.visible = true
        }
        fadeIn.restart()
    }

    width: panel.width + 2 * shadowSpace
    height: panel.height + 2 * shadowSpace
    visible: false
    color: "transparent"
    title: qsTr("Freesbee workspaces")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    readonly property int shadowSpace: 36
    readonly property int count: Workspaces.available ? Workspaces.names.length : 4

    Connections {
        target: Workspaces
        function onChanged() {
            const current = Workspaces.current
            if (current < 0)
                return
            if (win.last >= 0 && current !== win.last)
                win.flash(current)
            win.last = current
        }
    }

    Component.onCompleted: FreesbeeTheme.apply()

    Timer {
        id: hideTimer
        interval: 900
        onTriggered: if (!win.held) fadeOut.restart()
    }
    NumberAnimation {
        id: fadeIn
        target: panel
        property: "opacity"
        to: 1
        duration: FreesbeeTheme.reduceMotion ? 0 : 120
        easing.type: Easing.OutCubic
    }
    SequentialAnimation {
        id: fadeOut
        NumberAnimation {
            target: panel
            property: "opacity"
            to: 0
            duration: FreesbeeTheme.reduceMotion ? 0 : 220
            easing.type: Easing.InCubic
        }
        ScriptAction { script: win.visible = false }
    }

    ElevationShadow {
        target: panel
        level: 2
        radius: panel.radius
        opacityScale: panel.opacity
    }

    Rectangle {
        id: panel

        property int current: 0

        x: win.shadowSpace
        y: win.shadowSpace
        width: Math.max(tiles.width, label.implicitWidth) + 2 * 28
        height: tiles.height + label.implicitHeight + 16 + 2 * 24
        radius: 20
        color: FreesbeeTheme.raised
        border.color: FreesbeeTheme.edge
        border.width: 1
        opacity: 0
        scale: 0.96 + 0.04 * opacity

        LitEdge {
            cornerRadius: panel.radius
        }


        Accessible.role: Accessible.StatusBar
        Accessible.name: label.text

        Row {
            id: tiles
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 24
            spacing: 8

            Repeater {
                model: win.count

                delegate: Rectangle {
                    id: tile

                    required property int index
                    readonly property bool active: index === panel.current

                    width: 64
                    height: 44
                    radius: 10
                    color: active ? Theme.textPrimary : Theme.hover
                    border.color: active ? "transparent" : Theme.border
                    border.width: 1

                    Behavior on color { ColorAnimation { duration: 120 } }

                    Text {
                        anchors.centerIn: parent
                        text: tile.index + 1
                        font.family: Theme.fontFamily
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        color: tile.active ? Theme.surface : Theme.textSecondary
                    }
                }
            }
        }

        Text {
            id: label
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: tiles.bottom
            anchors.topMargin: 16
            text: qsTr("Workspace %1").arg(panel.current + 1)
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textBase
            font.weight: Font.DemiBold
            color: Theme.textPrimary
        }
    }
}
