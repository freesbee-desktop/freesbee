import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Top bar window. main.cpp pins it to the top edge (layer-shell) before showing it.
Window {
    id: bar

    visible: false
    height: 32
    color: Theme.panel
    title: qsTr("Freesbee top bar")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    TopPanel {
        anchors.fill: parent
        battery: System.battery
        // TODO: open QuickSettings in a layer-shell popup under the status icons.
    }
}
