import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// Files: the sidebar (favorites and places), a toolbar (back, forward, the
// folder's name, view buttons), the folder itself (Mahina's FileManager over
// a FolderModel) and a path bar with the folder's status. The app's menus go
// to freesbee's top bar (`menus`).
Item {
    id: root

    property string path: Files.startPath
    property bool showHidden: false
    property var backStack: []
    property var forwardStack: []

    // Window title, as labwc shows it.
    readonly property string title: Files.displayName(root.path)

    signal closeRequested()

    // ------------------------------------------------------------ Navigation
    function go(target) {
        if (target === "" || target === root.path)
            return
        root.backStack = root.backStack.concat([root.path])
        root.forwardStack = []
        root.show(target)
    }

    function back() {
        if (root.backStack.length === 0)
            return
        root.forwardStack = [root.path].concat(root.forwardStack)
        const target = root.backStack[root.backStack.length - 1]
        root.backStack = root.backStack.slice(0, -1)
        root.show(target)
    }

    function forward() {
        if (root.forwardStack.length === 0)
            return
        root.backStack = root.backStack.concat([root.path])
        const target = root.forwardStack[0]
        root.forwardStack = root.forwardStack.slice(1)
        root.show(target)
    }

    function up() {
        browser.goUp()
    }

    function show(target) {
        root.path = target
        browser.currentPath = target
        browser.forceActiveFocus()
    }

    // Open: folders here, files in their default app.
    function openNames(names) {
        for (const name of names) {
            if (folder.isDir(name)) {
                root.go(folder.filePath(name))
                return
            }
            Files.open(folder.filePath(name))
        }
    }

    function trash(names) {
        if (names.length === 0)
            return
        const moved = folder.moveToTrash(names)
        if (moved > 0)
            toaster.show(moved === 1 ? qsTr("Moved “%1” to the Trash").arg(names[0])
                                     : qsTr("Moved %1 items to the Trash").arg(moved))
    }

    readonly property var selection: browser.selectedFiles
    readonly property bool iconView: browser.viewMode === FileManager.ViewMode.Icons

    // ----------------------------------------------------------------- Menus
    // In Mahina MenuBar's format; freesbee's top bar shows them. Keys that
    // FileManager handles itself (Enter, F2, Delete, Ctrl+A, Backspace,
    // Alt+Up) only show their shortcut here.
    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("New Window"), shortcut: "Ctrl+N", action: () => Files.newWindow(root.path) },
            { separator: true },
            { label: qsTr("Open"), shortcut: "Enter",
              action: () => root.openNames(root.selection) },
            { label: qsTr("Move to Trash"), shortcut: "Delete",
              action: () => root.trash(root.selection) },
            { separator: true },
            { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: () => root.closeRequested() }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Rename…"), shortcut: "F2",
              action: () => browser.startRename(root.selection[0]) },
            { label: qsTr("Select All"), shortcut: "Ctrl+A", action: () => browser.selectAll() }
        ]},
        { label: qsTr("View"), items: [
            { label: qsTr("as Icons"), shortcut: "Ctrl+1", action: () => browser.viewMode = FileManager.ViewMode.Icons },
            { label: qsTr("as List"), shortcut: "Ctrl+2", action: () => browser.viewMode = FileManager.ViewMode.List },
            { separator: true },
            { label: root.showHidden ? qsTr("Hide Hidden Files") : qsTr("Show Hidden Files"),
              shortcut: "Ctrl+H", action: () => root.showHidden = !root.showHidden },
            { label: qsTr("Refresh"), shortcut: "F5", action: () => folder.refresh() }
        ]},
        { label: qsTr("Go"), items: [
            { label: qsTr("Back"), shortcut: "Alt+Left", action: () => root.back() },
            { label: qsTr("Forward"), shortcut: "Alt+Right", action: () => root.forward() },
            { label: qsTr("Enclosing Folder"), shortcut: "Alt+Up", action: () => root.up() },
            { separator: true },
            { label: qsTr("Home"), shortcut: "Alt+Home", action: () => root.go(Files.homePath) },
            { label: qsTr("Computer"), action: () => root.go("/") },
            { label: qsTr("Trash"), action: () => Files.openTrash() }
        ]}
    ]

    Shortcut { sequence: "Ctrl+N"; onActivated: Files.newWindow(root.path) }
    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeRequested() }
    Shortcut { sequence: "Ctrl+1"; onActivated: browser.viewMode = FileManager.ViewMode.Icons }
    Shortcut { sequence: "Ctrl+2"; onActivated: browser.viewMode = FileManager.ViewMode.List }
    Shortcut { sequence: "Ctrl+H"; onActivated: root.showHidden = !root.showHidden }
    Shortcut { sequence: "F5"; onActivated: folder.refresh() }
    Shortcut { sequence: "Alt+Left"; onActivated: root.back() }
    Shortcut { sequence: "Alt+Right"; onActivated: root.forward() }
    Shortcut { sequence: "Alt+Home"; onActivated: root.go(Files.homePath) }

    FolderModel {
        id: folder
        path: root.path
        showHidden: root.showHidden
        sortField: browser.sortField
        sortAscending: browser.sortAscending
        onFailed: message => toaster.show(message, Toaster.Type.Error)
    }

    // --------------------------------------------------------------- Sidebar
    component SidebarItem: Rectangle {
        id: item

        property string label: ""
        property string glyph: ""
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
                size: 16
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

        HoverHandler { id: hover }
        TapHandler { onTapped: item.clicked() }
    }

    component SidebarHeader: Text {
        leftPadding: Theme.sp2
        topPadding: Theme.sp3
        bottomPadding: Theme.sp1
        color: Theme.textDisabled
        font.family: Theme.fontFamily
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }

    readonly property var favoriteGlyphs: ({
        home: Icons.house, desktop: Icons.desktop, documents: Icons.fileText,
        downloads: Icons.downloadSimple, music: Icons.musicNotes,
        pictures: Icons.image, videos: Icons.filmStrip
    })

    Rectangle {
        id: sidebar

        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 200
        color: Theme.panel

        Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.border }

        Column {
            anchors { fill: parent; margins: Theme.sp2; topMargin: Theme.sp1 }
            spacing: 2

            SidebarHeader { text: qsTr("Favorites") }
            Repeater {
                model: Files.favorites
                delegate: SidebarItem {
                    required property var modelData
                    label: modelData.name
                    glyph: root.favoriteGlyphs[modelData.key] ?? Icons.folder
                    selected: root.path === modelData.path
                    onClicked: root.go(modelData.path)
                }
            }

            SidebarHeader { text: qsTr("Places") }
            SidebarItem {
                label: qsTr("Computer")
                glyph: Icons.hardDrives
                selected: root.path === "/"
                onClicked: root.go("/")
            }
            SidebarItem {
                label: qsTr("Trash")
                glyph: Icons.trash
                onClicked: Files.openTrash()
            }
        }
    }

    // --------------------------------------------------------------- Toolbar
    component ToolButton: Rectangle {
        id: button

        property string glyph: ""
        property bool checked: false
        property string tip: ""
        signal clicked()

        width: 30
        height: 28
        radius: Theme.radiusSm
        opacity: enabled ? 1 : 0.4
        color: checked ? Theme.hover : hover.hovered && enabled ? Theme.hover : "transparent"

        Accessible.role: Accessible.Button
        Accessible.name: tip

        Icon {
            anchors.centerIn: parent
            name: button.glyph
            size: 16
            color: button.checked ? Theme.textPrimary : Theme.textSecondary
        }

        HoverHandler { id: hover }
        TapHandler { onTapped: button.clicked() }
    }

    Rectangle {
        id: toolbar

        anchors { left: sidebar.right; right: parent.right; top: parent.top }
        height: 44
        color: Theme.surface

        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.border }

        Row {
            anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
            spacing: 2

            ToolButton { glyph: Icons.caretLeft; tip: qsTr("Back"); enabled: root.backStack.length > 0; onClicked: root.back() }
            ToolButton { glyph: Icons.caretRight; tip: qsTr("Forward"); enabled: root.forwardStack.length > 0; onClicked: root.forward() }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                leftPadding: Theme.sp2
                text: root.title
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
            }
        }

        Row {
            anchors { right: parent.right; rightMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
            spacing: 2

            ToolButton {
                glyph: Icons.squaresFour; tip: qsTr("as Icons"); checked: root.iconView
                onClicked: browser.viewMode = FileManager.ViewMode.Icons
            }
            ToolButton {
                glyph: Icons.list; tip: qsTr("as List"); checked: !root.iconView
                onClicked: browser.viewMode = FileManager.ViewMode.List
            }
        }
    }

    // ---------------------------------------------------------------- Folder
    Item {
        id: folderArea

        anchors { left: sidebar.right; right: parent.right; top: toolbar.bottom; bottom: pathBar.top }
    }

    FileManager {
        id: browser

        anchors.fill: folderArea

        // FileManager draws a rounded, bordered box, which a whole window
        // does not want: flatten it.
        // TODO: a frameless option in Mahina's FileManager, then drop this.
        Component.onCompleted: {
            for (const child of browser.children) {
                if (child.border !== undefined) {
                    child.radius = 0
                    child.border.width = 0
                }
            }
        }
        model: folder
        currentPath: Files.startPath
        viewMode: FileManager.ViewMode.Icons
        showToolbar: false
        showHidden: root.showHidden
        focus: true

        onDirectoryChanged: target => {
            if (target === root.path)
                folder.refresh()
            else
                root.go(target)
        }
        onFileActivated: name => Files.open(folder.filePath(name))
        onRenameRequested: (from, to) => folder.rename(from, to)
        onDeleteRequested: names => root.trash(names)
        onContextMenuRequested: (names, x, y) => {
            const p = browser.mapToItem(root, x, y)
            itemMenu.model = names.length > 0 ? [
                { label: qsTr("Open"), action: () => root.openNames(names) },
                null,
                { label: qsTr("Rename…"), icon: Icons.pencilSimple, disabled: names.length !== 1,
                  action: () => browser.startRename(names[0]) },
                null,
                { label: qsTr("Move to Trash"), icon: Icons.trash, danger: true, action: () => root.trash(names) }
            ] : [
                { label: root.showHidden ? qsTr("Hide Hidden Files") : qsTr("Show Hidden Files"),
                  action: () => root.showHidden = !root.showHidden },
                { label: qsTr("Refresh"), action: () => folder.refresh() },
                null,
                { label: qsTr("Open in New Window"), icon: Icons.appWindow, action: () => Files.newWindow(root.path) }
            ]
            itemMenu.show(p.x, p.y)
        }
    }

    // An empty or unreadable folder says so.
    Column {
        anchors.centerIn: folderArea
        spacing: Theme.sp2
        visible: folder.count === 0
        width: Math.min(360, folderArea.width - 40)

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            name: folder.error !== "" ? Icons.warning : Icons.folderOpen
            size: 40
            color: Theme.textDisabled
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: folder.error !== "" ? folder.error : qsTr("This folder is empty")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
    }

    // -------------------------------------------------------------- Path bar
    Rectangle {
        id: pathBar

        anchors { left: sidebar.right; right: parent.right; bottom: parent.bottom }
        height: 28
        color: Theme.surface

        Rectangle { anchors { left: parent.left; right: parent.right; top: parent.top } height: 1; color: Theme.border }

        // Each folder from the root down to this one; a click goes there.
        Row {
            id: crumbs

            anchors { left: parent.left; leftMargin: Theme.sp3; right: status.left; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
            spacing: 4
            clip: true

            Repeater {
                model: {
                    const parts = root.path.split("/").filter(p => p !== "")
                    const out = ["/"]
                    let built = ""
                    for (const part of parts) {
                        built += "/" + part
                        out.push(built)
                    }
                    return out
                }

                delegate: Row {
                    id: crumb

                    required property string modelData
                    required property int index

                    spacing: 4

                    Icon {
                        visible: crumb.index > 0
                        anchors.verticalCenter: parent.verticalCenter
                        name: Icons.caretRight
                        size: 10
                        color: Theme.textDisabled
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: Files.displayName(crumb.modelData)
                        color: crumbHover.hovered ? Theme.primary : Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: 12

                        HoverHandler { id: crumbHover; cursorShape: Qt.PointingHandCursor }
                        TapHandler { onTapped: root.go(crumb.modelData) }
                    }
                }
            }
        }

        Text {
            id: status

            anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
            color: Theme.textDisabled
            font.family: Theme.fontFamily
            font.pixelSize: 12
            text: {
                const items = folder.count === 1 ? qsTr("1 item") : qsTr("%1 items").arg(folder.count)
                const selected = root.selection.length > 0 ? qsTr(", %1 selected").arg(root.selection.length) : ""
                const free = folder.freeSpace >= 0 ? qsTr(" · %1 available").arg(Files.formatSize(folder.freeSpace)) : ""
                return items + selected + free
            }
        }
    }

    PopupMenu { id: itemMenu }

    Toaster {
        id: toaster
        anchors.fill: parent
    }
}
