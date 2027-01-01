pragma Singleton
import QtQuick
import Freesbee.UI

// State shared by the shell's windows.
//
// The bottom bar's Apps button opens the app grid, which lives in its own
// window (AppGridWindow).
//
// The top bar's menus and panels are drawn by TopMenus, a full-screen window
// over the bar shown only while one is open; TopBar itself stays the bar's
// height. Both show the same bar, so opening a menu looks seamless. (A bar
// window that grew to the whole screen drew its menus, but on labwc the
// clicks below the bar never reached it.)
QtObject {
    id: state

    property bool appGridOpen: false

    // A single-window app (Help, Packages, Settings) opened again asks, over
    // D-Bus, for its window to come forward.
    readonly property Connections appRaiser: Connections {
        target: ShellApps
        function onRaiseRequested(appId) {
            state.appGridOpen = false
            Windows.focusApp(appId)
        }
    }

    // Another workspace, by the bar or by Super+1..4, closes the app grid.
    readonly property Connections workspaceWatcher: Connections {
        target: Workspaces
        property int last: Workspaces.current
        function onChanged() {
            if (Workspaces.current !== last) {
                last = Workspaces.current
                state.appGridOpen = false
            }
        }
    }

    // The open menu of the focused app (-1: none), and the panel open on the
    // right ("quickSettings", "calendar" or "").
    property int topMenu: -1
    property string topPanel: ""
    readonly property bool topExpanded: topMenu >= 0 || topPanel !== ""

    onTopMenuChanged: {
        if (topMenu >= 0)
            topPanel = ""
        else
            updateMenus()  // what changed while a menu was open
    }

    function togglePanel(name) {
        topMenu = -1
        topPanel = topPanel === name ? "" : name
        if (topPanel === "quickSettings")
            System.refresh()
    }

    function closeTop() {
        topMenu = -1
        topPanel = ""
    }

    // A tray icon's menu ("tray" panel), under the icon at x. The same icon
    // again closes it; an app with no menu of its own kind shows its own.
    property real trayMenuX: 0

    function openTrayMenu(key, x) {
        if (topPanel === "tray" && Tray.menuKey === key) {
            closeTop()
            return
        }
        if (!Tray.openMenu(key, Math.round(x), 32)) {
            closeTop()
            return
        }
        topMenu = -1
        trayMenuX = x
        topPanel = "tray"
    }

    onTopPanelChanged: if (topPanel !== "tray") Tray.closeMenu()

    // A left click that only the app's menu answers.
    readonly property Connections trayWatcher: Connections {
        target: Tray
        function onMenuWanted(key, x) { state.openTrayMenu(key, x) }
    }

    // ------------------------------------------- The focused app, for the bar
    readonly property string appId: Windows.activeAppId
    readonly property int windowId: Windows.activeId

    readonly property string appName: {
        if (windowId < 0)
            return qsTr("Freesbee")
        const app = Apps.forWindow(appId)
        return app.name !== appId ? app.name : (Windows.activeTitle || appId)
    }

    // Its menus: the ones the app sent (ShellMenus, for FreesbeeUI apps),
    // then a Window menu every app gets, before Help as on macOS.
    //
    // Rebuilt only when what they show changes, and never while one is open:
    // any window's title or state change re-evaluates the binding, and a new
    // array makes the menu bar remake its items, so an item pressed then
    // would be gone before the release and the click lost.
    property var menus: []
    readonly property var liveMenus: buildMenus(appId, windowId, Windows.activeMaximized, ShellMenus.revision)
    property string _menusKey: ""
    function updateMenus() {
        if (topMenu >= 0)
            return
        const key = JSON.stringify([appId, windowId, Windows.activeMaximized, ShellMenus.menus(appId)])
        if (key === _menusKey)
            return
        _menusKey = key
        menus = liveMenus
    }
    onLiveMenusChanged: updateMenus()
    Component.onCompleted: updateMenus()

    function buildMenus(appId, windowId, maximized, revision) {
        // The desktop itself, with no window focused, has no menus: there is
        // no app for them to belong to. Help stays in the app grid.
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
        const help = own.length > 0 && own[own.length - 1].label === qsTr("Help")
        return help ? own.slice(0, -1).concat([windowMenu, own[own.length - 1]])
                    : own.concat([windowMenu])
    }
}
