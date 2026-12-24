import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Top bar window. main.cpp pins it to the top edge (layer-shell) before
// showing it, reserving the bar's height for it.
//
// It shows the focused app's name and menus: the ones the app sent
// (ShellMenus, for FreesbeeUI apps), then a Window menu every app gets. While
// a menu is open the window grows to the whole screen, transparent below the
// bar, so the menu can drop down and a click anywhere else closes it; the
// reserved space stays the bar's height, so windows do not move.
Window {
    id: bar

    readonly property int barHeight: 32
    readonly property bool menuOpen: panel.activeMenu >= 0

    readonly property string appId: Windows.activeAppId
    readonly property int windowId: Windows.activeId

    visible: false
    height: menuOpen ? Screen.height : barHeight
    color: "transparent"
    title: qsTr("Freesbee top bar")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    // Menus for the focused window, rebuilt when it or its app's menus change.
    function buildMenus(appId, windowId, maximized, revision) {
        if (windowId < 0)
            return []
        const own = ShellMenus.menus(appId).map((menu, i) => ({
            label: menu.label,
            items: menu.items.map((item, j) => item.separator ? { separator: true } : {
                label: item.label,
                shortcut: item.shortcut ?? "",
                action: function() { ShellMenus.activate(appId, i, j) }
            })
        }))
        const windowMenu = {
            label: qsTr("Window"),
            items: [
                { label: qsTr("Minimize"), action: function() { Windows.minimize(windowId) } },
                { label: maximized ? qsTr("Restore") : qsTr("Zoom"),
                  action: function() { Windows.toggleMaximize(windowId) } },
                { separator: true },
                { label: qsTr("Close"), action: function() { Windows.close(windowId) } }
            ]
        }
        // As on macOS, Window goes before Help.
        const help = own.length > 0 && own[own.length - 1].label === qsTr("Help")
        return help ? own.slice(0, -1).concat([windowMenu, own[own.length - 1]])
                    : own.concat([windowMenu])
    }

    // Behind the bar: while a menu is open, a click outside it closes it.
    MouseArea {
        anchors.fill: parent
        enabled: bar.menuOpen
        onPressed: panel.activeMenu = -1
    }

    TopPanel {
        id: panel

        width: parent.width
        height: bar.barHeight
        battery: System.battery
        appName: {
            if (bar.windowId < 0)
                return qsTr("Freesbee")
            const app = Apps.forWindow(bar.appId)
            return app.name !== bar.appId ? app.name : (Windows.activeTitle || bar.appId)
        }
        menus: bar.buildMenus(bar.appId, bar.windowId, Windows.activeMaximized, ShellMenus.revision)
        // TODO: open QuickSettings below the status icons (roadmap item 4).
    }
}
