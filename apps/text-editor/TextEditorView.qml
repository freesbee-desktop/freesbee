import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as QQC
import Freesbee.UI

// The text editor: a toolbar, closable document tabs, the text and a status
// bar (as drawn in the agreed design). The
// app's menus (File, Edit, View) are not drawn here: freesbee shows them in
// the top bar, so `menus` is handed to the shell instead.
//
// Documents open from the command line (Main.qml calls start()), File →
// Open… (FileChooser) or are new and untitled; Save As picks where an
// untitled one goes. Closing a tab, or the window, with unsaved changes asks
// first. With `sample` (the desktop preview) it shows two sample documents
// and touches no file.
Item {
    id: root

    property bool sample: false

    // View options, kept in freesbee's settings.
    property bool wordWrap: FreesbeeSettings.value("editor/wordWrap", false)
    property bool lineNumbers: FreesbeeSettings.value("editor/lineNumbers", true)
    property int fontSize: FreesbeeSettings.value("editor/fontSize", 14)

    readonly property int count: docs.count
    property int current: 0
    readonly property var page: pages.count > 0 ? pages.itemAt(root.current) : null
    readonly property var editor: page ? page.editor : null
    // Where Open… and Save As… start: the folder of the last file used.
    property string lastFolder: TextFiles.homePath

    // Window title, as labwc shows it.
    readonly property string title: (page ? page.name : "") + " — " + qsTr("Text Editor")

    // Every tab is closed (or the window may close now): Main closes it.
    signal closeRequested()

    // ------------------------------------------------------------ Documents
    ListModel { id: docs }      // { uid }; each page holds its own state
    property int _nextUid: 1

    function _untitledName() {
        let n = 1
        const taken = []
        for (let i = 0; i < pages.count; ++i) {
            const p = pages.itemAt(i)
            if (p && p.path === "")
                taken.push(p.untitledName)
        }
        let name = qsTr("Untitled")
        while (taken.indexOf(name) >= 0)
            name = qsTr("Untitled %1").arg(++n)
        return name
    }

    function newDocument() {
        const name = root._untitledName()
        docs.append({ uid: root._nextUid++ })
        const p = pages.itemAt(docs.count - 1)
        p.untitledName = name
        root.select(docs.count - 1)
        return p
    }

    // Shows a tab and gives its text the focus (unless a dialog is about to
    // take it: keepFocus).
    function select(index, keepFocus) {
        if (index < 0 || index >= docs.count)
            return
        root.current = index
        if (!keepFocus)
            Qt.callLater(() => { if (root.editor && !chooser.opened && !unsaved.opened) root.editor.forceActiveFocus() })
    }

    function indexOfPath(path) {
        for (let i = 0; i < pages.count; ++i) {
            const p = pages.itemAt(i)
            if (p && p.path === path)
                return i
        }
        return -1
    }

    // Opens a file in a tab (or goes to its tab). A blank untitled tab is
    // reused.
    function openPath(path) {
        const at = root.indexOfPath(path)
        if (at >= 0) {
            root.select(at)
            return
        }
        let p = root.page && root.page.untouched ? root.page : root.newDocument()
        const error = p.load(path)
        if (error !== "") {
            toaster.show(error, Toaster.Type.Error)
            if (p.untouched && docs.count > 1)
                root._remove(root.indexOfPage(p))
            return
        }
        root.lastFolder = TextFiles.folderOf(path)
        root.select(root.indexOfPage(p))
        root._watch()
    }

    function indexOfPage(p) {
        for (let i = 0; i < pages.count; ++i) {
            if (pages.itemAt(i) === p)
                return i
        }
        return -1
    }

    function _remove(index) {
        docs.remove(index)
        if (docs.count === 0) {
            root.closeRequested()
            return
        }
        root.select(Math.min(index, docs.count - 1))
        root._watch()
    }

    function _watch() {
        if (root.sample)
            return
        const paths = []
        for (let i = 0; i < pages.count; ++i) {
            const p = pages.itemAt(i)
            if (p && p.path !== "")
                paths.push(p.path)
        }
        TextFiles.watch(paths)
    }

    // ---------------------------------------------------------- Save, close
    // Saves a page, asking where when it has no file (or it is read-only);
    // then runs done(). Cancelled or failed: done is not run.
    property var _afterSave: null
    property var _savingPage: null

    function savePage(p, done) {
        if (!p)
            return
        if (p.path !== "" && !p.readOnly) {
            const error = p.save(p.path)
            if (error !== "") {
                toaster.show(error, Toaster.Type.Error)
                return
            }
            root._watch()
            if (done)
                done()
            return
        }
        root.saveAs(p, done)
    }

    function saveAs(p, done) {
        if (!p)
            return
        root._savingPage = p
        root._afterSave = done ?? null
        root.select(root.indexOfPage(p), true)
        chooser.saveFile(qsTr("Save As"), p.path !== "" ? TextFiles.folderOf(p.path) : root.lastFolder,
                         p.path !== "" ? p.name : p.untitledName + ".txt")
    }

    function _savedAs(path) {
        const p = root._savingPage
        const done = root._afterSave
        root._savingPage = null
        root._afterSave = null
        if (!p)
            return
        const error = p.save(path)
        if (error !== "") {
            toaster.show(error, Toaster.Type.Error)
            return
        }
        root.lastFolder = TextFiles.folderOf(path)
        root._watch()
        if (done)
            done()
    }

    function closeTab(index) {
        const p = pages.itemAt(index)
        if (!p)
            return
        if (!p.dirty || root.sample) {
            root._remove(index)
            return
        }
        root.select(index, true)
        unsaved.ask(p, false)
    }

    readonly property var dirtyPages: {
        // Re-read when any page's dirty flag changes (revision below).
        root._revision
        const out = []
        for (let i = 0; i < pages.count; ++i) {
            const p = pages.itemAt(i)
            if (p && p.dirty)
                out.push(p)
        }
        return out
    }
    property int _revision: 0

    // The window wants to close: true when it may now; else it asks, and
    // closeRequested() follows if the user agrees.
    function requestClose() {
        if (root.sample || root.dirtyPages.length === 0)
            return true
        unsaved.ask(null, true)
        return false
    }

    // Save All while quitting: one page after another (untitled ones ask
    // where), then close.
    function _saveAllThenClose() {
        const left = root.dirtyPages
        if (left.length === 0) {
            root.closeRequested()
            return
        }
        root.savePage(left[0], () => Qt.callLater(root._saveAllThenClose))
    }

    // ---------------------------------------------------------------- Start
    function start(files) {
        for (const f of files)
            root.openPath(f)
        if (docs.count === 0)
            root.newDocument()
    }

    Component.onCompleted: {
        if (!root.sample)
            return
        root.newDocument().showSample("notes.md", "~/Documents/notes.md",
              "# freesbee: ideas\n\n"
            + "## Shell\n"
            + "- Top bar with the focused app's menus\n"
            + "- Bottom bar: Apps, open apps, workspaces\n"
            + "- Windows with minimize, maximize and close\n\n"
            + "## FreeBSD integration\n"
            + "- Automatic boot environment before every update\n"
            + "- Services panel on top of sysrc\n"
            + "- Jails to isolate apps\n\n"
            + "## Look\n"
            + "- Light mode by default: off-white and navy\n"
            + "- Dark mode: navy and honey\n"
            + "- Inter for the interface, JetBrains Mono for code\n", false)
        root.newDocument().showSample("rc.conf", "/etc/rc.conf",
              "hostname=\"freesbee\"\n"
            + "zfs_enable=\"YES\"\n"
            + "kld_list=\"amdgpu\"\n"
            + "seatd_enable=\"YES\"\n"
            + "ntpd_enable=\"YES\"\n"
            + "powerd_enable=\"YES\"\n"
            + "sshd_enable=\"NO\"\n", true)
        root.select(0)
    }

    Connections {
        target: root.sample ? null : TextFiles
        function onChangedOnDisk(path) {
            const at = root.indexOfPath(path)
            if (at >= 0)
                pages.itemAt(at).diskChanged()
        }
    }

    // ------------------------------------------------------------ View opts
    function setWordWrap(on) {
        root.wordWrap = on
        FreesbeeSettings.setValue("editor/wordWrap", on, false)
    }
    function setLineNumbers(on) {
        root.lineNumbers = on
        FreesbeeSettings.setValue("editor/lineNumbers", on, true)
    }
    function zoom(step) {
        root.fontSize = step === 0 ? 14 : Math.max(8, Math.min(40, root.fontSize + step))
        FreesbeeSettings.setValue("editor/fontSize", root.fontSize, 14)
    }

    // ---------------------------------------------------------------- Menus
    // In Mahina MenuBar's format; the top bar shows them.
    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("New"),        shortcut: "Ctrl+N", action: () => root.newDocument() },
            { label: qsTr("Open…"),      shortcut: "Ctrl+O", action: () => chooser.openFile(qsTr("Open"), root.lastFolder) },
            { separator: true },
            { label: qsTr("Save"),       shortcut: "Ctrl+S", action: () => root.savePage(root.page) },
            { label: qsTr("Save As…"),   shortcut: "Ctrl+Shift+S", action: () => root.saveAs(root.page) },
            { separator: true },
            { label: qsTr("Close Tab"),  shortcut: "Ctrl+W", action: () => root.closeTab(root.current) },
            { label: qsTr("Quit"),       shortcut: "Ctrl+Q", action: () => { if (root.requestClose()) root.closeRequested() } }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Undo"),       shortcut: "Ctrl+Z", action: () => root.editor.undo() },
            { label: qsTr("Redo"),       shortcut: "Ctrl+Shift+Z", action: () => root.editor.redo() },
            { separator: true },
            { label: qsTr("Cut"),        shortcut: "Ctrl+X", action: () => root.editor.cut() },
            { label: qsTr("Copy"),       shortcut: "Ctrl+C", action: () => root.editor.copy() },
            { label: qsTr("Paste"),      shortcut: "Ctrl+V", action: () => root.editor.paste() },
            { label: qsTr("Select All"), shortcut: "Ctrl+A", action: () => root.editor.selectAll() },
            { separator: true },
            { label: qsTr("Find…"),      shortcut: "Ctrl+F", action: () => root.editor.openFind() },
            { label: qsTr("Replace…"),   shortcut: "Ctrl+H", action: () => root.editor.openReplace() }
        ]},
        { label: qsTr("View"), items: [
            { label: root.lineNumbers ? qsTr("Hide Line Numbers") : qsTr("Show Line Numbers"),
              action: () => root.setLineNumbers(!root.lineNumbers) },
            { label: root.wordWrap ? qsTr("Don't Wrap Lines") : qsTr("Wrap Lines"),
              shortcut: "Alt+Z", action: () => root.setWordWrap(!root.wordWrap) },
            { separator: true },
            { label: qsTr("Zoom In"),     shortcut: "Ctrl++", action: () => root.zoom(1) },
            { label: qsTr("Zoom Out"),    shortcut: "Ctrl+-", action: () => root.zoom(-1) },
            { label: qsTr("Actual Size"), shortcut: "Ctrl+0", action: () => root.zoom(0) }
        ]}
    ]

    // Keys the editor itself does not handle (it does Undo, Cut… and Find).
    Shortcut { sequence: "Ctrl+N"; onActivated: root.newDocument() }
    Shortcut { sequence: "Ctrl+O"; onActivated: chooser.openFile(qsTr("Open"), root.lastFolder) }
    Shortcut { sequence: "Ctrl+S"; onActivated: root.savePage(root.page) }
    Shortcut { sequence: "Ctrl+Shift+S"; onActivated: root.saveAs(root.page) }
    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeTab(root.current) }
    Shortcut { sequence: "Ctrl+Q"; onActivated: if (root.requestClose()) root.closeRequested() }
    Shortcut { sequence: "Alt+Z"; onActivated: root.setWordWrap(!root.wordWrap) }
    Shortcut { sequences: ["Ctrl++", "Ctrl+="]; onActivated: root.zoom(1) }
    Shortcut { sequence: "Ctrl+-"; onActivated: root.zoom(-1) }
    Shortcut { sequence: "Ctrl+0"; onActivated: root.zoom(0) }
    Shortcut { sequences: ["Ctrl+PgDown", "Ctrl+Tab"]; onActivated: root.select((root.current + 1) % docs.count) }
    Shortcut { sequences: ["Ctrl+PgUp", "Ctrl+Shift+Tab", "Ctrl+Backtab"]; onActivated: root.select((root.current + docs.count - 1) % docs.count) }

    function lineAndColumn(text, position) {
        const before = text.slice(0, position)
        const line = before.split("\n").length
        return { line: line, column: position - before.lastIndexOf("\n") }
    }

    // ----------------------------------------------------------------- Look
    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ToolBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 48
            showLabels: true
            toolActions: [
                { icon: Icons.filePlus,   label: qsTr("New"),  action: () => root.newDocument() },
                { icon: Icons.folderOpen, label: qsTr("Open"), action: () => chooser.openFile(qsTr("Open"), root.lastFolder) },
                { icon: Icons.floppyDisk, label: qsTr("Save"), action: () => root.savePage(root.page) },
                { separator: true },
                { icon: Icons.arrowCounterClockwise, label: qsTr("Undo"), action: () => root.editor.undo() },
                { icon: Icons.arrowClockwise,        label: qsTr("Redo"), action: () => root.editor.redo() },
                { separator: true },
                { icon: Icons.magnifyingGlass, label: qsTr("Find"), action: () => root.editor.openFind() }
            ]

            // The syntax the current document is colored as.
            Row {
                visible: TextFiles.highlighting && !!root.page
                anchors { right: parent.right; rightMargin: Theme.sp3; verticalCenter: parent.verticalCenter }
                spacing: Theme.sp2

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Syntax")
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                Dropdown {
                    id: syntaxPicker

                    readonly property int wanted: root.page ? Math.max(0, TextFiles.syntaxes.indexOf(root.page.syntax)) : 0

                    width: 150
                    anchors.verticalCenter: parent.verticalCenter
                    model: TextFiles.syntaxes
                    currentIndex: wanted
                    onCurrentIndexChanged: {
                        if (root.page && currentIndex !== wanted)
                            root.page.syntaxOverride = TextFiles.syntaxes[currentIndex]
                        // Dropdown sets currentIndex itself on a click.
                        currentIndex = Qt.binding(() => syntaxPicker.wanted)
                    }
                }
            }
        }

        TabDock {
            id: tabBar

            Layout.fillWidth: true
            // The dot after a name marks unsaved changes.
            tabItems: {
                root._revision
                const out = []
                for (let i = 0; i < docs.count; ++i) {
                    const p = pages.itemAt(i)
                    out.push({ id: String(docs.get(i).uid), label: p ? p.name : "",
                               closable: true, modified: !!p && p.dirty })
                }
                return out
            }
            activeTab: root.current
            maxVisible: 8
            addable: true
            onAddClicked: root.newDocument()
            onTabSelected: index => root.select(index)
            onTabClosed: index => root.closeTab(index)
            // TabDock sets activeTab itself on a click: keep it bound.
            onActiveTabChanged: if (activeTab !== root.current) activeTab = Qt.binding(() => root.current)
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.current

            Repeater {
                id: pages
                model: docs

                delegate: EditorPage {
                    wordWrap: root.wordWrap
                    lineNumbers: root.lineNumbers
                    fontSize: root.fontSize
                    onDirtyChanged: root._revision++
                    onNameChanged: root._revision++
                }
            }
        }

        StatusBar {
            Layout.fillWidth: true

            readonly property var position: root.editor
                ? root.lineAndColumn(root.editor.code, root.editor.cursorPosition)
                : ({ line: 1, column: 1 })

            leftItems: !root.page ? [] : [
                { text: root.page.path !== "" ? TextFiles.displayPath(root.page.path) : (root.page.samplePath || qsTr("Not saved")), clickable: false },
                ...(root.page.readOnly
                    ? [{ icon: Icons.lock, text: qsTr("Read-only"), clickable: false }]
                    : [])
            ]
            rightItems: !root.page ? [] : [
                { text: qsTr("Ln %1, Col %2").arg(position.line).arg(position.column) },
                { text: root.page.syntax },
                { text: root.page.encoding },
                { text: root.page.lineEnding },
                { text: qsTr("Spaces: %1").arg(4) }
            ]
        }
    }

    // -------------------------------------------------------------- Dialogs
    FileChooser {
        id: chooser
        onAccepted: path => {
            if (mode === "save")
                root._savedAs(path)
            else
                root.openPath(path)
        }
        onClosed: if (root.editor) root.editor.forceActiveFocus()
    }

    // Unsaved changes: closing one tab (page) or the window (quitting).
    QQC.Popup {
        id: unsaved

        property var target: null
        property bool quitting: false

        function ask(p, quit) {
            unsaved.target = p
            unsaved.quitting = quit
            unsaved.open()
        }

        parent: QQC.Overlay.overlay
        anchors.centerIn: parent
        width: 420
        modal: true
        dim: true
        padding: Theme.sp5
        closePolicy: QQC.Popup.CloseOnEscape
        QQC.Overlay.modal: Rectangle { color: Theme.overlay }
        background: Rectangle { color: Theme.surface; radius: Theme.radiusLg; border.color: Theme.border }

        contentItem: Column {
            spacing: Theme.sp3

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: unsaved.quitting
                      ? (root.dirtyPages.length === 1
                         ? qsTr("Save changes to “%1” before closing?").arg(root.dirtyPages[0]?.name ?? "")
                         : qsTr("%1 documents have unsaved changes. Save them before closing?").arg(root.dirtyPages.length))
                      : qsTr("Save changes to “%1” before closing?").arg(unsaved.target?.name ?? "")
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
            }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: qsTr("If you don't save, your changes are lost.")
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            Item { width: 1; height: Theme.sp1 }
            Row {
                anchors.right: parent.right
                spacing: Theme.sp2

                Button {
                    text: qsTr("Don't Save")
                    variant: Button.Variant.Ghost
                    size: Button.Size.Sm
                    onClicked: {
                        unsaved.close()
                        if (unsaved.quitting)
                            root.closeRequested()
                        else
                            root._remove(root.indexOfPage(unsaved.target))
                    }
                }
                Button {
                    text: qsTr("Cancel")
                    variant: Button.Variant.Outlined
                    size: Button.Size.Sm
                    onClicked: unsaved.close()
                }
                Button {
                    text: unsaved.quitting && root.dirtyPages.length > 1 ? qsTr("Save All") : qsTr("Save")
                    size: Button.Size.Sm
                    onClicked: {
                        unsaved.close()
                        if (unsaved.quitting) {
                            root._saveAllThenClose()
                        } else {
                            const p = unsaved.target
                            root.savePage(p, () => root._remove(root.indexOfPage(p)))
                        }
                    }
                }
            }
        }
    }

    Toaster {
        id: toaster
        anchors.fill: parent
    }
}
