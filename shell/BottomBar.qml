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
        running: Windows.appIds
        active: Windows.activeAppId
        desktopShown: Windows.desktopShown
        // labwc's workspaces; four tiles until it has told us.
        workspaceCount: Workspaces.available ? Workspaces.names.length : 4
        workspace: Workspaces.available ? Workspaces.current : 0

        onAppsClicked: ShellState.appGridOpen = !ShellState.appGridOpen
        onShowDesktopClicked: Windows.toggleShowDesktop()
        onWorkspaceClicked: index => Workspaces.activate(index)
        // An open app comes forward (or minimizes, if it has focus).
        onLaunch: app => {
            if (!Windows.activateApp(app.id))
                Apps.launch(app)
        }
    }
}
