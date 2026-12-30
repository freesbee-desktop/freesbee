import QtQuick
import QtQuick.Layouts
import Freesbee.UI

// Files: the sidebar (favorites and places), a toolbar (back, forward, the
// folder's name, view buttons), the folder itself (Mahina's FileManager over
// a FolderModel) and a path bar with the folder's status. The app's menus go
// to freesbee's top bar (`menus`).
//
// The Trash is a place in the same window (path "trash:///", a TrashModel):
// items can be put back or deleted for good, and the toolbar empties it.
Item {
    id: root

    property string path: Files.startPath
    readonly property bool inTrash: root.path === Files.trashPath
    // The last real folder (FolderModel's path while the Trash is shown).
    property string folderPath: Files.startPath === Files.trashPath ? Files.homePath : Files.startPath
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
        if (target !== Files.trashPath)
            root.folderPath = target
        root.path = target
        browser.currentPath = target
        browser.forceActiveFocus()
    }

    // Open: folders here, archives extract here, other files open in their default app.
    function openNames(names) {
        for (const name of names) {
            if (folder.isDir(name)) {
                root.go(folder.filePath(name))
                return
            }
            if (archives.isArchive(name)) {
                archives.extractHere(folder.filePath(name))
                return
            }
            Files.open(folder.filePath(name))
        }
    }

    function askCompress(names) {
        if (root.inTrash || names.length === 0 || archives.busy)
            return
        compressDialog.items = names.slice()
        // A folder keeps its whole name ("My.Project"); a file loses its
        // extension ("notes.txt" -> "notes").
        compressDialog.archiveName = names.length !== 1 ? qsTr("Archive")
            : folder.isDir(names[0]) ? names[0]
            : archives.baseNameFor(names[0])
        compressDialog.formatIndex = 0
        archiveInput.text = compressDialog.archiveName
        compressDialog.open()
        Qt.callLater(() => {
            archiveInput.forceActiveFocus()
            archiveInput.selectAll()
        })
    }

    function trash(names) {
        if (names.length === 0)
            return
        if (root.inTrash) {
            root.askDelete(names)
            return
        }
        const moved = folder.moveToTrash(names)
        if (moved > 0)
            toaster.show(moved === 1 ? qsTr("Moved “%1” to the Trash").arg(names[0])
                                     : qsTr("Moved %1 items to the Trash").arg(moved))
    }

    // ---------------------------------------------------------------- Trash
    function putBack(names) {
        if (names.length === 0)
            return
        const back = trashModel.restore(names)
        if (back > 0)
            toaster.show(back === 1 ? qsTr("Put back “%1”").arg(names[0])
                                    : qsTr("Put back %1 items").arg(back))
    }

    // Deleting for good asks first: there is no undo.
    function askDelete(names) {
        if (names.length === 0)
            return
        confirm.names = names
        confirm.emptying = false
        confirm.open()
    }

    function askEmpty() {
        if (trashModel.count === 0)
            return
        confirm.names = []
        confirm.emptying = true
        confirm.open()
    }

    // New Folder / New Text File: made with a free name, then renamed in
    // place.
    function createNew(folderKind) {
        if (root.inTrash)
            return
        const name = folder.create(folderKind ? qsTr("New Folder") : qsTr("New Text File.txt"), folderKind)
        if (name !== "")
            Qt.callLater(() => browser.startRename(name))
    }

    readonly property var selection: browser.selectedFiles
    readonly property bool iconView: browser.viewMode === FileManager.ViewMode.Icons
    readonly property bool singleArchiveSelected: !root.inTrash
        && root.selection.length === 1
        && !folder.isDir(root.selection[0])
        && archives.isArchive(root.selection[0])

    // ----------------------------------------------------------------- Menus
    // In Mahina MenuBar's format; freesbee's top bar shows them. Keys that
    // FileManager handles itself (Enter, F2, Delete, Ctrl+A, Backspace,
    // Alt+Up) only show their shortcut here.
    readonly property var menus: [
        root.inTrash ? { label: qsTr("File"), items: [
            { label: qsTr("New Window"), shortcut: "Ctrl+N", action: () => Files.newWindow(root.folderPath) },
            { separator: true },
            { label: qsTr("Put Back"), action: () => root.putBack(root.selection) },
            { label: qsTr("Delete Immediately…"), shortcut: "Delete",
              action: () => root.askDelete(root.selection) },
            { label: qsTr("Empty Trash…"), action: () => root.askEmpty() },
            { separator: true },
            { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: () => root.closeRequested() }
        ]} : { label: qsTr("File"), items: [
            { label: qsTr("New Window"), shortcut: "Ctrl+N", action: () => Files.newWindow(root.path) },
            { label: qsTr("New Folder"), shortcut: "Ctrl+Shift+N", action: () => root.createNew(true) },
            { label: qsTr("New Text File"), action: () => root.createNew(false) },
            { separator: true },
            { label: qsTr("Open"), shortcut: "Enter",
              action: () => root.openNames(root.selection) },
            { label: qsTr("Extract Here"),
              enabled: root.singleArchiveSelected && !archives.busy,
              action: () => archives.extractHere(folder.filePath(root.selection[0])) },
            { label: qsTr("Compress…"),
              enabled: root.selection.length > 0 && !archives.busy,
              action: () => root.askCompress(root.selection) },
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
            { label: qsTr("Trash"), action: () => root.go(Files.trashPath) }
        ]}
    ]

    Shortcut { sequence: "Ctrl+N"; onActivated: Files.newWindow(root.folderPath) }
    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeRequested() }
    Shortcut { sequence: "Ctrl+Shift+N"; onActivated: root.createNew(true) }
    Shortcut { sequence: "Ctrl+1"; onActivated: browser.viewMode = FileManager.ViewMode.Icons }
    Shortcut { sequence: "Ctrl+2"; onActivated: browser.viewMode = FileManager.ViewMode.List }
    Shortcut { sequence: "Ctrl+H"; onActivated: root.showHidden = !root.showHidden }
    Shortcut { sequence: "F5"; onActivated: root.inTrash ? trashModel.refresh() : folder.refresh() }
    Shortcut { sequence: "Alt+Left"; onActivated: root.back() }
    Shortcut { sequence: "Alt+Right"; onActivated: root.forward() }
    Shortcut { sequence: "Alt+Home"; onActivated: root.go(Files.homePath) }

    FolderModel {
        id: folder
        path: root.folderPath
        showHidden: root.showHidden
        sortField: browser.sortField
        sortAscending: browser.sortAscending
        onFailed: message => toaster.show(message, Toaster.Type.Error)
    }

    TrashModel {
        id: trashModel
        active: root.inTrash
        sortField: browser.sortField
        sortAscending: browser.sortAscending
        onFailed: message => toaster.show(message, Toaster.Type.Error)
    }

    ArchiveOps {
        id: archives
        onFinished: (ok, message, outputPath) => {
            if (!root.inTrash)
                folder.refresh()
            if (ok)
                toaster.show(message)
            else
                toaster.show(message, Toaster.Type.Error)
        }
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
                model: folder.places()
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
                selected: root.inTrash
                onClicked: root.go(Files.trashPath)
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
            size: FreesbeeTheme.iconSm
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

            Button {
                visible: root.inTrash
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Empty Trash")
                variant: Button.Variant.Outlined
                size: Button.Size.Sm
                enabled: trashModel.count > 0
                onClicked: root.askEmpty()
            }
            Item { visible: root.inTrash; width: Theme.sp2; height: 1 }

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

        // It fills the window: no rounded box.
        framed: false
        model: root.inTrash ? trashModel : folder
        currentPath: Files.startPath
        viewMode: FileManager.ViewMode.Icons
        showToolbar: false
        showHidden: root.showHidden
        focus: true

        onDirectoryChanged: target => {
            if (root.inTrash) {
                // Trashed folders are not browsed (put them back first), and
                // "up" from the Trash goes nowhere.
                if (target.startsWith(Files.trashPath))
                    toaster.show(qsTr("Put the folder back to open it."))
                browser.currentPath = Files.trashPath
                return
            }
            if (target === root.path)
                folder.refresh()
            else
                root.go(target)
        }
        onFileActivated: name => {
            if (root.inTrash)
                toaster.show(qsTr("Put “%1” back to open it.").arg(name))
            else if (archives.isArchive(name))
                archives.extractHere(folder.filePath(name))
            else
                Files.open(folder.filePath(name))
        }
        onRenameRequested: (from, to) => { if (!root.inTrash) folder.rename(from, to) }
        onDeleteRequested: names => root.trash(names)
        onContextMenuRequested: (names, x, y) => {
            if (root.inTrash) {
                itemMenu.model = names.length > 0 ? [
                    { label: qsTr("Put Back"), icon: Icons.arrowCounterClockwise, action: () => root.putBack(names) },
                    null,
                    { label: qsTr("Delete Immediately…"), icon: Icons.trash, danger: true, action: () => root.askDelete(names) }
                ] : [
                    { label: qsTr("Empty Trash…"), icon: Icons.trash, danger: true,
                      disabled: trashModel.count === 0, action: () => root.askEmpty() }
                ]
                itemMenu.popup(x, y)
                return
            }
            if (names.length > 0) {
                const isSingleArchive = names.length === 1 && !folder.isDir(names[0]) && archives.isArchive(names[0])
                const entries = [
                    { label: qsTr("Open"), action: () => root.openNames(names) }
                ]
                if (isSingleArchive) {
                    entries.push({
                        label: qsTr("Extract Here"),
                        icon: Icons.archive,
                        disabled: archives.busy,
                        action: () => archives.extractHere(folder.filePath(names[0]))
                    })
                }
                entries.push(
                    {
                        label: qsTr("Compress…"),
                        icon: Icons.packageIcon,
                        disabled: archives.busy,
                        action: () => root.askCompress(names)
                    },
                    null,
                    { label: qsTr("Rename…"), icon: Icons.pencilSimple, disabled: names.length !== 1,
                      action: () => browser.startRename(names[0]) },
                    null,
                    { label: qsTr("Move to Trash"), icon: Icons.trash, danger: true, action: () => root.trash(names) }
                )
                itemMenu.model = entries
            } else {
                itemMenu.model = [
                    { label: qsTr("New Folder"), icon: Icons.folderPlus, action: () => root.createNew(true) },
                    { label: qsTr("New Text File"), icon: Icons.filePlus, action: () => root.createNew(false) },
                    null,
                    { label: root.showHidden ? qsTr("Hide Hidden Files") : qsTr("Show Hidden Files"),
                      action: () => root.showHidden = !root.showHidden },
                    { label: qsTr("Refresh"), action: () => folder.refresh() },
                    null,
                    { label: qsTr("Open in New Window"), icon: Icons.appWindow, action: () => Files.newWindow(root.path) }
                ]
            }
            itemMenu.popup(x, y)
        }
    }

    // An empty or unreadable folder says so.
    Column {
        anchors.centerIn: folderArea
        spacing: Theme.sp2
        visible: root.inTrash ? trashModel.count === 0 : folder.count === 0
        width: Math.min(360, folderArea.width - 40)

        Icon {
            anchors.horizontalCenter: parent.horizontalCenter
            name: root.inTrash ? Icons.trash : folder.error !== "" ? Icons.warning : Icons.folderOpen
            size: FreesbeeTheme.iconHero
            color: Theme.textDisabled
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.inTrash ? qsTr("The Trash is empty")
                : folder.error !== "" ? folder.error : qsTr("This folder is empty")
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
                    if (root.inTrash)
                        return [Files.trashPath]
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
                        size: FreesbeeTheme.iconXs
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
            color: archives.busy ? Theme.primary : Theme.textDisabled
            font.family: Theme.fontFamily
            font.pixelSize: 12
            textFormat: Text.PlainText
            text: {
                if (archives.busy)
                    return archives.statusText
                const count = root.inTrash ? trashModel.count : folder.count
                const items = count === 1 ? qsTr("1 item") : qsTr("%1 items").arg(count)
                const selected = root.selection.length > 0 ? qsTr(", %1 selected").arg(root.selection.length) : ""
                if (root.inTrash)
                    return items + selected + (count > 0 ? qsTr(" · %1").arg(Files.formatSize(trashModel.totalSize)) : "")
                const free = folder.freeSpace >= 0 ? qsTr(" · %1 available").arg(Files.formatSize(folder.freeSpace)) : ""
                return items + selected + free
            }
        }
    }

    // Opened from the file view's contextMenuRequested; each item carries its
    // action.
    ContextMenu {
        id: itemMenu
        anchor: browser
        openOnRightClick: false
        onTriggered: (index, item) => item.action()
    }

    // Delete Immediately and Empty Trash: asked, since there is no undo.
    AlertDialog {
        id: confirm

        property var names: []
        property bool emptying: false

        anchors.fill: parent
        title: emptying ? qsTr("Empty the Trash?")
             : names.length === 1 ? qsTr("Delete “%1” immediately?").arg(names[0] ?? "")
             : qsTr("Delete %1 items immediately?").arg(names.length)
        message: !emptying ? qsTr("You can't undo this.")
               : trashModel.count === 1 ? qsTr("The item in the Trash will be deleted. You can't undo this.")
               : qsTr("All %1 items in the Trash will be deleted. You can't undo this.").arg(trashModel.count)
        confirmText: emptying ? qsTr("Empty Trash") : qsTr("Delete")
        danger: true
        cancelText: qsTr("Cancel")
        onConfirmed: {
            if (emptying)
                trashModel.empty()
            else
                trashModel.remove(names)
        }
    }

    Dialog {
        id: compressDialog

        property var items: []
        property string archiveName: ""
        property int formatIndex: 0
        readonly property var formats: ["zip", "tar.gz", "tar.zst"]
        readonly property string chosenFormat: formats[formatIndex] ?? "zip"

        title: qsTr("Compress")
        preferredWidth: 380

        ColumnLayout {
            width: parent.width
            spacing: 12

            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: compressDialog.items.length === 1
                    ? qsTr("Create an archive from “%1”.").arg(compressDialog.items[0] ?? "")
                    : qsTr("Create an archive from %1 selected items.").arg(compressDialog.items.length)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textSecondary
                elide: Text.ElideRight
            }

            Input {
                id: archiveInput
                Layout.fillWidth: true
                label: qsTr("Archive name")
                placeholderText: qsTr("Archive")
                onAccepted: {
                    if (archiveInput.text.trim() !== "") {
                        archives.compress(root.folderPath, compressDialog.items, archiveInput.text, compressDialog.chosenFormat)
                        compressDialog.close()
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: qsTr("Format")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.Medium
                    color: Theme.textSecondary
                }

                SegmentedControl {
                    Layout.fillWidth: true
                    model: ["ZIP", "TAR.GZ", "TAR.ZST"]
                    currentIndex: compressDialog.formatIndex
                    onSelectionChanged: idx => compressDialog.formatIndex = idx
                }
            }
        }

        footer: Row {
            spacing: Theme.sp2

            Button {
                text: qsTr("Cancel")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: compressDialog.close()
            }

            Button {
                text: qsTr("Compress")
                variant: Button.Variant.Filled
                size: Button.Size.Sm
                enabled: archiveInput.text.trim() !== "" && !archives.busy
                onClicked: {
                    archives.compress(root.folderPath, compressDialog.items, archiveInput.text, compressDialog.chosenFormat)
                    compressDialog.close()
                }
            }
        }
    }

    Toaster {
        id: toaster
        anchors.fill: parent
    }
}
