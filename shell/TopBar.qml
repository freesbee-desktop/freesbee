import QtQuick
import QtQuick.Window
import Freesbee.UI

// Top bar window. main.cpp pins it to the top edge (layer-shell) before
// showing it, reserving the bar's height for it.
//
// It shows the focused app's name and menus, the status icons and the clock.
// Opening a menu or a panel shows TopMenus over it, which draws the same bar
// plus what dropped down (ShellState explains why it is another window).
Window {
    id: bar

    visible: false
    height: panel.implicitHeight
    color: "transparent"
    title: qsTr("Freesbee top bar")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    TopBarPanel {
        id: panel
        width: parent.width
    }
}
