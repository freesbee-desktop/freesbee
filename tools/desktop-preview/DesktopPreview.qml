import QtQuick
import Freesbee.UI
import Freesbee.Shell
import Freesbee.Calculator
import Freesbee.TextEditor
import Freesbee.Lock

// The whole desktop in one window, built from the real shell and app QML:
// wallpaper, desktop icons, an app window, both bars and (with --app-grid)
// the app grid or (with --quick-settings) quick settings; --dark for dark mode.
// --text-editor shows the text editor maximized instead of the calculator, and
// --menu <name> opens one of the focused app's menus in the top bar.
// --system-menu opens the menu under freesbee's mark, --power-dialog the
// shut down question, --lock-screen shows the lock screen over everything
// (with --caps-lock, its Caps Lock warning),
// --battery-warning the warning shown at 5% battery, --notifications two
// notification banners, --calendar the calendar with the notification
// center, --tray-menu an app's tray icon with its menu open.
// What labwc would draw (window frames) is mocked.
//
// Screenshot it with:
//   QT_QPA_PLATFORM=offscreen FREESBEE_SCREENSHOT=shots freesbee-desktop-preview [--app-grid]
FreesbeeWindow {
    id: desktop

    width: 1440
    height: 900
    visible: true
    title: lockScreenShown ? "lock screen"
         : batteryWarningShown ? "desktop battery warning"
         : notificationsShown ? "desktop notifications"
         : calendarShown ? "desktop calendar"
         : powerDialogShown ? "desktop power dialog"
         : systemMenuOpen ? "desktop system menu"
         : trayMenuShown ? "desktop tray menu"
         : appGridOpen ? "desktop app grid"
         : quickSettingsOpen ? "desktop quick settings"
         : textEditorOpen ? (openMenu !== "" ? "desktop text editor menu" : "desktop text editor")
         : desktopShown ? "desktop shown"
         : "desktop"

    readonly property bool appGridOpen: Qt.application.arguments.indexOf("--app-grid") >= 0
    property bool quickSettingsOpen: Qt.application.arguments.indexOf("--quick-settings") >= 0
    readonly property bool textEditorOpen: Qt.application.arguments.indexOf("--text-editor") >= 0
    property bool systemMenuOpen: Qt.application.arguments.indexOf("--system-menu") >= 0
    readonly property bool powerDialogShown: Qt.application.arguments.indexOf("--power-dialog") >= 0
    readonly property bool lockScreenShown: Qt.application.arguments.indexOf("--lock-screen") >= 0
    readonly property bool batteryWarningShown: Qt.application.arguments.indexOf("--battery-warning") >= 0
    readonly property bool notificationsShown: Qt.application.arguments.indexOf("--notifications") >= 0
    readonly property bool calendarShown: Qt.application.arguments.indexOf("--calendar") >= 0
    readonly property bool trayMenuShown: Qt.application.arguments.indexOf("--tray-menu") >= 0
    readonly property bool desktopShown: bottomPanel.desktopShown
    readonly property string openMenu: {
        const args = Qt.application.arguments
        const i = args.indexOf("--menu")
        return i >= 0 && i + 1 < args.length ? args[i + 1] : ""
    }

    // --dark starts in dark mode (the theme is applied by FreesbeeWindow
    // first). The preview never follows nor writes the user's settings.
    Component.onCompleted: {
        FreesbeeTheme.followSettings = false
        Theme.dark = Qt.application.arguments.indexOf("--dark") >= 0
    }

    // ------------------------------------------------------------ Wallpaper
    // --wallpaper <file> shows an image instead of Freesbee's own wallpaper.
    Wallpaper {
        id: wallpaper
        anchors.fill: parent
        source: {
            const args = Qt.application.arguments
            const i = args.indexOf("--wallpaper")
            return i >= 0 && i + 1 < args.length ? Qt.resolvedUrl("file://" + args[i + 1]) : ""
        }
    }

    BarShadows {
        anchors.fill: parent
        topInset: topPanel.height
        bottomInset: bottomPanel.height
    }

    // ------------------------------------------------------- Desktop icons
    // --desktop-folder shows the real desktop folder instead of the samples.
    DesktopIcons {
        anchors.fill: parent
        anchors.topMargin: topPanel.height
        anchors.bottomMargin: bottomPanel.height
        onLight: wallpaper.light
        Component.onCompleted: {
            if (Qt.application.arguments.indexOf("--desktop-folder") >= 0)
                DesktopFolder.scan()
        }
    }

    // ---------------------------------------------------------- App window
    WindowDecoration {
        visible: !desktop.textEditorOpen && !desktop.desktopShown
        // To the right of the tagline, so the wallpaper stays readable.
        x: 1000
        y: 150
        width: 340
        height: titleBarHeight + calculator.implicitHeight
        title: qsTr("Calculator")

        CalculatorView {
            id: calculator
            anchors.fill: parent
        }
    }

    WindowDecoration {
        visible: desktop.textEditorOpen && !desktop.desktopShown
        maximized: true
        anchors.top: topPanel.bottom
        anchors.bottom: bottomPanel.top
        anchors.left: parent.left
        anchors.right: parent.right
        title: textEditor.title

        TextEditorView {
            id: textEditor
            anchors.fill: parent
            sample: true
        }
    }

    // ------------------------------------------------------------ App grid
    AppGrid {
        visible: desktop.appGridOpen
        anchors.top: topPanel.bottom
        anchors.bottom: bottomPanel.top
        anchors.left: parent.left
        anchors.right: parent.right
    }

    // ---------------------------------------------------------------- Bars
    TopPanel {
        id: topPanel
        width: parent.width
        height: implicitHeight
        appName: desktop.appGridOpen || desktop.desktopShown ? qsTr("Freesbee")
               : desktop.textEditorOpen ? qsTr("Text Editor")
               : qsTr("Calculator")
        menus: desktop.appGridOpen || desktop.desktopShown ? []
             : desktop.textEditorOpen ? textEditor.menus
             : calculator.menus
        activeMenu: menus.findIndex(m => m.label === desktop.openMenu)
        battery: 86
        live: false
        now: new Date(2026, 11, 6, 14, 32)
        quickSettingsOpen: desktop.quickSettingsOpen
        onQuickSettingsRequested: desktop.quickSettingsOpen = !desktop.quickSettingsOpen
        systemMenuOpen: desktop.systemMenuOpen
        onSystemMenuRequested: desktop.systemMenuOpen = !desktop.systemMenuOpen
        trayItems: desktop.trayMenuShown ? trayItems : null
        trayMenuKey: desktop.trayMenuShown ? 1 : -1
        onTrayMenuRequested: (key, x) => trayMenu.x = x
    }

    // A music player's tray icon (Tray in freesbee-shell) and its menu, as
    // a real one sends them.
    ListModel {
        id: trayItems
        ListElement {
            key: 1
            title: "Music"
            iconSource: "data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAxNiAxNiI+PGNpcmNsZSBjeD0iOCIgY3k9IjgiIHI9IjciIGZpbGw9IiMyRTdEM0UiLz48cGF0aCBkPSJNNi41IDQuNXY1LjJhMS44IDEuOCAwIDEgMCAxLjIgMS43VjYuNmwzLTAuOVY0eiIgZmlsbD0iI2ZmZiIvPjwvc3ZnPg=="
            status: "Active"
        }
    }

    TrayMenu {
        id: trayMenu
        visible: desktop.trayMenuShown
        anchors.top: topPanel.bottom
        anchors.topMargin: 4
        // Under the icon: the tray comes first on the right of the bar.
        x: topPanel.width - 307
        entries: [
            { id: 1, label: qsTr("Show Player"), enabled: true, toggle: "" },
            { id: 2, label: qsTr("Pause"), enabled: true, toggle: "" },
            { id: 3, label: qsTr("Next Track"), enabled: true, toggle: "" },
            { id: 4, separator: true },
            { id: 5, label: qsTr("Shuffle"), enabled: true, toggle: "checkmark", checked: true },
            { id: 6, label: qsTr("Playlists"), enabled: true, toggle: "", submenu: [] },
            { id: 7, separator: true },
            { id: 8, label: qsTr("Quit"), enabled: true, toggle: "" }
        ]
    }

    SystemMenu {
        visible: desktop.systemMenuOpen
        anchors.top: topPanel.bottom
        anchors.topMargin: 4
        anchors.left: parent.left
        anchors.leftMargin: 8
        canPowerOff: true
        canSuspend: true
        userName: "jr"
    }

    QuickSettings {
        visible: desktop.quickSettingsOpen
        anchors.top: topPanel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
        wifiNetwork: "home"
        battery: 86
        updates: 12
        userName: "jr"
        // A web player in Firefox, as MediaPlayers would show it.
        mediaShown: true
        mediaPlayer: "Firefox"
        mediaTitle: "Weightless"
        mediaArtist: "Marconi Union"
        mediaPlaying: true
        mediaCanPrevious: false
    }

    BottomPanel {
        id: bottomPanel
        anchors.bottom: parent.bottom
        width: parent.width
        height: implicitHeight
        appGridOpen: desktop.appGridOpen
        running: ["files", "monitor", desktop.textEditorOpen ? "text" : "calculator"]
        desktopShown: Qt.application.arguments.indexOf("--show-desktop") >= 0
        onShowDesktopClicked: desktopShown = !desktopShown
        onWorkspaceClicked: index => workspace = index
    }

    BatteryWarningCard {
        visible: desktop.batteryWarningShown
        anchors.top: topPanel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
        level: "critical"
        percent: 5
        canSuspend: true
    }

    Column {
        visible: desktop.notificationsShown
        anchors.top: topPanel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
        spacing: 8

        NotificationCard {
            appName: "Mail"
            summary: "Ana Souza"
            body: "Can we move Thursday's meeting to 3 PM? The room is taken before that."
            actions: [{ key: "reply", label: "Reply" }, { key: "archive", label: "Archive" }]
            hasDefault: true
            time: new Date(2026, 11, 6, 14, 31)
        }
        NotificationCard {
            appName: "Updates"
            summary: "12 updates available"
            body: "Open Settings to see and install them."
            hasDefault: true
            time: new Date(2026, 11, 6, 14, 25)
        }
    }

    // The calendar under the clock, with the notification center.
    Column {
        visible: desktop.calendarShown
        anchors.top: topPanel.bottom
        anchors.topMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
        spacing: 8

        CalendarPanel {
            id: sampleCalendar
        }
        NotificationList {
            width: sampleCalendar.width
            model: ListModel {
                ListElement { notificationId: 1; appName: "Settings"; summary: "Updates installed"; body: "The system as it was before is kept as freesbee-2026-12-06-1425. If something went wrong, boot into it from Settings → Updates."; iconSource: ""; hasDefault: false; urgency: 1; time: "2026-12-06T14:31:00" }
                ListElement { notificationId: 2; appName: "Mail"; summary: "Ana Souza"; body: "Can we move Thursday's meeting to 3 PM?"; iconSource: ""; hasDefault: true; urgency: 1; time: "2026-12-06T14:20:00" }
                ListElement { notificationId: 3; appName: "Battery"; summary: "Battery low"; body: "5% left. Plug in the charger."; iconSource: ""; hasDefault: false; urgency: 2; time: "2026-12-06T13:05:00" }
            }
        }
    }

    PowerDialog {
        anchors.fill: parent
        action: desktop.powerDialogShown ? "shutDown" : ""
    }

    LockScreen {
        anchors.fill: parent
        visible: desktop.lockScreenShown
        sample: true
        sampleCapsLock: Qt.application.arguments.indexOf("--caps-lock") >= 0
    }
}
