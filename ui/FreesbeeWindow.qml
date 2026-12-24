import QtQuick
import QtQuick.Window
import Mahina

// Base window for freesbee apps: applies the freesbee theme and paints the
// themed background. Set `visible: true` as with any Window.
//
// `menus` (Mahina MenuBar's format) go to the top bar of freesbee-shell while
// this window has focus.
Window {
    id: window

    property var menus: []

    color: Theme.background
    minimumWidth: 320
    minimumHeight: 200

    Component.onCompleted: FreesbeeTheme.apply()

    onMenusChanged: if (active) MenuExport.publish(menus)
    onActiveChanged: if (active) MenuExport.publish(menus)
}
