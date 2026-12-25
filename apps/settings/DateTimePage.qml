import QtQuick
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// Date & Time: the time zone and automatic time (ntpd). Both are system
// settings: they go through the system helper, which asks for the password.
SettingsPage {
    id: page

    title: qsTr("Date & Time")

    property string error: ""
    property date now: new Date()

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: page.now = new Date()
    }

    Connections {
        target: SystemHelper
        function onFinished(op, ok, error) {
            if (op !== "timezone.set" && op !== "ntp.set")
                return
            page.error = ok || error === qsTr("Cancelled.") ? "" : error
            DateTimeSettings.refresh()
        }
    }

    SettingsGroup {
        note: SystemHelper.available
              ? qsTr("Changing these asks for your password.")
              : qsTr("These are set by the system helper, which is not running. As root: sysrc freesbee_helperd_enable=YES && service freesbee_helperd start")

        SettingRow {
            label: qsTr("Date and time")
            value: page.now.toLocaleDateString(Qt.locale(), Locale.LongFormat) + "  " + page.now.toLocaleTimeString(Qt.locale(), Locale.ShortFormat)
        }
        SettingToggle {
            label: qsTr("Set time automatically")
            description: qsTr("Keeps the clock right over the internet (ntpd).")
            enabled: SystemHelper.available && !SystemHelper.busy
            checked: DateTimeSettings.automatic
            onToggled: checked => SystemHelper.run("ntp.set", { enabled: checked })
        }
        SettingRow {
            label: qsTr("Time zone")
            description: DateTimeSettings.zoneLabel || qsTr("Not set")

            Button {
                text: qsTr("Change…")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                enabled: SystemHelper.available && !SystemHelper.busy
                onClicked: zonePicker.open()
            }
        }
    }

    Text {
        visible: page.error !== ""
        width: parent.width
        text: page.error
        wrapMode: Text.Wrap
        color: Theme.error
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
    }

    ZonePicker {
        id: zonePicker
        onPicked: zone => {
            if (zone !== DateTimeSettings.zone)
                SystemHelper.run("timezone.set", { zone: zone })
        }
    }

    AuthSheet {}
}
