pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Settings
import Freesbee.Helper

// Updates: FreeBSD itself (pkgbase) and the installed packages, both through
// pkg, by the system helper. Before installing, the helper keeps a boot
// environment of the system as it was (the last three are kept), and this
// page can boot back into one. The shell looks once a day on its own; the
// number found is kept in settings.ini (updates/available) for quick settings.
SettingsPage {
    id: page

    title: qsTr("Updates")

    property bool checking: false
    property var plan: null              // { packages, download, restart }
    property string checkError: ""
    property bool installing: false
    property var log: []
    property string installError: ""
    property var installed: null         // { bootEnvironment, restart }
    property bool showAll: false

    property var bootEnvironments: []
    property bool beAvailable: true
    property bool beLoaded: false
    property int keep: 3
    property string beError: ""

    readonly property var packages: plan ? plan.packages : []
    readonly property int shownCount: showAll ? packages.length : Math.min(packages.length, 8)
    // Reading revision makes the binding follow the file.
    readonly property string lastCheck: FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value("updates/lastCheck", "") : ""

    function check() {
        if (checking || installing)
            return
        checking = true
        checkError = ""
        SystemHelper.query("updates.check")
    }

    function install() {
        installing = true
        installError = ""
        installed = null
        log = []
        Installs.start()
    }

    function describe(p) {
        switch (p.action) {
        case "install": return qsTr("New · %1").arg(p.to)
        case "remove": return qsTr("Removed")
        case "reinstall": return qsTr("Reinstalled · %1").arg(p.to)
        default: return p.from + " → " + p.to
        }
    }

    function when(iso) {
        if (iso === "")
            return qsTr("Never")
        const d = new Date(iso)
        const today = new Date()
        if (d.toDateString() === today.toDateString())
            return qsTr("Today at %1").arg(d.toLocaleTimeString(Qt.locale(), Locale.ShortFormat))
        return d.toLocaleString(Qt.locale(), Locale.ShortFormat)
    }

    Component.onCompleted: {
        // Back to this page during an install: it is still going.
        installing = Installs.installing
        SystemHelper.query("be.list")
        if (!installing)
            check()
    }

    Connections {
        target: SystemHelper
        function onProgress(op, line) {
            if (op !== "updates.install")
                return
            const lines = page.log.concat([line])
            page.log = lines.length > 200 ? lines.slice(lines.length - 200) : lines
        }
        function onFinished(op, ok, error, data) {
            switch (op) {
            case "updates.check":
                page.checking = false
                if (!ok) {
                    page.checkError = error
                    break
                }
                page.plan = data
                FreesbeeSettings.setValue("updates/available", data.packages.length, 0)
                FreesbeeSettings.setValue("updates/lastCheck", new Date().toISOString(), "")
                break
            case "updates.install":
                page.installing = false
                if (!ok) {
                    page.installError = error === qsTr("Cancelled.") ? "" : error
                    break
                }
                page.installed = data
                page.plan = null
                FreesbeeSettings.setValue("updates/available", 0, 0)
                FreesbeeSettings.setValue("updates/lastCheck", new Date().toISOString(), "")
                SystemHelper.query("be.list")
                break
            case "be.list":
                page.beLoaded = true
                page.beAvailable = ok && data.available
                page.bootEnvironments = ok ? data.bootEnvironments : []
                page.keep = ok ? data.keep : 3
                break
            case "be.activate":
                page.beError = ok || error === qsTr("Cancelled.") ? "" : error
                SystemHelper.query("be.list")
                break
            }
        }
    }

    // ------------------------------------------------------------ Status
    SettingsGroup {
        note: !SystemHelper.available
              ? qsTr("Updates go through the system helper, which is not running. As root: sysrc freesbee_helperd_enable=YES && service freesbee_helperd start")
              : ""

        SettingRow {
            label: SettingsSystem.osName
            description: page.checking ? qsTr("Looking for updates…")
                       : page.checkError === "unknown operation"
                         ? qsTr("The system helper running is older than Settings. As root: service freesbee_helperd restart")
                       : page.checkError !== "" ? qsTr("Could not look for updates: %1").arg(page.checkError)
                       : page.installing ? qsTr("Installing…")
                       : page.packages.length > 0 ? (page.packages.length === 1 ? qsTr("1 update available")
                                                                                : qsTr("%1 updates available").arg(page.packages.length))
                       : page.plan ? qsTr("Up to date")
                       : ""

            Spinner {
                visible: page.checking || page.installing
                anchors.verticalCenter: parent.verticalCenter
                size: 16
            }
            Button {
                text: qsTr("Check Now")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                enabled: SystemHelper.available && !page.checking && !page.installing
                onClicked: page.check()
            }
        }
        SettingRow {
            label: qsTr("Last checked")
            value: page.when(page.lastCheck)
        }
        SettingToggle {
            label: qsTr("Check automatically")
            description: qsTr("Once a day. Nothing is installed without you.")
            checked: FreesbeeSettings.revision >= 0 && FreesbeeSettings.value("updates/automatic", true)
            onToggled: checked => FreesbeeSettings.setValue("updates/automatic", checked, true)
        }
    }

    // ------------------------------------------------------------ Done
    SettingsGroup {
        visible: page.installed !== null
        heading: qsTr("Updated")
        note: page.installed && page.installed.bootEnvironment !== ""
              ? qsTr("The system as it was before is kept as %1: boot into it below if something went wrong.").arg(page.installed.bootEnvironment)
              : ""

        SettingRow {
            label: page.installed && page.installed.restart ? qsTr("Restart to finish") : qsTr("Everything is up to date")
            description: page.installed && page.installed.restart
                         ? qsTr("FreeBSD itself was updated; the new version runs after a restart.") : ""

            Button {
                visible: page.installed !== null && page.installed.restart && SettingsSystem.canRestart()
                text: qsTr("Restart Now")
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                onClicked: SettingsSystem.restart()
            }
        }
    }

    // ------------------------------------------------------------ Available
    SettingsGroup {
        visible: page.packages.length > 0 || page.installing || page.installError !== ""
        heading: page.installing ? qsTr("Installing") : qsTr("Available")
        note: page.installing ? ""
            : !page.beLoaded ? ""
            : page.beAvailable
              ? qsTr("Before installing, a copy of the system is kept as a boot environment, so the update can be undone.")
              : qsTr("This system has no boot environments (they need ZFS): an update cannot be undone. Installing still works.")

        Repeater {
            model: page.installing ? [] : page.packages.slice(0, page.shownCount)

            SettingRow {
                required property var modelData
                label: modelData.name
                description: modelData.base ? qsTr("FreeBSD") : ""
                value: page.describe(modelData)
            }
        }
        SettingRow {
            visible: !page.installing && page.packages.length > page.shownCount
            label: qsTr("%1 more").arg(page.packages.length - page.shownCount)

            Button {
                text: qsTr("Show All")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                onClicked: page.showAll = true
            }
        }

        // pkg's output while it runs.
        Item {
            visible: page.installing || (page.installError !== "" && page.log.length > 0)
            width: parent.width
            height: 180

            Rectangle {
                anchors.fill: parent
                anchors.margins: Theme.sp3
                radius: Theme.radiusSm
                color: Theme.surfaceVariant

                ListView {
                    id: logView
                    anchors.fill: parent
                    anchors.margins: Theme.sp2
                    clip: true
                    model: page.log
                    onCountChanged: positionViewAtEnd()
                    delegate: Text {
                        required property string modelData
                        width: logView.width
                        text: modelData
                        elide: Text.ElideRight
                        color: Theme.textSecondary
                        font.family: Theme.fontFamilyMono
                        font.pixelSize: Theme.textXs
                    }
                }
            }
        }

        SettingRow {
            visible: !page.installing
            label: page.plan && page.plan.download !== "" ? qsTr("%1 to download").arg(page.plan.download) : ""
            description: page.installError !== "" ? qsTr("The update failed: %1").arg(page.installError)
                       : page.plan && page.plan.restart ? qsTr("FreeBSD itself is updated: restart afterwards.")
                       : ""

            Button {
                text: page.installError !== "" ? qsTr("Try Again") : qsTr("Install")
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                enabled: SystemHelper.available && !page.checking && page.packages.length > 0
                onClicked: page.install()
            }
        }
    }

    // ------------------------------------------------------------ Boot environments
    SettingsGroup {
        visible: page.beLoaded && page.beAvailable
        heading: qsTr("Boot Environments")
        note: (page.beError !== "" ? page.beError + "\n" : "")
              + qsTr("Copies of the system, kept before each update (the last %1). The chosen one starts at the next boot; the others stay as they were.").arg(page.keep)

        Repeater {
            model: page.bootEnvironments

            SettingRow {
                id: beRow
                required property var modelData
                label: modelData.name
                description: [modelData.now ? qsTr("Running now") : "",
                              modelData.next ? qsTr("Starts at next boot") : "",
                              modelData.created].filter(s => s !== "").join(" · ")

                Button {
                    visible: !beRow.modelData.next
                    text: qsTr("Use at Next Boot")
                    variant: Button.Variant.Outlined
                    size: Button.Size.Sm
                    anchors.verticalCenter: parent.verticalCenter
                    enabled: SystemHelper.available && !SystemHelper.busy && !page.installing
                    onClicked: SystemHelper.run("be.activate", { name: beRow.modelData.name })
                }
            }
        }
    }

    AuthSheet {}
}
