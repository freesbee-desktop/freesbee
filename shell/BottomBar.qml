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
        desktopShown: Windows.desktopShown
        // labwc's workspaces; four tiles until it has told us.
        workspaceCount: Workspaces.available ? Workspaces.names.length : 4
        workspace: Workspaces.available ? Workspaces.current : 0

        onAppsClicked: ShellState.appGridOpen = !ShellState.appGridOpen
        // The rest of the bar's buttons close the app grid, which would
        // otherwise stay over what they bring forward.
        onShowDesktopClicked: {
            ShellState.appGridOpen = false
            Windows.toggleShowDesktop()
        }
        onWorkspaceClicked: index => {
            ShellState.appGridOpen = false
            Workspaces.activate(index)
        }
        // An open app comes forward (or minimizes, if it has focus).
        onLaunch: app => {
            ShellState.appGridOpen = false
            if (!Windows.activateApp(app.id))
                Apps.launch(app)
        }
    }
}
