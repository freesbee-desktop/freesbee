import QtQuick
import QtQuick.Window
import Freesbee.UI

// The top bar's menus and panels, in a full-screen window shown while one is
// open (ShellState.topExpanded). main.cpp puts it on the overlay layer over
// the whole screen, bar included: it draws the same bar at the top, so the
// bar seems to stay put, and what dropped down below it. A click anywhere
// else closes it.
Window {
    id: menus

    visible: ShellState.topExpanded
    color: "transparent"
    title: qsTr("Freesbee top bar menus")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    // Behind everything: a click outside what is open closes it.
    MouseArea {
        anchors.fill: parent
        onPressed: ShellState.closeTop()
    }

    Shortcut {
        sequence: "Escape"
        onActivated: ShellState.closeTop()
    }

    TopBarPanel {
        id: panel
        width: parent.width
    }

    QuickSettings {
        visible: ShellState.topPanel === "quickSettings"
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12

        wifi: System.wifiNetwork !== ""
        wifiNetwork: System.wifiNetwork
        brightness: System.brightness
        volume: System.volume
        battery: System.battery
        charging: System.charging
        userName: System.userName
        showBluetooth: false
        showDoNotDisturb: false
        showSession: false
        wifiToggleable: false

        onBrightnessMoved: value => System.setBrightness(Math.round(value))
        onVolumeMoved: value => System.setVolume(Math.round(value))
    }

    CalendarPanel {
        id: calendar
        visible: ShellState.topPanel === "calendar"
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12

        Connections {
            target: ShellState
            function onTopPanelChanged() { if (ShellState.topPanel === "calendar") calendar.reset() }
        }
    }
}
