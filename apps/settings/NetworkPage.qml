pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// Network: the computer's cable (Ethernet) ports, one group each, with what
// the cable gives (address, router, DNS) and whether the port asks the router
// for an address (DHCP). Reading needs no helper; turning DHCP on or off goes
// through it (ethernet.dhcp) and asks for the user's password. Wi-Fi has its
// own page.
//
// While the page is open it reads the ports again every 3 seconds, so
// plugging the cable in or out shows up.
SettingsPage {
    id: page

    title: qsTr("Network")

    property string error: ""
    // The port being changed.
    property string changing: ""

    function speed(mbps) {
        if (mbps <= 0)
            return ""
        return mbps >= 1000 ? qsTr("%1 Gbit/s").arg(Number(mbps / 1000).toLocaleString(Qt.locale(), "f", mbps % 1000 === 0 ? 0 : 1))
                            : qsTr("%1 Mbit/s").arg(mbps)
    }

    function status(port) {
        if (!port.plugged)
            return port.up ? qsTr("No cable") : qsTr("Not connected")
        if (port.ipv4 !== "")
            return qsTr("Connected") + " · " + port.ipv4
        if (port.ipv6.length > 0)
            return qsTr("Connected") + " · " + port.ipv6[0]
        return qsTr("Cable connected, no IP address")
    }

    Connections {
        target: SystemHelper
        function onFinished(op, ok, error) {
            if (op !== "ethernet.dhcp")
                return
            page.error = ok || error === qsTr("Cancelled.") ? "" : error
            page.changing = ""
            SettingsNetwork.refresh()
        }
    }

    Timer {
        interval: 3000
        running: true
        repeat: true
        onTriggered: SettingsNetwork.refresh()
    }

    // ---------------------------------------------------------- Not here
    SettingsGroup {
        visible: SettingsNetwork.loaded && SettingsNetwork.ports.length === 0
        note: qsTr("Wi-Fi is on its own page. A USB network adapter, or a phone shared over USB, shows up here when plugged in.")

        SettingRow {
            label: qsTr("Ethernet")
            description: qsTr("This computer has no cable port")
        }
    }

    // ---------------------------------------------------------- Ports
    Repeater {
        model: SettingsNetwork.ports

        SettingsGroup {
            id: group

            required property var modelData
            readonly property bool usb: modelData.name.startsWith("ue")
            readonly property bool router: SettingsNetwork.gatewayInterface === modelData.name
            readonly property bool manual: !modelData.dhcp && modelData.config !== ""

            heading: SettingsNetwork.ports.length > 1
                     ? (usb ? qsTr("USB Ethernet (%1)") : qsTr("Ethernet (%1)")).arg(modelData.name)
                     : ""
            note: !SystemHelper.available
                  ? qsTr("Changing this is done by the system helper, which is not running. As root: sysrc freesbee_helperd_enable=YES && service freesbee_helperd start")
                  : group.manual
                  ? qsTr("This port has an address set by hand in /etc/rc.conf (%1). Turning on automatic address replaces it.").arg(modelData.config)
                  : qsTr("Changing this asks for your password.")

            SettingRow {
                label: group.usb ? qsTr("USB Ethernet") : qsTr("Ethernet")
                description: page.changing === group.modelData.name ? qsTr("Changing…") : page.status(group.modelData)
                value: group.modelData.plugged ? page.speed(group.modelData.speedMbps) : ""
            }
            SettingToggle {
                label: qsTr("Get an address automatically")
                description: qsTr("Asks the router for one when the cable is plugged in (DHCP).")
                enabled: SystemHelper.available && !SystemHelper.busy && page.changing === ""
                checked: group.modelData.dhcp
                onToggled: checked => {
                    page.error = ""
                    page.changing = group.modelData.name
                    SystemHelper.run("ethernet.dhcp", { interface: group.modelData.name, enabled: checked })
                }
            }
            SettingRow {
                visible: group.router && SettingsNetwork.gateway !== ""
                label: qsTr("Router")
                value: SettingsNetwork.gateway
            }
            SettingRow {
                visible: group.router && SettingsNetwork.dns.length > 0
                label: qsTr("DNS servers")
                value: SettingsNetwork.dns.join("\n")
            }
            SettingRow {
                visible: group.modelData.ipv6.length > 0
                label: qsTr("IPv6 address")
                value: group.modelData.ipv6.join("\n")
            }
            SettingRow {
                visible: group.modelData.mac !== ""
                label: qsTr("Hardware address")
                value: group.modelData.mac
            }
        }
    }

    Text {
        visible: page.error !== ""
        width: parent.width
        text: page.error
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: Theme.error
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
    }

    AuthSheet {}
}
