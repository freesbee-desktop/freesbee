import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// App grid window: shown while ShellState.appGridOpen is true. main.cpp puts
// it on the top layer (layer-shell) between the bars, with the keyboard, so
// typing goes straight to the search field. Escape or the Apps button closes
// it, and so does starting an app.
Window {
    id: window

    visible: ShellState.appGridOpen
    title: qsTr("Freesbee apps")
    flags: Qt.FramelessWindowHint

    Component.onCompleted: FreesbeeTheme.apply()

    onVisibleChanged: {
        if (!visible)
            return
        Probes.event("app-grid-opened")
        grid.reset()
    }

    AppGrid {
        id: grid
        anchors.fill: parent
        onLaunch: app => {
            Apps.launch(app)
            ShellState.appGridOpen = false
        }
    }

    Shortcut {
        sequence: "Escape"
        onActivated: ShellState.appGridOpen = false
    }
}
