import QtQuick
import Freesbee.UI
import Freesbee.Shell
import Freesbee.Calculator
import Freesbee.TextEditor

// The whole desktop in one window, built from the real shell and app QML:
// wallpaper, desktop icons, an app window, both bars and (with --app-grid)
// the app grid or (with --quick-settings) quick settings; --dark for dark mode.
// --text-editor shows the text editor maximized instead of the calculator, and
// --menu <name> opens one of the focused app's menus in the top bar.
// What labwc would draw (window frames) is mocked.
//
// Screenshot it with:
//   QT_QPA_PLATFORM=offscreen FREESBEE_SCREENSHOT=shots freesbee-preview [--app-grid]
FreesbeeWindow {
    id: desktop

    width: 1440
    height: 900
    visible: true
    title: appGridOpen ? "desktop app grid"
         : quickSettingsOpen ? "desktop quick settings"
         : textEditorOpen ? (openMenu !== "" ? "desktop text editor menu" : "desktop text editor")
         : desktopShown ? "desktop shown"
         : "desktop"

    readonly property bool appGridOpen: Qt.application.arguments.indexOf("--app-grid") >= 0
    property bool quickSettingsOpen: Qt.application.arguments.indexOf("--quick-settings") >= 0
    readonly property bool textEditorOpen: Qt.application.arguments.indexOf("--text-editor") >= 0
    readonly property bool desktopShown: bottomPanel.desktopShown
    readonly property string openMenu: {
        const args = Qt.application.arguments
        const i = args.indexOf("--menu")
        return i >= 0 && i + 1 < args.length ? args[i + 1] : ""
    }

    // --dark starts in dark mode (the theme is applied by FreesbeeWindow first).
    Component.onCompleted: {
        const args = Qt.application.arguments
        if (args.indexOf("--dark") >= 0)
            Theme.dark = true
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

    // ------------------------------------------------------- Desktop icons
    Column {
        x: 20
        y: topPanel.height + 20
        spacing: 14

        Repeater {
            model: [
                { name: qsTr("Home"),      icon: Icons.house,          tint: Apps.tints.blue },
                { name: qsTr("Documents"), icon: Icons.fileText,       tint: Apps.tints.amber },
                { name: qsTr("Terminal"),  icon: Icons.terminalWindow, tint: Apps.tints.slate },
                { name: qsTr("Packages"),  icon: Icons.cube,           tint: Apps.tints.teal },
                { name: qsTr("Settings"),  icon: Icons.gear,           tint: Apps.tints.violet },
                { name: qsTr("Trash"),     icon: Icons.trash,          tint: Apps.tints.gray }
            ]

            delegate: DesktopIcon {
                required property var modelData
                name: modelData.name
                icon: modelData.icon
                onLight: wallpaper.light
                tint: modelData.tint
            }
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
    }

    BottomPanel {
        id: bottomPanel
        anchors.bottom: parent.bottom
        width: parent.width
        height: implicitHeight
        appGridOpen: desktop.appGridOpen
        running: ["files", "monitor", desktop.textEditorOpen ? "text" : "calculator"]
        active: desktopShown ? "" : desktop.textEditorOpen ? "text" : "calculator"
        desktopShown: Qt.application.arguments.indexOf("--show-desktop") >= 0
    }
}
