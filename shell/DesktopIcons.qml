import QtQuick
import Freesbee.UI

// The items on the desktop, each in its cell of a grid that fills columns
// from the top left: the desktop folder, Home and Trash (DesktopFolder).
// Fills the area between the bars; also holds the questions the desktop asks
// (launch an untrusted shortcut?) and the Undo bar after Move to Trash.
//
// The desktop preview does not read the folder (unless --desktop-folder), so
// it shows the sample items below and its screenshots stay the same.
Item {
    id: root

    property bool onLight: false      // dark labels for light backgrounds

    readonly property int cellWidth: 104
    readonly property int cellHeight: 112
    readonly property int margin: 20

    readonly property var sample: [
        { key: ":home",        name: qsTr("Home"),      kind: "home",   column: 0, row: 0 },
        { key: ":trash",       name: qsTr("Trash"),     kind: "trash",  column: 0, row: 1 },
        { key: "Documents",    name: qsTr("Documents"), kind: "folder", column: 0, row: 2, place: "documents" },
        { key: "freesbee-terminal.desktop", name: qsTr("Terminal"), kind: "app", column: 0, row: 3, trusted: true,
          icon: Icons.terminalWindow, link: true, iconSource: Apps._icons + "freesbee-terminal.svg", plate: false },
        { key: "Notes.txt",    name: "Notes.txt",       kind: "file",   column: 0, row: 4, fileType: "text" }
    ]

    readonly property var items: DesktopFolder.active ? DesktopFolder.items : sample

    // Files: the type's glyph and badge colour on the sheet, as in the icon
    // theme (tools/icon-theme.py).
    readonly property var fileLooks: ({
        text:    { glyph: Icons.textAlignLeft, colour: "#4A5462" },
        image:   { glyph: Icons.image,         colour: "#2E7D3E" },
        audio:   { glyph: Icons.musicNotes,    colour: "#C2417A" },
        video:   { glyph: Icons.filmStrip,     colour: "#D9472F" },
        pdf:     { glyph: Icons.filePdf,       colour: "#C4391F" },
        archive: { glyph: Icons.archive,       colour: "#B86E08" },
        code:    { glyph: Icons.code,          colour: "#6E48D8" },
        file:    { glyph: "",                  colour: "#4A5462" }
    })

    // The user folders' emblems, as Files' sidebar has them.
    readonly property var emblems: ({
        home: Icons.house, documents: Icons.fileText, downloads: Icons.downloadSimple,
        music: Icons.musicNotes, pictures: Icons.image, videos: Icons.filmStrip
    })

    // A file's extension for its badge, up to four letters, or "".
    function extension(name) {
        const dot = name.lastIndexOf(".")
        const ext = dot > 0 ? name.slice(dot + 1) : ""
        return ext.length > 0 && ext.length <= 4 ? ext.toUpperCase() : ""
    }

    function menuFor(item) {
        const open = { label: qsTr("Open"), action: "open" }
        const hide = { label: qsTr("Hide from Desktop"), action: "hide" }
        const remove = { label: qsTr("Remove from Desktop"), action: "remove" }
        const trash = { label: qsTr("Move to Trash"), icon: Icons.trash, action: "trash", danger: true }
        switch (item.kind) {
        case "home":
        case "trash":  return [open, null, hide]
        case "broken": return [item.link ? remove : trash]
        case "app":    return [open, null, item.link ? remove : trash]
        default:       return [open, null, trash]
        }
    }

    function activate(item) {
        if (!DesktopFolder.active)
            return
        if (item.kind === "broken") {
            brokenDialog.item = item
            brokenDialog.open()
        } else if (!DesktopFolder.open(item.key) && item.kind === "app" && !item.trusted) {
            trustDialog.item = item
            trustDialog.open()
        }
    }

    function act(item, action) {
        if (!DesktopFolder.active)
            return
        switch (action) {
        case "open":   activate(item); break
        case "hide":   DesktopFolder.setSystemShown(item.key, false); break
        case "remove": DesktopFolder.removeLink(item.key); break
        case "trash":  DesktopFolder.moveToTrash(item.key); break
        }
    }

    // How many rows fit decides where new items go.
    onHeightChanged: {
        const rows = Math.floor((height - 2 * margin) / cellHeight)
        if (rows > 0)
            DesktopFolder.rows = rows
    }

    // Right-click on the desktop itself: Change Wallpaper (Settings), and
    // bring back a hidden Home or Trash. Under the icons, so their own menus
    // win.
    Item {
        id: background

        readonly property var hidden: [":home", ":trash"]
            .filter(key => !root.items.some(item => item.key === key))

        anchors.fill: parent

        // The cell under the right-click, for New Folder / New Text File.
        property point cell: Qt.point(-1, -1)

        ContextMenu {
            anchor: DesktopFolder.active ? background : null
            model: [
                { label: qsTr("New Folder…"), icon: Icons.folderPlus, key: "folder" },
                { label: qsTr("New Text File…"), icon: Icons.filePlus, key: "file" },
                null,
                { label: qsTr("Change Wallpaper…"), key: "wallpaper" }
            ].concat(background.hidden.map(key => ({
                    label: key === ":home" ? qsTr("Show Home") : qsTr("Show Trash"),
                    key: key
                })))
            onOpening: (x, y) => background.cell = Qt.point(Math.floor((x - root.margin) / root.cellWidth),
                                                            Math.floor((y - root.margin) / root.cellHeight))
            onTriggered: (index, item) => {
                if (item.key === "folder") {
                    nameWindow.folder = true
                    nameWindow.ask(qsTr("New Folder"), qsTr("New Folder"))
                } else if (item.key === "file") {
                    nameWindow.folder = false
                    nameWindow.ask(qsTr("New Text File"), qsTr("New Text File.txt"))
                } else if (item.key === "wallpaper") {
                    System.run(["freesbee-settings", "wallpaper"])
                } else {
                    DesktopFolder.setSystemShown(item.key, true)
                }
            }
        }
    }

    NameWindow {
        id: nameWindow

        property bool folder: true

        onAccepted: name => DesktopFolder.create(name, folder, background.cell.x, background.cell.y)
    }

    Repeater {
        model: root.items

        delegate: DesktopIcon {
            required property var modelData

            x: root.margin + modelData.column * root.cellWidth + (root.cellWidth - width) / 2
            y: root.margin + modelData.row * root.cellHeight
            name: modelData.name
            kind: modelData.kind === "home" ? "folder" : modelData.kind === "broken" ? "app" : modelData.kind
            // Apps (a broken shortcut is a quiet stand-in with a broken link).
            icon: modelData.kind === "broken" ? Icons.linkSimple : modelData.icon ?? Icons.cube
            source: modelData.iconSource ?? ""
            plate: modelData.plate ?? true
            square: modelData.square ?? false
            // Folders, files and the trash.
            emblem: root.emblems[modelData.kind === "home" ? "home" : modelData.place ?? ""] ?? ""
            glyph: (root.fileLooks[modelData.fileType] ?? root.fileLooks.file).glyph
            badge: root.extension(modelData.name)
            badgeColor: (root.fileLooks[modelData.fileType] ?? root.fileLooks.file).colour
            full: DesktopFolder.active && DesktopFolder.trashFull
            faded: modelData.kind === "broken"
            warning: modelData.kind === "broken" || (modelData.kind === "app" && !modelData.trusted)
            onLight: root.onLight
            menu: root.menuFor(modelData)
            onActivated: root.activate(modelData)
            onMenuTriggered: action => root.act(modelData, action)
        }
    }

    // ------------------------------------------------------------ Questions
    ConfirmDialog {
        id: trustDialog

        property var item: ({})

        dialogTitle: qsTr("Launch “%1”?").arg(item.name ?? "")
        dialogMessage: qsTr("This shortcut was not created by Freesbee and can run any command. Launch it only if you trust where it came from.")
        confirmText: qsTr("Trust and Launch")
        dialogIcon: Icons.warning
        onConfirmed: {
            close()
            DesktopFolder.trustAndOpen(item.key)
        }
        onCancelled: close()
    }

    ConfirmDialog {
        id: brokenDialog

        property var item: ({})

        dialogTitle: qsTr("“%1” no longer works").arg(item.name ?? "")
        dialogMessage: qsTr("The app or file this shortcut points to is gone. Remove the shortcut from the desktop?")
        confirmText: qsTr("Remove")
        isDestructive: true
        onConfirmed: {
            close()
            root.act(item, item.link ? "remove" : "trash")
        }
        onCancelled: close()
    }

    // ------------------------------------------------------------- Undo bar
    Rectangle {
        id: undoBar

        property string name: ""

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 16
        width: undoRow.implicitWidth + 24
        height: 44
        radius: 12
        color: Theme.surface
        border.color: Theme.border
        visible: false

        Row {
            id: undoRow

            anchors.centerIn: parent
            spacing: 16

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("“%1” moved to Trash").arg(undoBar.name)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textPrimary
            }

            Button {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Undo")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: {
                    undoBar.visible = false
                    DesktopFolder.undoTrash()
                }
            }
        }

        Timer {
            id: undoTimer
            interval: 6000
            onTriggered: undoBar.visible = false
        }
    }

    Connections {
        target: DesktopFolder
        function onTrashed(name) {
            undoBar.name = name
            undoBar.visible = true
            undoTimer.restart()
        }
    }
}
