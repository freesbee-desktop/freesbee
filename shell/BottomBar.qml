import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Bottom bar window. main.cpp pins it to the bottom edge (layer-shell) before showing it.
Window {
    id: bar

    visible: false
    height: 56
    color: Theme.panel
    title: qsTr("Freesbee bottom bar")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    BottomPanel {
        anchors.fill: parent
        appGridOpen: ShellState.appGridOpen
        onAppsClicked: ShellState.appGridOpen = !ShellState.appGridOpen
        onLaunch: app => Apps.launch(app)
    }
}
