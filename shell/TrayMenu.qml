import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// A tray icon's menu, as the app sent it (Tray.menu), drawn like the system
// menu. A submenu opens in place, with a row at the top that goes back.
// A panel of TopMenus.
Rectangle {
    id: root

    // [{ id, label, enabled, toggle, checked, submenu } or { id, separator }]
    property var entries: []

    signal clicked(int id)
    signal submenuOpened(int id)

    // The submenus open, by id, outermost first; looked up in entries each
    // time, so a menu the app updates while open stays current.
    property var path: []

    function lookUp(entries, id) {
        for (let i = 0; i < entries.length; ++i)
            if (entries[i].id === id)
                return entries[i]
        return null
    }

    readonly property var current: {
        let items = root.entries ?? []
        let title = ""
        for (let i = 0; i < root.path.length; ++i) {
            const e = root.lookUp(items, root.path[i])
            if (!e || !e.submenu)
                return { title: "", items: root.entries ?? [] }
            items = e.submenu
            title = e.label
        }
        return { title: title, items: items }
    }

    // A new menu starts at its top.
    onVisibleChanged: path = []

    width: Math.min(320, Math.max(200, column.implicitWidth + Theme.sp1 * 2))
    height: column.implicitHeight + Theme.sp1 * 2
    radius: Theme.radiusMd
    color: FreesbeeTheme.raised
    border.color: FreesbeeTheme.edge
    border.width: 1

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

        // Inside a submenu: its name, which goes back.
        Rectangle {
            visible: root.path.length > 0
            Layout.fillWidth: true
            implicitWidth: backRow.implicitWidth + Theme.sp3 * 2
            implicitHeight: 32
            radius: Theme.radiusSm
            color: backHover.hovered ? Theme.surfaceVariant : "transparent"

            Accessible.role: Accessible.MenuItem
            Accessible.name: qsTr("Back")

            Row {
                id: backRow
                anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
                spacing: Theme.sp1

                Icon {
                    name: Icons.caretLeft
                    size: FreesbeeTheme.iconXs
                    color: Theme.textSecondary
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: root.current.title
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.Medium
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
            HoverHandler { id: backHover }
            MouseArea {
                anchors.fill: parent
                onClicked: root.path = root.path.slice(0, -1)
            }
        }

        Repeater {
            model: root.current.items

            delegate: Loader {
                id: row

                required property var modelData
                Layout.fillWidth: true
                sourceComponent: modelData.separator === true ? divider : entry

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
                        readonly property bool disabled: row.modelData.enabled === false
                        readonly property bool hasSubmenu: row.modelData.submenu !== undefined
                        readonly property bool toggles: (row.modelData.toggle ?? "") !== ""

                        implicitWidth: label.implicitWidth + Theme.sp3 * 2 + (toggles ? 20 : 0) + (hasSubmenu ? 20 : 0)
                        implicitHeight: 32
                        radius: Theme.radiusSm
                        color: !disabled && hover.hovered ? Theme.surfaceVariant : "transparent"

                        Accessible.role: toggles ? Accessible.CheckBox : Accessible.MenuItem
                        Accessible.name: row.modelData.label
                        Accessible.checkable: toggles
                        Accessible.checked: row.modelData.checked === true

                        HoverHandler { id: hover }

                        // A check, or a dot for a chosen radio entry.
                        Icon {
                            visible: parent.toggles && row.modelData.checked === true
                            name: row.modelData.toggle === "radio" ? Icons.circle : Icons.check
                            size: FreesbeeTheme.iconXs
                            color: parent.disabled ? Theme.textDisabled : Theme.textPrimary
                            anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
                        }
                        Text {
                            id: label
                            anchors {
                                left: parent.left
                                leftMargin: Theme.sp3 + (parent.toggles ? 20 : 0)
                                right: parent.right
                                rightMargin: Theme.sp3 + (parent.hasSubmenu ? 20 : 0)
                                verticalCenter: parent.verticalCenter
                            }
                            text: row.modelData.label
                            elide: Text.ElideRight
                            color: parent.disabled ? Theme.textDisabled : Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                        }
                        Icon {
                            visible: parent.hasSubmenu
                            name: Icons.caretRight
                            size: FreesbeeTheme.iconXs
                            color: Theme.textSecondary
                            anchors { right: parent.right; rightMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
                        }
                        MouseArea {
                            anchors.fill: parent
                            enabled: !parent.disabled
                            onClicked: {
                                if (parent.hasSubmenu) {
                                    root.submenuOpened(row.modelData.id)
                                    root.path = root.path.concat([row.modelData.id])
                                } else {
                                    root.clicked(row.modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
