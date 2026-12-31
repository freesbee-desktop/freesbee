pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Appearance: light or dark, for the shell and every freesbee app.
SettingsPage {
    id: page

    title: qsTr("Appearance")

    // A small picture of the desktop in one mode, to click.
    component ModeCard: Column {
        id: card

        property bool dark: false
        property string label: ""
        readonly property bool selected: FreesbeeSettings.darkMode === dark

        spacing: Theme.sp2

        Rectangle {
            width: 136
            height: 88
            radius: Theme.radiusMd
            color: card.dark ? FreesbeeTheme.navy : FreesbeeTheme.offWhite
            border.width: card.selected ? 3 : 1
            border.color: card.selected ? Theme.primary : Theme.border

            Accessible.role: Accessible.RadioButton
            Accessible.name: card.label
            Accessible.checked: card.selected

            // Top bar.
            Rectangle {
                x: 3; y: 3
                width: parent.width - 6
                height: 9
                radius: 2
                color: card.dark ? "#141A22" : "#F4F5F7"
            }
            // A window, with its title bar and a highlighted button.
            Rectangle {
                x: 22; y: 22
                width: 92
                height: 54
                radius: 4
                color: card.dark ? "#1A2433" : "#FFFFFF"
                border.color: card.dark ? "#2A323D" : "#E4E6EA"

                Rectangle { x: 8; y: 9; width: 40; height: 5; radius: 2; color: card.dark ? "#3E4A5A" : "#C9CED6" }
                Rectangle { x: 8; y: 20; width: 60; height: 5; radius: 2; color: card.dark ? "#2A3A50" : "#E8EAEE" }
                Rectangle {
                    x: 60; y: 38; width: 24; height: 9; radius: 3
                    color: card.dark ? FreesbeeTheme.honey : FreesbeeTheme.navy
                }
            }

            HoverHandler { cursorShape: Qt.PointingHandCursor }
            TapHandler { onTapped: FreesbeeSettings.darkMode = card.dark }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: card.label
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: card.selected ? Font.DemiBold : Font.Normal
        }
    }

    SettingsGroup {
        note: qsTr("Freesbee's own apps and the desktop change at once. Other apps follow once they support it.")

        SettingRow {
            label: qsTr("Appearance")
            implicitHeight: modes.implicitHeight + Theme.sp4 * 2

            Row {
                id: modes
                spacing: Theme.sp4
                ModeCard { label: qsTr("Light"); dark: false }
                ModeCard { label: qsTr("Dark"); dark: true }
            }
        }

        SettingRow {
            label: qsTr("Accent color")
            description: qsTr("Freesbee's colors: navy in light mode, honey in dark mode.")

            Row {
                spacing: Theme.sp2
                Repeater {
                    model: [FreesbeeTheme.navy, FreesbeeTheme.honey]
                    delegate: Rectangle {
                        required property color modelData
                        width: 18; height: 18; radius: 9
                        color: modelData
                        // On the dark card the navy swatch needs a light
                        // ring, or it disappears.
                        border.color: Theme.dark ? Qt.rgba(1, 1, 1, 0.22) : Theme.border
                    }
                }
            }
        }
    }
}
