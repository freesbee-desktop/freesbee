pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings

// Energy: the battery, the screen's brightness, and what happens when nobody
// uses the computer: the screen turns off (locked first), later it suspends.
// Times are saved in settings.ini (keys and defaults in common/power) and the
// shell acts on them at once.
SettingsPage {
    id: page

    title: qsTr("Energy")

    readonly property bool hasBattery: Energy.battery >= 0

    // Reading revision makes a binding that calls this follow the file.
    function minutes(key, fallback) {
        return FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value(key, fallback) : fallback
    }

    function duration(total) {
        const h = Math.floor(total / 60)
        const m = total % 60
        if (h === 0)
            return qsTr("%1 min").arg(m)
        return m === 0 ? qsTr("%1 h").arg(h) : qsTr("%1 h %2 min").arg(h).arg(m)
    }

    function choices(values) {
        return values.map(v => ({ value: String(v), label: v === 0 ? qsTr("Never") : page.duration(v) }))
    }

    readonly property var displayChoices: choices([1, 2, 5, 10, 15, 30, 60, 0])
    readonly property var suspendChoices: choices([5, 10, 15, 30, 60, 120, 0])

    // One set of idle times: on battery or plugged in.
    component IdleGroup: SettingsGroup {
        id: group

        property string displayKey: ""
        property int displayDefault: 0
        property string suspendKey: ""
        property int suspendDefault: 0

        ChoiceRow {
            label: qsTr("Turn the screen off after")
            choices: page.displayChoices
            current: String(page.minutes(group.displayKey, group.displayDefault))
            onChosen: value => FreesbeeSettings.setValue(group.displayKey, parseInt(value), group.displayDefault)
        }
        ChoiceRow {
            visible: Energy.canSuspend
            label: qsTr("Suspend after")
            description: qsTr("Without input for this long")
            choices: page.suspendChoices
            current: String(page.minutes(group.suspendKey, group.suspendDefault))
            onChosen: value => FreesbeeSettings.setValue(group.suspendKey, parseInt(value), group.suspendDefault)
        }
    }

    SettingsGroup {
        visible: page.hasBattery
        heading: qsTr("Battery")

        SettingRow {
            label: qsTr("Charge")
            value: Energy.charging ? qsTr("%1% · Charging").arg(Energy.battery)
                 : Energy.onAC ? qsTr("%1% · Plugged in").arg(Energy.battery)
                 : Energy.minutesLeft > 0 ? qsTr("%1% · %2 left").arg(Energy.battery).arg(page.duration(Energy.minutesLeft))
                 : qsTr("%1%").arg(Energy.battery)
        }
        SettingRow {
            visible: Energy.health >= 0
            label: qsTr("Maximum capacity")
            description: qsTr("Against the battery's capacity when new")
            value: qsTr("%1%").arg(Energy.health)
        }
    }

    SettingsGroup {
        heading: qsTr("Screen")
        note: Energy.brightness < 0
              ? qsTr("The brightness can be changed with a backlight device and the video group (pw groupmod video -m $USER).")
              : ""

        SettingRow {
            label: qsTr("Brightness")
            description: Energy.brightness < 0 ? qsTr("Not available") : ""

            Slider {
                id: brightness
                visible: Energy.brightness >= 0
                width: 220
                anchors.verticalCenter: parent.verticalCenter
                from: 5
                to: 100
                stepSize: 1
                value: Math.max(5, Energy.brightness)
                onMoved: Energy.setBrightness(Math.round(value))
                Accessible.name: qsTr("Brightness")
            }
        }
        SettingToggle {
            label: qsTr("Lock when the screen turns off")
            description: qsTr("Asks for your password to come back")
            checked: FreesbeeSettings.revision >= 0 && FreesbeeSettings.value("power/lockOnDisplayOff", Energy.lockOnDisplayOff)
            onToggled: checked => FreesbeeSettings.setValue("power/lockOnDisplayOff", checked, Energy.lockOnDisplayOff)
        }
    }

    IdleGroup {
        visible: page.hasBattery
        heading: qsTr("On battery")
        displayKey: "power/displayOffBattery"
        displayDefault: Energy.displayOffBattery
        suspendKey: "power/suspendBattery"
        suspendDefault: Energy.suspendBattery
    }

    IdleGroup {
        heading: page.hasBattery ? qsTr("Plugged in") : qsTr("When inactive")
        note: Energy.canSuspend
              ? qsTr("A playing video keeps the screen on.")
              : qsTr("A playing video keeps the screen on. To suspend, join the operator group (pw groupmod operator -m $USER).")
        displayKey: "power/displayOffAC"
        displayDefault: Energy.displayOffAC
        suspendKey: "power/suspendAC"
        suspendDefault: Energy.suspendAC
    }
}
