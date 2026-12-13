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
        // TODO: open the app grid in its own layer-shell window (AppGrid.qml).
        onLaunch: app => System.launch(app.command)
    }
}
