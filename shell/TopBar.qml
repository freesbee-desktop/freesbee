import QtQuick
import QtQuick.Window
import Freesbee.UI
import Freesbee.Shell

// Top bar window. main.cpp pins it to the top edge (layer-shell) before
// showing it, reserving the bar's height for it.
//
// It shows the focused app's name and menus: the ones the app sent
// (ShellMenus, for FreesbeeUI apps), then a Window menu every app gets; the
// status icons open quick settings and the clock opens the calendar.
// While any of these is open the window grows to the whole screen,
// transparent below the bar, so it can drop down and a click anywhere else
// closes it; the reserved space stays the bar's height, so windows do not move.
Window {
    id: bar

    readonly property int barHeight: 32
    readonly property bool menuOpen: panel.activeMenu >= 0
    // "quickSettings", "calendar" or "": the panel open on the right.
    property string panelOpen: ""
    readonly property bool expanded: menuOpen || panelOpen !== ""

    function togglePanel(name) {
        panel.activeMenu = -1
        panelOpen = panelOpen === name ? "" : name
        if (panelOpen === "quickSettings")
            System.refresh()
        else if (panelOpen === "calendar")
            calendar.reset()
    }

    function closeAll() {
        panel.activeMenu = -1
        panelOpen = ""
    }

    onMenuOpenChanged: if (menuOpen) panelOpen = ""

    readonly property string appId: Windows.activeAppId
    readonly property int windowId: Windows.activeId

    visible: false
    height: expanded ? Screen.height : barHeight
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

    // Behind everything: while something is open, a click outside it closes it.
    MouseArea {
        anchors.fill: parent
        enabled: bar.expanded
        onPressed: bar.closeAll()
    }

    Shortcut {
        sequence: "Escape"
        enabled: bar.expanded
        onActivated: bar.closeAll()
    }

    TopPanel {
        id: panel

        width: parent.width
        height: bar.barHeight
        battery: System.battery
        onAC: System.onAC
        appName: {
            if (bar.windowId < 0)
                return qsTr("Freesbee")
            const app = Apps.forWindow(bar.appId)
            return app.name !== bar.appId ? app.name : (Windows.activeTitle || bar.appId)
        }
        menus: bar.buildMenus(bar.appId, bar.windowId, Windows.activeMaximized, ShellMenus.revision)
        quickSettingsOpen: bar.panelOpen === "quickSettings"
        calendarOpen: bar.panelOpen === "calendar"
        onQuickSettingsRequested: bar.togglePanel("quickSettings")
        onCalendarRequested: bar.togglePanel("calendar")
    }

    QuickSettings {
        visible: bar.panelOpen === "quickSettings"
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12

        wifi: System.wifiNetwork !== ""
        wifiNetwork: System.wifiNetwork
        brightness: System.brightness
        volume: System.volume
        battery: System.battery
        charging: System.charging
        userName: System.userName
        showBluetooth: false
        showDoNotDisturb: false
        showSession: false
        wifiToggleable: false

        onBrightnessMoved: value => System.setBrightness(Math.round(value))
        onVolumeMoved: value => System.setVolume(Math.round(value))
    }

    CalendarPanel {
        id: calendar
        visible: bar.panelOpen === "calendar"
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
    }
}
