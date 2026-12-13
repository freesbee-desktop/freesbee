import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// Quick settings: opens under the status icons of the top bar.
// TODO: wire the toggles and sliders to the system (network, bluetooth,
// backlight via backlight(8), mixer(8) volume) and open it in a layer-shell popup.
Rectangle {
    id: root

    property bool wifi: true
    property string wifiNetwork: ""
    property bool bluetooth: false
    property bool doNotDisturb: false
    property real brightness: 70
    property real volume: 45
    property int battery: -1          // percent; -1 hides the battery row
    property bool charging: false
    property int updates: 0           // pending updates; 0 hides the card
    property string userName: ""

    signal openSettings()
    signal openUpdates()
    signal lock()
    signal powerOff()

    width: 340
    implicitHeight: layout.implicitHeight + 32
    radius: 14
    color: Theme.surface
    border.color: "#0E1A27"
    border.width: 1

    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Quick settings")

    ColumnLayout {
        id: layout

        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            rowSpacing: 10
            columnSpacing: 10

            QuickToggle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.wifiHigh
                name: qsTr("Wi-Fi")
                onText: root.wifiNetwork !== "" ? root.wifiNetwork : qsTr("On")
                checked: root.wifi
                onToggled: root.wifi = checked
            }

            QuickToggle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.bluetooth
                name: qsTr("Bluetooth")
                checked: root.bluetooth
                onToggled: root.bluetooth = checked
            }

            QuickToggle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.bellSlash
                name: qsTr("Do Not Disturb")
                checked: root.doNotDisturb
                onToggled: root.doNotDisturb = checked
            }

            QuickToggle {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                icon: Icons.moon
                name: qsTr("Dark Mode")
                checked: Theme.dark
                onToggled: Theme.dark = checked
            }
        }

        Slider {
            Layout.fillWidth: true
            label: qsTr("Brightness")
            from: 0
            to: 100
            value: root.brightness
            onValueChanged: root.brightness = value
        }

        Slider {
            Layout.fillWidth: true
            label: qsTr("Volume")
            from: 0
            to: 100
            value: root.volume
            onValueChanged: root.volume = value
        }

        ProgressBar {
            Layout.fillWidth: true
            visible: root.battery >= 0
            label: root.charging ? qsTr("Battery · charging") : qsTr("Battery")
            showValue: true
            value: root.battery / 100
            colorScheme: root.battery <= 15 ? ProgressBar.Color.Error : ProgressBar.Color.Success
        }

        // Pending updates
        Rectangle {
            Layout.fillWidth: true
            visible: root.updates > 0
            implicitHeight: updatesRow.implicitHeight + 24
            radius: 12
            color: Theme.surfaceVariant

            RowLayout {
                id: updatesRow

                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                spacing: 12

                Rectangle {
                    implicitWidth: 34
                    implicitHeight: 34
                    radius: 9
                    color: "#B86E08"

                    Icon {
                        anchors.centerIn: parent
                        name: Icons.downloadSimple
                        size: 18
                        color: "#FFFFFF"
                    }
                }

                Text {
                    Layout.fillWidth: true
                    // Plain English plurals until the English .ts file exists (qsTr's %n
                    // only picks a plural form from a loaded translation).
                    text: root.updates === 1 ? qsTr("1 update available")
                                             : qsTr("%1 updates available").arg(root.updates)
                    elide: Text.ElideRight
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }

                Button {
                    text: qsTr("Open")
                    size: Button.Size.Sm
                    variant: Button.Variant.Tonal
                    onClicked: root.openUpdates()
                }
            }
        }

        // User and session
        Divider { Layout.fillWidth: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Avatar {
                name: root.userName
                size: Avatar.Size.Sm
            }

            Text {
                Layout.fillWidth: true
                text: root.userName
                elide: Text.ElideRight
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            Button {
                iconName: Icons.gear
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Settings")
                onClicked: root.openSettings()
            }

            Button {
                iconName: Icons.lock
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Lock")
                onClicked: root.lock()
            }

            Button {
                iconName: Icons.power
                iconOnly: true
                variant: Button.Variant.Neutral
                radius: Theme.radiusMd
                Accessible.name: qsTr("Power off")
                onClicked: root.powerOff()
            }
        }
    }
}
