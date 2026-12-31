import QtQuick
import Freesbee.UI

// The top bar's contents bound to ShellState, for TopBar and TopMenus: the
// same bar in both windows, so whichever is on top looks the same.
TopPanel {
    id: panel

    height: implicitHeight
    battery: System.battery
    onAC: System.onAC
    wifiDevice: System.wifiDevice
    wifiOn: System.wifiOn
    wifiConnected: System.wifiNetwork !== ""
    otherBootEnvironment: Updates.otherBootEnvironment
    doNotDisturb: Notifications.doNotDisturb
    volume: System.volume
    muted: System.muted
    onBootEnvironmentRequested: {
        ShellState.closeTop()
        System.run(["freesbee-settings", "updates"])
    }
    appName: ShellState.appName
    menus: ShellState.menus
    quickSettingsOpen: ShellState.topPanel === "quickSettings"
    calendarOpen: ShellState.topPanel === "calendar"
    systemMenuOpen: ShellState.topPanel === "system"
    onSystemMenuRequested: ShellState.togglePanel("system")
    onQuickSettingsRequested: ShellState.togglePanel("quickSettings")
    onCalendarRequested: ShellState.togglePanel("calendar")

    trayItems: Tray
    trayMenuKey: ShellState.topPanel === "tray" ? Tray.menuKey : -1
    onTrayActivated: (key, x) => {
        ShellState.closeTop()
        Tray.activate(key, Math.round(x), panel.height)
    }
    onTraySecondaryActivated: (key, x) => {
        ShellState.closeTop()
        Tray.secondaryActivate(key, Math.round(x), panel.height)
    }
    onTrayMenuRequested: (key, x) => ShellState.openTrayMenu(key, x)

    // MenuBar sets its activeMenu itself on clicks, which would undo a
    // binding: keep the two in step both ways instead.
    onActiveMenuChanged: ShellState.topMenu = activeMenu
    Connections {
        target: ShellState
        function onTopMenuChanged() { panel.activeMenu = ShellState.topMenu }
    }
    Component.onCompleted: activeMenu = ShellState.topMenu
}
