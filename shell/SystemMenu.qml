import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// The menu under freesbee's mark in the top bar: about this computer,
// Settings, and the session (sleep, restart, shut down, lock, log out).
// A panel of TopMenus, like quick settings, drawn like the app menus.
Rectangle {
    id: root

    property bool canPowerOff: false
    property bool canSuspend: false
    property string userName: ""

    // What was picked: "about", "settings", "suspend", "restart",
    // "shutDown", "lock" or "logOut".
    signal picked(string action)

    readonly property var items: [
        { action: "about",    label: qsTr("About This Computer") },
        { action: "settings", label: qsTr("Settings…") },
        null,
        { action: "suspend",  label: qsTr("Sleep"),        disabled: !root.canSuspend },
        { action: "restart",  label: qsTr("Restart…"),     disabled: !root.canPowerOff },
        { action: "shutDown", label: qsTr("Shut Down…"),   disabled: !root.canPowerOff },
        null,
        { action: "lock",     label: qsTr("Lock Screen"),  shortcut: "Super+L" },
        { action: "logOut",   label: root.userName !== "" ? qsTr("Log Out %1…").arg(root.userName) : qsTr("Log Out…") }
    ]

    width: 260
    height: column.implicitHeight + Theme.sp1 * 2
    radius: Theme.radiusMd
    color: FreesbeeTheme.raised
    border.color: FreesbeeTheme.edge
    border.width: 1

    // A menu: the lowest raised level.
    ElevationShadow {
        level: 1
        radius: root.radius
    }

    LitEdge {
        cornerRadius: root.radius
    }

    // Clicks on the menu itself must not reach TopMenus' close-on-click area.
    MouseArea { anchors.fill: parent }

    ColumnLayout {
        id: column

        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp1 }
        spacing: 0

        Repeater {
            model: root.items

            delegate: Loader {
                id: row

                required property var modelData
                Layout.fillWidth: true
                sourceComponent: modelData === null ? divider : entry

                Component {
                    id: divider
                    Item {
                        implicitHeight: Theme.sp1 * 2 + 1
                        Rectangle {
                            anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter }
                            height: 1
                            color: Theme.border
                        }
                    }
                }

                Component {
                    id: entry
                    Rectangle {
                        readonly property bool disabled: row.modelData.disabled === true

                        implicitHeight: 32
                        radius: Theme.radiusSm
                        color: !disabled && hover.hovered ? Theme.surfaceVariant : "transparent"

                        Accessible.role: Accessible.MenuItem
                        Accessible.name: row.modelData.label

                        HoverHandler { id: hover }

                        Text {
                            anchors { left: parent.left; leftMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                            text: row.modelData.label
                            color: parent.disabled ? Theme.textDisabled : Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                        }
                        Text {
                            anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                            visible: (row.modelData.shortcut ?? "") !== ""
                            text: row.modelData.shortcut ?? ""
                            color: Theme.textDisabled
                            font.family: Theme.fontFamilyMono
                            font.pixelSize: Theme.textXs
                        }
                        MouseArea {
                            anchors.fill: parent
                            enabled: !parent.disabled
                            onClicked: root.picked(row.modelData.action)
                        }
                    }
                }
            }
        }

        // Why sleep, restart and shut down are greyed out.
        Text {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.sp3
            Layout.rightMargin: Theme.sp3
            Layout.topMargin: Theme.sp1
            Layout.bottomMargin: Theme.sp2
            visible: !root.canPowerOff || !root.canSuspend
            wrapMode: Text.Wrap
            text: qsTr("To sleep, restart or shut down from here, add your user to the operator group (pw groupmod operator -m %1).")
                  .arg(root.userName !== "" ? root.userName : qsTr("you"))
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
    }
}
