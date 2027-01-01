pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import Mahina

// Freesbee's file chooser, for Open… and Save As…: a sheet over the window
// with the usual places, the folder (Mahina's FileManager over a
// FolderModel), and for saving a name field. Saving over a file asks first.
//
//   FileChooser {
//       id: chooser
//       onAccepted: path => editor.open(path)
//   }
//   chooser.openFile(qsTr("Open"), lastFolder)
//   chooser.saveFile(qsTr("Save As"), folder, "notes.txt")
QQC.Popup {
    id: chooser

    // "open" or "save".
    property string mode: "open"
    property string heading: ""
    // The folder shown.
    property string folder: ""
    property bool showHidden: false

    signal accepted(string path)

    function openFile(headingText, startFolder) {
        chooser.mode = "open"
        chooser.heading = headingText
        chooser._start(startFolder)
        nameField.text = ""
        chooser.open()
    }

    function saveFile(headingText, startFolder, name) {
        chooser.mode = "save"
        chooser.heading = headingText
        chooser._start(startFolder)
        nameField.text = name
        chooser.open()
    }

    // Focus once open (a popup's items get none before): the name, with its
    // extension left out of the selection, or the file list.
    focus: true
    onOpened: {
        if (chooser.mode === "save") {
            nameField.forceActiveFocus()
            const name = nameField.text
            const dot = name.lastIndexOf(".")
            nameField.select(0, dot > 0 ? dot : name.length)
        } else {
            browser.forceActiveFocus()
        }
    }

    function _start(dir) {
        chooser.folder = dir !== "" ? dir : chooser._home
        browser.currentPath = chooser.folder
    }

    function _go(dir) {
        chooser.folder = dir
        browser.currentPath = dir
    }

    readonly property string _home: places.length > 0 ? places[0].path : "/"
    readonly property var places: model.places()

    readonly property string _selected: browser.selectedFiles.length === 1 ? browser.selectedFiles[0] : ""
    readonly property bool _canAccept: chooser.mode === "save"
        ? nameField.text.trim() !== "" && nameField.text.indexOf("/") < 0
        : chooser._selected !== "" && !model.isDir(chooser._selected)

    function _join(dir, name) {
        return (dir === "/" ? "" : dir) + "/" + name
    }

    function _accept() {
        if (!chooser._canAccept)
            return
        if (chooser.mode === "open") {
            chooser.close()
            chooser.accepted(model.filePath(chooser._selected))
            return
        }
        const name = nameField.text.trim()
        if (model.isDir(name)) {       // a folder's name: go into it
            chooser._go(model.filePath(name))
            nameField.text = ""
            return
        }
        if (model.exists(name)) {
            overwrite.name = name
            overwrite.open()
            return
        }
        chooser.close()
        chooser.accepted(chooser._join(chooser.folder, name))
    }

    parent: QQC.Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(760, parent ? parent.width - 48 : 760)
    height: Math.min(520, parent ? parent.height - 48 : 520)
    modal: true
    dim: true
    padding: 0
    closePolicy: QQC.Popup.CloseOnEscape

    QQC.Overlay.modal: Rectangle { color: Theme.overlay }

    background: Rectangle {
        color: Theme.surface
        radius: Theme.radiusLg
        border.color: Theme.border
        clip: true
    }

    FolderModel {
        id: model
        path: chooser.folder
        showHidden: chooser.showHidden
        sortField: browser.sortField
        sortAscending: browser.sortAscending
    }

    contentItem: Item {
        // ── Header ───────────────────────────────────────────────────────
        Item {
            id: header
            anchors { left: parent.left; right: parent.right; top: parent.top }
            height: 48

            Text {
                anchors { left: parent.left; leftMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
                text: chooser.heading
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
            }

            // Where we are: each folder from the root, clickable.
            Row {
                anchors { right: parent.right; rightMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
                spacing: 4
                width: Math.min(implicitWidth, parent.width * 0.6)
                clip: true
                layoutDirection: Qt.RightToLeft

                Repeater {
                    model: {
                        const parts = chooser.folder.split("/").filter(p => p !== "")
                        const out = [{ path: "/", name: "/" }]
                        let built = ""
                        for (const part of parts) {
                            built += "/" + part
                            out.push({ path: built, name: model.displayName(built) })
                        }
                        return out.reverse()
                    }
                    delegate: Row {
                        id: crumb
                        required property var modelData
                        required property int index
                        spacing: 4
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: crumb.modelData.name
                            color: crumb.index === 0 ? Theme.textPrimary
                                 : crumbHover.hovered ? Theme.primary : Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: 12
                            HoverHandler { id: crumbHover; cursorShape: Qt.PointingHandCursor }
                            TapHandler { onTapped: chooser._go(crumb.modelData.path) }
                        }
                        Icon {
                            visible: crumb.index > 0
                            anchors.verticalCenter: parent.verticalCenter
                            name: Icons.caretLeft
                            rotation: 180
                            size: FreesbeeTheme.iconXs
                            color: Theme.textDisabled
                        }
                    }
                }
            }

            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.border }
        }

        // ── Places ───────────────────────────────────────────────────────
        Rectangle {
            id: side
            anchors { left: parent.left; top: header.bottom; bottom: footer.top }
            width: 170
            color: Theme.panel

            Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.border }

            readonly property var glyphs: ({
                home: Icons.house, desktop: Icons.desktop, documents: Icons.fileText,
                downloads: Icons.downloadSimple, music: Icons.musicNotes,
                pictures: Icons.image, videos: Icons.filmStrip
            })

            Column {
                anchors { fill: parent; margins: Theme.sp2 }
                spacing: 2

                Repeater {
                    model: chooser.places.concat([{ key: "computer", name: qsTr("Computer"), path: "/" }])
                    delegate: Rectangle {
                        id: place
                        required property var modelData
                        readonly property bool selected: chooser.folder === modelData.path
                        width: parent.width
                        height: 30
                        radius: Theme.radiusSm
                        color: selected ? Theme.primarySubtle : placeHover.hovered ? Theme.hover : "transparent"

                        Row {
                            anchors { left: parent.left; leftMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
                            spacing: Theme.sp2
                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                name: side.glyphs[place.modelData.key] ?? Icons.hardDrives
                                size: FreesbeeTheme.iconSm
                                color: place.selected ? Theme.primary : Theme.textSecondary
                            }
                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                text: place.modelData.name
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                            }
                        }
                        HoverHandler { id: placeHover }
                        TapHandler { onTapped: chooser._go(place.modelData.path) }
                    }
                }
            }
        }

        // ── The folder ───────────────────────────────────────────────────
        FileManager {
            id: browser
            anchors { left: side.right; right: parent.right; top: header.bottom; bottom: footer.top }
            framed: false
            showToolbar: false
            model: model
            viewMode: FileManager.ViewMode.List
            showHidden: chooser.showHidden

            onDirectoryChanged: target => chooser._go(target)
            onFileActivated: name => {
                if (chooser.mode === "save")
                    nameField.text = name
                chooser._accept()
            }
            onSelectionChanged: files => {
                if (chooser.mode === "save" && files.length === 1 && !model.isDir(files[0]))
                    nameField.text = files[0]
            }
            Keys.onEscapePressed: chooser.close()
        }

        Text {
            anchors.centerIn: browser
            visible: model.count === 0
            text: model.error !== "" ? model.error : qsTr("This folder is empty")
            color: Theme.textDisabled
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }

        // ── Footer: name (saving) and the buttons ────────────────────────
        Rectangle {
            id: footer
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 56
            color: Theme.surface
            radius: Theme.radiusLg

            Rectangle { anchors { left: parent.left; right: parent.right; top: parent.top } height: 1; color: Theme.border }

            Row {
                anchors { left: parent.left; leftMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
                spacing: Theme.sp2
                visible: chooser.mode === "save"

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Name")
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                Input {
                    id: nameField
                    width: 300
                    anchors.verticalCenter: parent.verticalCenter
                    Keys.onReturnPressed: chooser._accept()
                    Keys.onEnterPressed: chooser._accept()
                    Keys.onEscapePressed: chooser.close()
                }
            }

            Row {
                anchors { right: parent.right; rightMargin: Theme.sp4; verticalCenter: parent.verticalCenter }
                spacing: Theme.sp2

                Button {
                    text: qsTr("Cancel")
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: chooser.close()
                }
                Button {
                    text: chooser.mode === "save" ? qsTr("Save") : qsTr("Open")
                    size: Button.Size.Sm
                    enabled: chooser._canAccept
                    onClicked: chooser._accept()
                }
            }
        }

        AlertDialog {
            id: overwrite

            property string name: ""

            title: qsTr("Replace “%1”?").arg(name)
            message: qsTr("A file with that name is already in this folder. Saving replaces it.")
            confirmText: qsTr("Replace")
            cancelText: qsTr("Cancel")
            danger: true
            onConfirmed: {
                chooser.close()
                chooser.accepted(chooser._join(chooser.folder, overwrite.name))
            }
        }
    }
}
