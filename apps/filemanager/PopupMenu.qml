import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// A menu opened from code at a point, styled like Mahina's ContextMenu (which
// only opens itself on a right-click over its anchor). Items:
// { label, icon?, shortcut?, danger?, disabled?, action }, null for a divider.
// TODO: move to Mahina as ContextMenu.popup(x, y).
QQC.Popup {
    id: root

    property var model: []

    function show(x, y) {
        root.x = Math.min(x, parent.width - width - 4)
        root.y = Math.min(y, parent.height - implicitHeight - 4)
        open()
    }

    width: 220
    padding: Theme.sp1
    closePolicy: QQC.Popup.CloseOnEscape | QQC.Popup.CloseOnPressOutside
    focus: true

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusMd
        border.color: Theme.border
        border.width: 1
    }

    contentItem: Column {
        Repeater {
            model: root.model

            delegate: Item {
                id: entry

                required property var modelData

                readonly property bool divider: modelData === null
                readonly property bool disabled: !divider && (modelData.disabled ?? false)
                readonly property bool danger: !divider && (modelData.danger ?? false)

                width: root.width - root.padding * 2
                height: divider ? Theme.sp1 * 2 + 1 : 34

                Rectangle {
                    visible: entry.divider
                    anchors.centerIn: parent
                    width: parent.width
                    height: 1
                    color: Theme.border
                }

                Rectangle {
                    visible: !entry.divider
                    anchors.fill: parent
                    radius: Theme.radiusSm
                    color: !entry.disabled && hover.hovered ? (entry.danger ? Theme.errorSubtle : Theme.panel) : "transparent"

                    HoverHandler { id: hover; enabled: !entry.disabled }

                    RowLayout {
                        anchors { fill: parent; leftMargin: Theme.sp3; rightMargin: Theme.sp3 }
                        spacing: Theme.sp2

                        Icon {
                            visible: !entry.divider && (entry.modelData.icon ?? "") !== ""
                            name: entry.divider ? "" : (entry.modelData.icon ?? "")
                            size: 15
                            color: entry.disabled ? Theme.textDisabled : entry.danger ? Theme.error : Theme.textSecondary
                        }
                        Text {
                            Layout.fillWidth: true
                            text: entry.divider ? "" : entry.modelData.label
                            color: entry.disabled ? Theme.textDisabled : entry.danger ? Theme.error : Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                        }
                        Text {
                            visible: !entry.divider && (entry.modelData.shortcut ?? "") !== ""
                            text: entry.divider ? "" : (entry.modelData.shortcut ?? "")
                            color: Theme.textDisabled
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                        }
                    }

                    TapHandler {
                        enabled: !entry.disabled && !entry.divider
                        onTapped: {
                            root.close()
                            if (entry.modelData.action)
                                entry.modelData.action()
                        }
                    }
                }
            }
        }
    }
}
