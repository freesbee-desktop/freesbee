import QtQuick
import Freesbee.UI

// Contents of the top bar: Freesbee's mark (a hive cell), focused app and its menus, status and clock.
// TopBar puts it in a layer-shell window; the desktop preview uses it directly.
Rectangle {
    id: root

    // The focused app's name (in freesbee-shell, from the compositor).
    property string appName: qsTr("Freesbee")
    property int battery: -1              // percent; -1 hides it
    property bool onAC: false             // plugged in: the charging icon
    // Wi-Fi: no device hides the icon; off, on and not connected, connected.
    property bool wifiDevice: true
    property bool wifiOn: true
    property bool wifiConnected: true
    // Running from a boot environment other than the default one (picked in
    // the loader menu): its name, shown as a reminder; "" hides it.
    property string otherBootEnvironment: ""
    property bool doNotDisturb: false     // a bell with a slash among the status icons
    // Sound: the level in percent (-1, no mixer: no icon) and muted.
    property int volume: 70
    property bool muted: false

    // The speaker: crossed out when muted, then no, one or two waves.
    function speakerIcon(volume, muted) {
        return muted ? Icons.speakerSlash
             : volume <= 0 ? Icons.speakerNone
             : volume < 50 ? Icons.speakerLow
             : Icons.speakerHigh
    }
    property date now: new Date()
    property bool live: true              // false keeps `now` fixed (previews)
    property bool quickSettingsOpen: false
    // Menus of the focused app, in Mahina MenuBar's format, shown after its name.
    // ShellState builds them from what the app sent and a Window menu.
    // TODO: menus of Qt and KDE apps (dbusmenu), once labwc can tell which
    // window they belong to (notes: app integration).
    property var menus: []
    property alias activeMenu: menuBar.activeMenu

    property bool calendarOpen: false
    property bool systemMenuOpen: false

    // The system tray: apps' icons (Tray, in freesbee-shell), a model with
    // key, title, iconSource and status; the key of the one whose menu is
    // open. A left click asks the app to show itself, a right click opens
    // its menu (x: the icon's left edge in the window).
    property var trayItems: null
    property int trayMenuKey: -1
    signal trayActivated(int key, real x)
    signal traySecondaryActivated(int key, real x)
    signal trayMenuRequested(int key, real x)

    signal quickSettingsRequested()
    signal calendarRequested()
    signal bootEnvironmentRequested()
    // freesbee's mark: the system menu (sleep, restart, shut down, lock…).
    signal systemMenuRequested()

    implicitHeight: 32
    color: Theme.panel

    Timer {
        interval: 1000
        running: root.live
        repeat: true
        onTriggered: root.now = new Date()
    }

    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Theme.border
    }

    Row {
        anchors.left: parent.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 26
            height: 22
            radius: 6
            color: root.systemMenuOpen || markHover.hovered ? Theme.hover : "transparent"

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("System menu")

            HiveMark {
                size: 14
                anchors.centerIn: parent
            }
            HoverHandler { id: markHover }
            MouseArea {
                anchors.fill: parent
                onClicked: root.systemMenuRequested()
            }
        }

        Text {
            text: root.appName
            anchors.verticalCenter: parent.verticalCenter
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: Font.Bold
            color: Theme.textPrimary
        }

        // MenuBar puts its click-outside-to-close area in its parent, with
        // anchors.fill, which a Row does not allow; this Item holds that
        // parent. In freesbee-shell, TopMenus closes menus on clicks elsewhere.
        Item {
            width: menuBar.implicitWidth
            height: 24
            anchors.verticalCenter: parent.verticalCenter

            // The MenuBar's parent reaches past the bar, down and to the
            // right, over where a dropdown opens: Qt Quick gives a click on
            // a dropdown item to the item only when this parent holds the
            // point too (checked with Qt 6.12), so with a parent the size of
            // the bar every click on a menu item fell through to TopMenus'
            // backdrop and only closed the menu.
            Item {
                width: menuBar.implicitWidth + 240
                height: 24 + 2000

                MenuBar {
                    id: menuBar
                    width: implicitWidth
                    height: 24
                    menus: root.menus
                }
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        spacing: 14

        // The tray, left of everything Freesbee's own, as menu extras on macOS.
        // An app that only wants to be seen (Passive) is not shown.
        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            visible: root.trayItems !== null

            Repeater {
                model: root.trayItems

                delegate: Rectangle {
                    id: trayIcon

                    required property int key
                    required property string title
                    required property string iconSource
                    required property string status

                    visible: status !== "Passive"
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 26
                    radius: 6
                    color: root.trayMenuKey === key || trayHover.hovered ? Theme.hover : "transparent"

                    Accessible.role: Accessible.Button
                    Accessible.name: title

                    Image {
                        anchors.centerIn: parent
                        width: FreesbeeTheme.iconSm
                        height: FreesbeeTheme.iconSm
                        sourceSize: Qt.size(FreesbeeTheme.iconSm * 2, FreesbeeTheme.iconSm * 2)
                        source: trayIcon.iconSource
                        smooth: true
                        mipmap: true
                    }

                    HoverHandler { id: trayHover }
                    TapHandler {
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                        onTapped: (point, button) => {
                            const x = trayIcon.mapToItem(null, 0, 0).x
                            if (button === Qt.RightButton)
                                root.trayMenuRequested(trayIcon.key, x)
                            else if (button === Qt.MiddleButton)
                                root.traySecondaryActivated(trayIcon.key, x)
                            else
                                root.trayActivated(trayIcon.key, x)
                        }
                    }
                }
            }
        }

        // Not the default boot environment: a reminder that opens Updates.
        Rectangle {
            visible: root.otherBootEnvironment !== ""
            anchors.verticalCenter: parent.verticalCenter
            width: beRow.implicitWidth + 16
            height: 26
            radius: 6
            color: beHover.hovered ? Theme.hover : "transparent"

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Running from boot environment %1").arg(root.otherBootEnvironment)

            Row {
                id: beRow
                anchors.centerIn: parent
                spacing: 5

                Icon {
                    name: Icons.clockCounterClockwise
                    size: FreesbeeTheme.iconSm
                    color: "#B86E08"
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: root.otherBootEnvironment
                    anchors.verticalCenter: parent.verticalCenter
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    color: Theme.textPrimary
                }
            }

            HoverHandler { id: beHover }
            TapHandler { onTapped: root.bootEnvironmentRequested() }
        }

        // Status icons: one target that opens quick settings.
        Rectangle {
            id: status

            anchors.verticalCenter: parent.verticalCenter
            width: statusRow.implicitWidth + 16
            height: 26
            radius: 6
            color: root.quickSettingsOpen ? Theme.hover
                 : statusHover.hovered ? Theme.hover
                 : "transparent"

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Quick settings")

            Row {
                id: statusRow

                anchors.centerIn: parent
                spacing: 14

                Icon {
                    visible: root.doNotDisturb
                    name: Icons.bellSlash
                    size: FreesbeeTheme.iconSm
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: qsTr("Do Not Disturb")
                }

                Icon {
                    visible: root.wifiDevice
                    name: !root.wifiOn ? Icons.wifiSlash
                        : root.wifiConnected ? Icons.wifiHigh
                        : Icons.wifiNone
                    size: FreesbeeTheme.iconSm
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: !root.wifiOn ? qsTr("Wi-Fi: off")
                                   : root.wifiConnected ? qsTr("Wi-Fi: connected")
                                   : qsTr("Wi-Fi: not connected")
                }

                Icon {
                    visible: root.volume >= 0
                    name: root.speakerIcon(root.volume, root.muted)
                    size: FreesbeeTheme.iconSm
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: root.muted ? qsTr("Volume: muted") : qsTr("Volume: %1%").arg(root.volume)
                }

                Row {
                    visible: root.battery >= 0
                    spacing: 5
                    anchors.verticalCenter: parent.verticalCenter

                    Icon {
                        name: root.onAC ? Icons.batteryCharging
                            : root.battery > 60 ? Icons.batteryHigh
                            : root.battery > 25 ? Icons.batteryMedium
                            : Icons.batteryLow
                        size: FreesbeeTheme.iconSm
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: qsTr("%1%").arg(root.battery)
                        anchors.verticalCenter: parent.verticalCenter
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textPrimary
                    }
                }
            }

            HoverHandler { id: statusHover }
            TapHandler { onTapped: root.quickSettingsRequested() }
        }

        // The clock: opens the calendar.
        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: clock.implicitWidth + 16
            height: 26
            radius: 6
            color: root.calendarOpen || clockHover.hovered ? Theme.hover : "transparent"

            Accessible.role: Accessible.Button
            Accessible.name: clock.text

            Text {
                id: clock
                anchors.centerIn: parent
                // Day and month names follow the system locale.
                text: root.now.toLocaleString(Qt.locale(), "ddd MMM d  HH:mm")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.Medium
                color: Theme.textPrimary
            }

            HoverHandler { id: clockHover }
            TapHandler { onTapped: root.calendarRequested() }
        }
    }
}
