pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Helper
import Freesbee.Packages

// Packages: software from the FreeBSD repository. Discover shows apps
// Freesbee picked, search covers every package, Installed lists what is on
// the computer. Installing and removing ask pkg what would change first,
// then go through the system helper with the user's password. Updates stay
// in Settings.
Item {
    id: root

    signal closeRequested()

    property string section: Packages.startPage === "installed" ? "installed" : "discover"
    property var info: null                     // the package page open, or null
    property bool appsOnly: true                // Installed: apps or all packages

    readonly property string query: search.text.trim()
    readonly property int updates: FreesbeeSettings.revision >= 0 ? FreesbeeSettings.value("updates/available", 0) : 0

    // The install or removal in progress (one at a time).
    QtObject {
        id: operation
        property string name: ""
        property string title: ""
        property string action: ""
        // "", planning, confirm, running, done, failed
        property string state: ""
        property var log: []
        property string message: ""
    }

    function showPackage(name) {
        const details = Packages.details(name)
        if (details.name !== undefined)
            info = details
    }
    function showSection(name) {
        info = null
        section = name
        search.text = ""
    }
    function focusSearch() {
        search.forceActiveFocus()
        search.selectAll()
    }

    function request(action, entry) {
        if (operation.state === "planning" || operation.state === "running")
            return
        showPackage(entry.name)
        operation.name = entry.name
        operation.title = entry.title
        operation.action = action
        operation.state = "planning"
        operation.log = []
        operation.message = ""
        SystemHelper.query("packages.plan", { action: action, names: [entry.name] })
    }

    // A package named on the command line opens once the catalog is read.
    property string pendingPackage: Packages.startPage !== "discover" && Packages.startPage !== "installed"
                                    ? Packages.startPage : ""

    Connections {
        target: SystemHelper
        function onProgress(op, line) {
            if (op === "packages.install" || op === "packages.remove")
                operation.log = operation.log.concat([line])
        }
        function onFinished(op, ok, error, data) {
            if (op === "packages.plan") {
                if (operation.state !== "planning")
                    return
                if (!ok) {
                    operation.state = "failed"
                    operation.message = error === "unknown operation"
                        ? qsTr("The system helper running is older than Packages. As root: service freesbee_helperd restart")
                        : qsTr("Could not work out what would change: %1").arg(error)
                    return
                }
                operation.state = "confirm"
                confirm.action = operation.action
                confirm.title = operation.title
                confirm.plan = Object.assign({ asked: operation.name }, data)
                confirm.open()
            } else if (op === "packages.install" || op === "packages.remove") {
                const install = op === "packages.install"
                if (ok && !data.refused) {
                    operation.state = "done"
                    operation.message = install ? qsTr("%1 is installed.").arg(operation.title)
                        : data.bootEnvironment ? qsTr("%1 was removed. The system as it was is saved as %2, in Settings → Updates.").arg(operation.title).arg(data.bootEnvironment)
                        : qsTr("%1 was removed.").arg(operation.title)
                } else {
                    operation.state = "failed"
                    operation.message = (install ? qsTr("Could not install %1: %2") : qsTr("Could not remove %1: %2"))
                                        .arg(operation.title).arg(data.refused || error)
                }
                Packages.reload()
            } else if (op === "packages.refresh") {
                Packages.reload()
            }
        }
    }
    // Opened again: the section or package asked for, in this window.
    Connections {
        target: AppInstance
        function onOpened(request) {
            const page = request[0] ?? ""
            if (page === "discover" || page === "installed")
                root.showSection(page)
            else if (page !== "" && Packages.loading)
                root.pendingPackage = page
            else if (page !== "")
                root.showPackage(page)
        }
    }
    // After a reload the page shows the package as it is now.
    Connections {
        target: Packages
        function onLoaded() {
            if (root.pendingPackage !== "") {
                root.showPackage(root.pendingPackage)
                root.pendingPackage = ""
            } else if (root.info) {
                root.showPackage(root.info.name)
            }
        }
    }

    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: () => root.closeRequested() }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Search"), shortcut: "Ctrl+F", action: () => root.focusSearch() }
        ]},
        { label: qsTr("View"), items: [
            { label: qsTr("Discover"),  shortcut: "Ctrl+1", action: () => root.showSection("discover") },
            { label: qsTr("Installed"), shortcut: "Ctrl+2", action: () => root.showSection("installed") },
            { separator: true },
            { label: qsTr("Reload"),    shortcut: "Ctrl+R", action: () => Packages.reload() }
        ]}
    ]

    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeRequested() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+F"; onActivated: root.focusSearch() }
    Shortcut { sequence: "Ctrl+1"; onActivated: root.showSection("discover") }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.showSection("installed") }
    Shortcut { sequence: "Ctrl+R"; onActivated: Packages.reload() }
    Shortcut { sequences: ["Alt+Left", "Escape"]; enabled: root.info !== null; onActivated: root.info = null }

    // --------------------------------------------------------------- Sidebar
    component SidebarItem: Rectangle {
        id: item

        property string label: ""
        property string glyph: ""
        property string badge: ""
        property bool selected: false
        signal clicked()

        width: parent ? parent.width : 0
        height: 30
        radius: Theme.radiusSm
        color: selected ? Qt.rgba(Qt.color(Theme.primary).r, Qt.color(Theme.primary).g, Qt.color(Theme.primary).b, 0.14)
             : hover.hovered ? Theme.hover : "transparent"

        Accessible.role: Accessible.Button
        Accessible.name: label

        Row {
            anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
            spacing: Theme.sp2

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: item.glyph
                size: FreesbeeTheme.iconSm
                color: item.selected ? Theme.primary : Theme.textSecondary
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: item.label
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: item.selected ? Font.Medium : Font.Normal
            }
        }
        Text {
            visible: item.badge !== ""
            anchors { right: parent.right; rightMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
            text: item.badge
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: item.clicked() }
    }

    Rectangle {
        id: sidebar

        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 210
        color: Theme.panel

        Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.border }

        SearchInput {
            id: search
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp2; topMargin: Theme.sp3 }
            placeholder: qsTr("Search Packages")
            onTextChanged: if (text.trim() !== "") root.info = null
            Keys.onEscapePressed: text = ""
        }

        Column {
            anchors { left: parent.left; right: parent.right; top: search.bottom; margins: Theme.sp2; topMargin: Theme.sp3 }
            spacing: 2

            SidebarItem {
                label: qsTr("Discover")
                glyph: Icons.compass
                selected: root.query === "" && root.section === "discover"
                onClicked: root.showSection("discover")
            }
            SidebarItem {
                label: qsTr("Installed")
                glyph: Icons.checkCircle
                selected: root.query === "" && root.section === "installed"
                onClicked: root.showSection("installed")
            }
            SidebarItem {
                label: qsTr("Updates")
                glyph: Icons.arrowsClockwise
                badge: root.updates > 0 ? String(root.updates) : ""
                onClicked: Packages.openUpdates()
            }
        }
    }

    // ----------------------------------------------------------------- Page
    Item {
        id: content
        anchors { left: sidebar.right; right: parent.right; top: parent.top; bottom: parent.bottom }

        // No catalog yet: download it (no password needed).
        Column {
            visible: Packages.catalogMissing && !Packages.loading && root.info === null
            anchors.centerIn: parent
            width: Math.min(parent.width - Theme.sp6 * 2, 420)
            spacing: Theme.sp3

            Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                name: Icons.packageIcon
                size: FreesbeeTheme.iconHero
                color: Theme.textSecondary
            }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: Packages.error !== "" ? Packages.error
                    : qsTr("The list of packages has not been downloaded yet.")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: Packages.error === ""
                text: SystemHelper.busy ? qsTr("Downloading…") : qsTr("Download the List")
                enabled: SystemHelper.available && !SystemHelper.busy
                onClicked: SystemHelper.run("packages.refresh", {})
            }
        }

        Spinner {
            visible: Packages.loading && Packages.revision === 0
            anchors.centerIn: parent
        }

        Flickable {
            id: lists
            visible: root.info === null && !(Packages.catalogMissing && root.query === "" && root.section === "discover")
            anchors.fill: parent
            contentHeight: listColumn.height + Theme.sp6 * 2
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            QQC.ScrollBar.vertical: QQC.ScrollBar {}

            Column {
                id: listColumn
                x: Theme.sp6
                y: Theme.sp5
                width: lists.width - Theme.sp6 * 2
                spacing: Theme.sp3

                RowLayout {
                    width: parent.width

                    Text {
                        Layout.fillWidth: true
                        text: root.query !== "" ? qsTr("Results for “%1”").arg(root.query)
                            : root.section === "installed" ? qsTr("Installed") : qsTr("Discover")
                        elide: Text.ElideRight
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXl
                        font.weight: Font.DemiBold
                    }
                    SegmentedControl {
                        visible: root.query === "" && root.section === "installed"
                        model: [qsTr("Apps"), qsTr("All Packages")]
                        currentIndex: root.appsOnly ? 0 : 1
                        onCurrentIndexChanged: root.appsOnly = currentIndex === 0
                    }
                }

                // Discover: featured apps by category.
                Repeater {
                    model: root.query === "" && root.section === "discover" ? Packages.featured : []
                    delegate: Column {
                        id: category
                        required property var modelData
                        width: listColumn.width
                        spacing: Theme.sp2

                        Text {
                            topPadding: Theme.sp2
                            text: category.modelData.title
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                        }
                        GridLayout {
                            width: parent.width
                            columns: Math.max(1, Math.floor((width + columnSpacing) / (280 + columnSpacing)))
                            columnSpacing: Theme.sp3
                            rowSpacing: Theme.sp3

                            Repeater {
                                model: category.modelData.apps
                                delegate: AppCard {
                                    required property var modelData
                                    Layout.fillWidth: true
                                    app: modelData
                                    onClicked: root.showPackage(modelData.name)
                                    onGetClicked: root.request("install", modelData)
                                    onOpenClicked: Packages.open(modelData.name)
                                }
                            }
                        }
                    }
                }

                // Search results, or what is installed.
                Repeater {
                    id: rows
                    model: Packages.revision >= 0 && root.query !== "" ? Packages.search(root.query)
                         : root.section === "installed" && Packages.revision >= 0 ? Packages.installed(root.appsOnly) : []
                    delegate: PackageRow {
                        required property var modelData
                        width: listColumn.width
                        entry: modelData
                        onClicked: root.showPackage(modelData.name)
                    }
                }
                Text {
                    visible: rows.count === 0 && (root.query !== "" || root.section === "installed") && !Packages.loading
                    text: root.query !== "" ? qsTr("No packages match.") : qsTr("Nothing installed yet.")
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
            }
        }

        PackagePage {
            visible: root.info !== null
            anchors.fill: parent
            info: root.info ?? ({})
            operation: operation
            onBack: root.info = null
            onInstallRequested: root.request("install", root.info)
            onRemoveRequested: root.request("remove", root.info)
        }
    }

    ConfirmSheet {
        id: confirm
        onConfirmed: {
            operation.state = "running"
            operation.message = operation.action === "install" ? qsTr("Installing %1…").arg(operation.title)
                                                               : qsTr("Removing %1…").arg(operation.title)
            SystemHelper.run(operation.action === "install" ? "packages.install" : "packages.remove",
                             { names: [operation.name] })
        }
        onClosed: if (operation.state === "confirm") operation.state = ""
    }

    AuthSheet { appName: qsTr("Packages") }
}
