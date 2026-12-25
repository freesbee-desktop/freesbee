pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Mouse & Touchpad: speed, scrolling direction and touchpad clicks. Saved in
// settings.ini; freesbee writes labwc's configuration from it and labwc
// applies it at once. A setting never changed keeps the device's default.
SettingsPage {
    id: page

    title: qsTr("Mouse & Touchpad")

    // Reading revision makes a binding that calls this follow the file
    // ("void revision" alone is compiled away and follows nothing).
    function flag(key, fallback) {
        return FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value(key, fallback) : fallback
    }

    component SpeedRow: SettingRow {
        id: row

        property string key: ""

        label: qsTr("Pointer speed")

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Slow")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Slider {
            id: slider
            width: 180
            anchors.verticalCenter: parent.verticalCenter
            from: -1
            to: 1
            stepSize: 0.1
            value: page.flag(row.key, 0.0)
            onMoved: save.restart()
            Accessible.name: row.label
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Fast")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }
        Timer {
            id: save
            interval: 250
            onTriggered: FreesbeeSettings.setValue(row.key, Math.round(slider.value * 10) / 10, 0.0)
        }
    }

    SettingsGroup {
        heading: qsTr("Mouse")

        SpeedRow { key: "mouse/speed" }
        SettingToggle {
            label: qsTr("Natural scrolling")
            description: qsTr("Content moves with your fingers, as on a phone")
            checked: page.flag("mouse/naturalScroll", false)
            onToggled: checked => FreesbeeSettings.setValue("mouse/naturalScroll", checked, false)
        }
        SettingToggle {
            label: qsTr("Left-handed")
            description: qsTr("Swap the left and right buttons")
            checked: page.flag("mouse/leftHanded", false)
            onToggled: checked => FreesbeeSettings.setValue("mouse/leftHanded", checked, false)
        }
    }

    SettingsGroup {
        heading: qsTr("Touchpad")

        SpeedRow { key: "touchpad/speed" }
        SettingToggle {
            label: qsTr("Natural scrolling")
            description: qsTr("Content moves with your fingers, as on a phone")
            checked: page.flag("touchpad/naturalScroll", false)
            onToggled: checked => FreesbeeSettings.setValue("touchpad/naturalScroll", checked, false)
        }
        SettingToggle {
            label: qsTr("Tap to click")
            checked: page.flag("touchpad/tap", true)
            onToggled: checked => FreesbeeSettings.setValue("touchpad/tap", checked, true)
        }
        SettingToggle {
            label: qsTr("Ignore while typing")
            description: qsTr("So a palm on the touchpad does not move the pointer")
            checked: page.flag("touchpad/disableWhileTyping", true)
            onToggled: checked => FreesbeeSettings.setValue("touchpad/disableWhileTyping", checked, true)
        }
        SettingRow {
            id: clickRow

            readonly property var choices: [
                { value: "", label: qsTr("Touchpad's default") },
                { value: "clickfinger", label: qsTr("Click with two fingers") },
                { value: "buttonAreas", label: qsTr("Click the bottom-right corner") }
            ]
            readonly property int selectedIndex: choices.findIndex(c => c.value === page.flag("touchpad/clickMethod", ""))
            onSelectedIndexChanged: if (click.currentIndex !== selectedIndex) click.currentIndex = selectedIndex

            label: qsTr("Secondary click")

            Dropdown {
                id: click
                width: 240
                anchors.verticalCenter: parent.verticalCenter
                model: clickRow.choices
                currentIndex: clickRow.selectedIndex
                onCurrentIndexChanged: if (currentIndex >= 0 && currentIndex !== clickRow.selectedIndex)
                                           FreesbeeSettings.setValue("touchpad/clickMethod", clickRow.choices[currentIndex].value, "")
            }
        }
    }
}
