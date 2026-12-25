import QtQuick
import Freesbee.UI

// Contents of the top bar: Freesbee's mark, focused app and its menus, status and clock.
// TopBar puts it in a layer-shell window; the desktop preview uses it directly.
Rectangle {
    id: root

    // The focused app's name (in freesbee-shell, from the compositor).
    property string appName: qsTr("Freesbee")
    property int battery: -1              // percent; -1 hides it
    property bool onAC: false             // plugged in: the charging icon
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

    signal quickSettingsRequested()
    signal calendarRequested()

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

        LogoMark {
            size: 14
            anchors.verticalCenter: parent.verticalCenter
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
        // anchors.fill, which a Row does not allow; this Item is that parent.
        // In freesbee-shell, TopMenus closes menus on clicks elsewhere.
        Item {
            width: menuBar.implicitWidth
            height: 24
            anchors.verticalCenter: parent.verticalCenter

            MenuBar {
                id: menuBar
                anchors.fill: parent
                menus: root.menus
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        spacing: 14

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
                    name: Icons.wifiHigh
                    size: 17
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: qsTr("Wi-Fi")
                }

                Icon {
                    name: Icons.speakerHigh
                    size: 17
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.name: qsTr("Volume")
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
                        size: 18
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
