import QtQuick
import QtQuick.Window
import Freesbee.UI

// The top bar's menus and panels, in a full-screen window shown while one is
// open (ShellState.topExpanded). main.cpp puts it on the overlay layer over
// the whole screen, bar included: it draws the same bar at the top, so the
// bar seems to stay put, and what dropped down below it. A click anywhere
// else closes it.
Window {
    id: menus

    // Up while something is open, and while it is still fading out.
    visible: ShellState.topExpanded || quickSettingsReveal.busy || systemReveal.busy
             || trayReveal.busy || calendarReveal.busy || notificationsReveal.busy
    color: "transparent"
    title: qsTr("Freesbee top bar menus")
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.WindowDoesNotAcceptFocus

    Component.onCompleted: FreesbeeTheme.apply()

    // Behind everything: a click outside what is open closes it.
    MouseArea {
        anchors.fill: parent
        enabled: ShellState.topExpanded
        onPressed: ShellState.closeTop()
    }

    Shortcut {
        sequence: "Escape"
        onActivated: ShellState.closeTop()
    }

    TopBarPanel {
        id: panel
        width: parent.width
    }

    QuickSettings {
        id: quickSettings
        transformOrigin: Item.TopRight
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12

        showWifi: System.wifiDevice
        wifi: System.wifiOn
        wifiNetwork: System.wifiNetwork
        brightness: System.brightness
        volume: System.volume
        muted: System.muted
        onMutedToggled: muted => System.setMuted(muted)
        battery: System.battery
        charging: System.charging
        userName: System.userName
        // Reading revision makes it follow the file (Settings → Updates, the daily look).
        updates: FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value("updates/available", 0) : 0
        showBluetooth: false
        showDoNotDisturb: true
        doNotDisturb: Notifications.doNotDisturb
        onDoNotDisturbToggled: on => Notifications.doNotDisturb = on
        showSession: true
        wifiToggleable: true

        onBrightnessMoved: value => System.setBrightness(Math.round(value))
        onVolumeMoved: value => System.setVolume(Math.round(value))
        onOpenSettings: menus.session("settings")
        onWifiToggled: on => System.setWifi(on)
        onOpenUpdates: menus.session("updates")
        onOpenWifiSettings: {
            ShellState.closeTop()
            System.run(["freesbee-settings", "wifi"])
        }
        onLock: menus.session("lock")
        onPowerOff: menus.session("shutDown")

        mediaShown: MediaPlayers.count > 0
        mediaPlayer: MediaPlayers.identity
        mediaTitle: MediaPlayers.title
        mediaArtist: MediaPlayers.artist
        mediaArt: MediaPlayers.artUrl
        mediaPlaying: MediaPlayers.playing
        mediaCanPlayPause: MediaPlayers.canPlayPause
        mediaCanNext: MediaPlayers.canNext
        mediaCanPrevious: MediaPlayers.canPrevious
        mediaPlayers: MediaPlayers.count
        onMediaPlayPause: MediaPlayers.playPause()
        onMediaNext: MediaPlayers.next()
        onMediaPrevious: MediaPlayers.previous()
        onMediaSwitch: MediaPlayers.switchPlayer()
        onMediaRaise: {
            ShellState.closeTop()
            MediaPlayers.raise()
        }
    }

    // What the system menu and quick settings' session row ask for.
    function session(action) {
        switch (action) {
        case "about":
            ShellState.closeTop()
            System.run(["freesbee-settings", "about"])
            break
        case "settings":
            ShellState.closeTop()
            System.run(["freesbee-settings"])
            break
        case "updates":
            ShellState.closeTop()
            System.run(["freesbee-settings", "updates"])
            break
        case "lock":
            ShellState.closeTop()
            System.lock()
            break
        case "suspend":
            ShellState.closeTop()
            System.suspend()
            break
        case "restart":
        case "shutDown":
            if (!System.canPowerOff) {
                ShellState.togglePanel("system")   // says why it cannot
                break
            }
            ShellState.topPanel = "power:" + action
            break
        case "logOut":
            ShellState.topPanel = "power:logOut"
            break
        }
    }

    Reveal {
        id: quickSettingsReveal
        target: quickSettings
        shown: ShellState.topPanel === "quickSettings"
    }

    SystemMenu {
        id: systemMenu
        transformOrigin: Item.TopLeft
        anchors.top: panel.bottom
        anchors.topMargin: 4
        anchors.left: parent.left
        anchors.leftMargin: 8

        canPowerOff: System.canPowerOff
        canSuspend: System.canSuspend
        userName: System.userName
        onPicked: action => menus.session(action)
    }

    // A tray icon's menu, under its icon, kept on screen.
    Reveal {
        id: systemReveal
        target: systemMenu
        shown: ShellState.topPanel === "system"
    }

    TrayMenu {
        id: trayMenu
        transformOrigin: Item.Top
        anchors.top: panel.bottom
        anchors.topMargin: 4
        x: Math.max(8, Math.min(ShellState.trayMenuX, menus.width - width - 8))

        entries: Tray.menu
        onClicked: id => {
            Tray.clicked(id)
            ShellState.closeTop()
        }
        onSubmenuOpened: id => Tray.aboutToShow(id)
    }

    Reveal {
        id: trayReveal
        target: trayMenu
        shown: ShellState.topPanel === "tray" && trayMenu.entries.length > 0
    }

    // Restart, shut down, log out: ask first, go ahead after a minute.
    PowerDialog {
        anchors.fill: parent
        action: ShellState.topPanel.startsWith("power:") ? ShellState.topPanel.slice(6) : ""
        onCancelled: ShellState.closeTop()
        onConfirmed: action => {
            ShellState.closeTop()
            if (action === "restart")
                System.restart()
            else if (action === "shutDown")
                System.shutDown()
            else
                System.logOut()
        }
    }

    CalendarPanel {
        id: calendar
        transformOrigin: Item.TopRight
        anchors.top: panel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12

        Connections {
            target: ShellState
            function onTopPanelChanged() { if (ShellState.topPanel === "calendar") calendar.reset() }
        }
    }

    Reveal {
        id: calendarReveal
        target: calendar
        shown: ShellState.topPanel === "calendar"
    }

    NotificationList {
        id: notifications
        transformOrigin: Item.TopRight
        anchors.top: calendar.bottom
        anchors.topMargin: 8
        anchors.right: calendar.right
        width: calendar.width
        maxHeight: Math.max(120, menus.height - calendar.y - calendar.height - 120)
        model: Notifications.history
        onActivated: id => { ShellState.closeTop(); Notifications.invoke(id, "default") }
        onActionClicked: (id, key) => Notifications.invoke(id, key)
        onDismissed: id => Notifications.dismiss(id)
        onCleared: Notifications.clearHistory()
    }

    Reveal {
        id: notificationsReveal
        target: notifications
        shown: ShellState.topPanel === "calendar"
    }
}
