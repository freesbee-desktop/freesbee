pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// Wi-Fi: on or off, the network in use, the saved ("known") networks and
// the others in range. Everything goes through the system helper, which
// edits wpa_supplicant.conf; choosing a network asks for no password of the
// user's own (the helper only lets in its group), only the network's.
//
// While the page is open it asks the helper for the state every 3 seconds
// and scans every 15.
SettingsPage {
    id: page

    title: qsTr("Wi-Fi")

    // wifi.status: { interface, enabled, ssid, name, state, address, saved }
    property var status: ({})
    // wifi.networks: [{ ssid, name, signal, secure, supported }]
    property var networks: []
    property bool scanning: false
    property bool loaded: false
    // The network being joined (hex), and since when.
    property string joining: ""
    property string joiningName: ""
    property double joiningSince: 0
    property string error: ""
    // Why wifi.status failed ("" when it answered).
    property string statusError: ""

    readonly property bool hasDevice: (status.interface ?? "") !== ""
    readonly property bool wifiOn: status.enabled === true
    readonly property var saved: status.saved ?? []
    readonly property var savedIds: saved.map(n => n.ssid)
    readonly property var knownInRange: networks.filter(n => savedIds.indexOf(n.ssid) >= 0 && n.ssid !== status.ssid)
    readonly property var knownAway: saved.filter(n => !networks.some(m => m.ssid === n.ssid) && n.ssid !== status.ssid)
    readonly property var others: networks.filter(n => savedIds.indexOf(n.ssid) < 0)
    readonly property var current: networks.find(n => n.ssid === status.ssid)
                                   ?? { ssid: status.ssid, name: status.name, signal: 3, secure: true }

    function refresh() { SystemHelper.query("wifi.status") }
    function scan() {
        if (!page.hasDevice || !page.wifiOn)
            return
        page.scanning = true
        SystemHelper.query("wifi.scan")
        results.restart()
    }

    function choose(network) {
        page.error = ""
        if (page.savedIds.indexOf(network.ssid) >= 0 || !network.secure)
            page.join(network.ssid, network.name, "", !network.secure)
        else
            joinSheet.ask(network.ssid, network.name)
    }

    function join(ssid, name, password, open) {
        page.joining = ssid
        page.joiningName = name
        page.joiningSince = Date.now()
        const args = { ssid: ssid }
        if (password !== "")
            args.password = password
        if (open)
            args.open = true
        SystemHelper.run("wifi.join", args)
    }

    Connections {
        target: SystemHelper
        function onFinished(op, ok, error, data) {
            if (op === "wifi.status") {
                page.statusError = ok ? "" : error
                if (ok)
                    page.status = data
                page.loaded = true
                if (page.joining !== "") {
                    if (page.status.ssid === page.joining) {
                        page.joining = ""
                    } else if (Date.now() - page.joiningSince > 25000) {
                        page.error = qsTr("Could not join “%1”. Check the password, or move closer to the network.").arg(page.joiningName)
                        page.joining = ""
                    }
                }
            } else if (op === "wifi.networks") {
                page.scanning = false
                if (ok)
                    page.networks = data.networks
            } else if (op === "wifi.join" || op === "wifi.forget" || op === "wifi.power") {
                if (!ok) {
                    page.error = error
                    page.joining = ""
                }
                page.refresh()
                if (op === "wifi.power" && ok)
                    Qt.callLater(page.scan)
            }
        }
        function onAvailableChanged() { page.refresh() }
    }

    Timer {
        interval: 3000
        running: SystemHelper.available
        repeat: true
        triggeredOnStart: true
        onTriggered: page.refresh()
    }
    Timer {
        interval: 15000
        running: SystemHelper.available && page.hasDevice && page.wifiOn
        repeat: true
        triggeredOnStart: true
        onTriggered: page.scan()
    }
    // Scan results are ready a few seconds after the scan starts.
    Timer {
        id: results
        interval: 3000
        onTriggered: SystemHelper.query("wifi.networks")
    }

    // ---------------------------------------------------------- Not here
    SettingsGroup {
        visible: !SystemHelper.available || (page.loaded && !page.hasDevice)
        note: !SystemHelper.available
              ? qsTr("Wi-Fi is set up through the system helper, which is not running. As root: sysrc freesbee_helperd_enable=YES && service freesbee_helperd start")
              : page.statusError === "unknown operation"
              ? qsTr("The system helper running is older than Settings. As root: service freesbee_helperd restart")
              : page.statusError !== ""
              ? qsTr("The system helper could not read the Wi-Fi state: %1").arg(page.statusError)
              : qsTr("This computer has no Wi-Fi interface (wlan0). If it has a Wi-Fi card, create one in /etc/rc.conf (wlans_<card>=\"wlan0\") and restart.")

        SettingRow {
            label: qsTr("Wi-Fi")
            description: !SystemHelper.available ? qsTr("Not available")
                       : page.statusError !== "" ? qsTr("Could not be read") : qsTr("No Wi-Fi device")
        }
    }

    // ---------------------------------------------------------- Status
    SettingsGroup {
        visible: SystemHelper.available && page.hasDevice

        SettingToggle {
            label: qsTr("Wi-Fi")
            checked: page.wifiOn
            onToggled: checked => SystemHelper.run("wifi.power", { enabled: checked })
        }
        NetworkRow {
            visible: page.wifiOn && (page.status.ssid ?? "") !== ""
            name: page.status.name ?? ""
            signal: page.current.signal
            secure: page.current.secure
            status: (page.status.address ?? "") !== "" ? qsTr("Connected") + " · " + page.status.address
                                                      : qsTr("Connected, no IP address")
            forgettable: true
            onForgetClicked: SystemHelper.run("wifi.forget", { ssid: page.status.ssid })
        }
        NetworkRow {
            visible: page.joining !== "" && page.joining !== page.status.ssid
            name: page.joiningName
            signal: 3
            busy: true
            status: qsTr("Joining…")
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

    // ---------------------------------------------------------- Known
    SettingsGroup {
        visible: SystemHelper.available && page.wifiOn && (page.knownInRange.length + page.knownAway.length) > 0
        heading: qsTr("Known Networks")

        Repeater {
            model: page.knownInRange
            NetworkRow {
                required property var modelData
                name: modelData.name
                signal: modelData.signal
                secure: modelData.secure
                busy: page.joining === modelData.ssid
                forgettable: true
                onClicked: page.choose(modelData)
                onForgetClicked: SystemHelper.run("wifi.forget", { ssid: modelData.ssid })
            }
        }
        Repeater {
            model: page.knownAway
            NetworkRow {
                required property var modelData
                name: modelData.name
                signal: -1
                status: qsTr("Not in range")
                forgettable: true
                onForgetClicked: SystemHelper.run("wifi.forget", { ssid: modelData.ssid })
            }
        }
    }

    // ---------------------------------------------------------- Others
    SettingsGroup {
        visible: SystemHelper.available && page.wifiOn && page.hasDevice
        heading: page.scanning && page.others.length === 0 ? qsTr("Other Networks — searching…") : qsTr("Other Networks")
        note: page.others.some(n => !n.supported) ? qsTr("Networks that ask for a user name (enterprise, such as eduroam) cannot be joined from here yet.") : ""

        Repeater {
            model: page.others
            NetworkRow {
                required property var modelData
                name: modelData.name
                signal: modelData.signal
                secure: modelData.secure
                supported: modelData.supported
                busy: page.joining === modelData.ssid
                onClicked: page.choose(modelData)
            }
        }
        SettingRow {
            visible: page.others.length === 0
            label: page.scanning ? qsTr("Searching…") : qsTr("No other networks found")
        }
    }

    JoinSheet {
        id: joinSheet
        onJoin: (ssid, password) => page.join(ssid, joinSheet.name, password, false)
    }
}
